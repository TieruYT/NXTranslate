#pragma once
#include "nfsmw_pl.hpp"
#include "special_dl.hpp"
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

// Verified Polish translation installer for the native Switch static-recompilation
// port of Fable: The Lost Chapters (fable-nx).
//
// Credits:
//   - Official PC Polish text & fonts: Microsoft Corporation / Lionhead Studios
//   - Community PC Polish package: Kuziem (Steam Guide #2069452491)
//   - Switch .big -> .biz port & testing: Tieru
//
// Downloads fable-nx-pl-v1.nxt (2.0 MiB, NXT-SPEC-1) from NXTranslate-feed over Wi-Fi,
// verifies SHA-256 of the bundle and both files (text.biz + fonts.biz), backs up originals
// to .bak, installs into sdmc:/switch/fable/game/Data/lang/English/, and sets
// language = "english" in fable-settings.toml. Supports clean rollback to .bak.
namespace fablepl {
using std::string;

inline constexpr char kAssetName[] = "fable-nx-pl-v1.nxt";
inline constexpr uint64_t kPackBytes = 2017219ULL;
inline constexpr char kPackSha256[] = "1ab002af7676f11ad63e52b7fe410c4e55fe7b023929d03af27ffe728bd814f4";

inline constexpr size_t kTextBytes = 1318747u;
inline constexpr char kTextSha256[] = "dad322f15ef19d3f1b7c71b2689612290a079f5ce6ed02335c12e8c052268a75";

inline constexpr size_t kFontsBytes = 698418u;
inline constexpr char kFontsSha256[] = "d2b39f3a82fc0831c161ed5fdf881d0d1940126bec6b1bdba62be91d789beb5b";

inline constexpr uint64_t kMaxFileSize = 16ULL * 1024 * 1024;
inline constexpr uint64_t kMaxTomlSize = 2ULL * 1024 * 1024;

enum class Status : uint8_t { Missing, Ready, Enabled, Unsupported };

inline string baseDir(const string& root) { return root + "/switch/fable"; }
inline string langDir(const string& root) { return baseDir(root) + "/game/Data/lang/English"; }
inline string textPath(const string& root) { return langDir(root) + "/text.biz"; }
inline string textBak(const string& root) { return langDir(root) + "/text.biz.bak"; }
inline string fontsPath(const string& root) { return langDir(root) + "/fonts.biz"; }
inline string fontsBak(const string& root) { return langDir(root) + "/fonts.biz.bak"; }
inline string tomlPath(const string& root) { return baseDir(root) + "/fable-settings.toml"; }
inline string tomlBak(const string& root) { return baseDir(root) + "/fable-settings.toml.bak"; }

inline string sha256Hex(const unsigned char* data, size_t size) {
    if (!installer::initCrypto()) return {};
    unsigned char sha[32];
    char hex[65];
    crypto_hash_sha256(sha, data, size);
    return sodium_bin2hex(hex, sizeof(hex), sha, sizeof(sha));
}

inline bool fileMatches(const string& path, size_t expectedSize, const char* expectedHex) {
    struct stat st{};
    if (installer::info(path, st) || !S_ISREG(st.st_mode) || st.st_size < 0) return false;
    if (uint64_t(st.st_size) != expectedSize) return false;
    std::vector<unsigned char> buf;
    if (!nfsmw::readAll(path, kMaxFileSize, buf)) return false;
    return sha256Hex(buf.data(), buf.size()) == expectedHex;
}

inline bool detect(const string& root) {
    return installer::directory(langDir(root)) &&
           !installer::missing(textPath(root)) &&
           !installer::missing(fontsPath(root));
}

inline Status inspect(const string& root) {
    if (!installer::directory(baseDir(root)) || !installer::directory(langDir(root)))
        return Status::Missing;
    if (installer::missing(textPath(root)) || installer::missing(fontsPath(root)))
        return Status::Unsupported;
    if (fileMatches(textPath(root), kTextBytes, kTextSha256) &&
        fileMatches(fontsPath(root), kFontsBytes, kFontsSha256))
        return Status::Enabled;
    // Check that both files look like valid Xbox .biz archives ("biz!").
    std::vector<unsigned char> ht, hf;
    if (!nfsmw::readSlice(textPath(root), 0, 4, ht) || !nfsmw::readSlice(fontsPath(root), 0, 4, hf))
        return Status::Unsupported;
    if (std::memcmp(ht.data(), "biz!", 4) != 0 || std::memcmp(hf.data(), "biz!", 4) != 0)
        return Status::Unsupported;
    return Status::Ready;
}

inline bool unpackBundle(const string& raw,
                         std::vector<unsigned char>& outText,
                         std::vector<unsigned char>& outFonts,
                         string& err) {
    err.clear();
    if (raw.size() != kPackBytes) {
        err = "Nieprawidłowy rozmiar paczki";
        return false;
    }
    if (sha256Hex(reinterpret_cast<const unsigned char*>(raw.data()), raw.size()) != kPackSha256) {
        err = "Niezgodny SHA-256 paczki";
        return false;
    }
    const auto* b = reinterpret_cast<const unsigned char*>(raw.data());
    constexpr size_t ml = specialdl::MagicLen;
    if (std::memcmp(b, specialdl::Magic, ml) != 0) {
        err = "Nieprawidłowy nagłówek paczki";
        return false;
    }
    uint32_t count = specialdl::rd32(b + ml);
    if (count != 2) {
        err = "Nieprawidłowa liczba plików w paczce";
        return false;
    }
    size_t pos = ml + 4;
    bool gotText = false, gotFonts = false;
    for (uint32_t i = 0; i < count; ++i) {
        if (pos + 3 > raw.size()) { err = "Uszkodzony wpis paczki"; return false; }
        uint8_t target = b[pos];
        uint16_t rlen = specialdl::rd16(b + pos + 1);
        pos += 3;
        if (target != 0 || rlen == 0 || pos + rlen + 8 > raw.size()) {
            err = "Nieprawidłowy wpis paczki";
            return false;
        }
        string name(reinterpret_cast<const char*>(b + pos), rlen);
        pos += rlen;
        uint64_t fsz = specialdl::rd64(b + pos);
        pos += 8;
        if (fsz > raw.size() - pos) { err = "Obcięte dane pliku w paczce"; return false; }
        if (name == "text.biz") {
            if (fsz != kTextBytes || sha256Hex(b + pos, size_t(fsz)) != kTextSha256) {
                err = "Niezgodny SHA-256 text.biz";
                return false;
            }
            outText.assign(b + pos, b + pos + size_t(fsz));
            gotText = true;
        } else if (name == "fonts.biz") {
            if (fsz != kFontsBytes || sha256Hex(b + pos, size_t(fsz)) != kFontsSha256) {
                err = "Niezgodny SHA-256 fonts.biz";
                return false;
            }
            outFonts.assign(b + pos, b + pos + size_t(fsz));
            gotFonts = true;
        } else {
            err = "Nieoczekiwany plik w paczce";
            return false;
        }
        pos += size_t(fsz);
    }
    if (pos != raw.size() || !gotText || !gotFonts) {
        err = "Niekompletna paczka Fable PL";
        return false;
    }
    return true;
}

inline string patchToml(const string& in) {
    string out;
    bool replaced = false;
    size_t pos = 0;
    while (pos < in.size()) {
        size_t eol = in.find('\n', pos);
        string line = eol == string::npos ? in.substr(pos) : in.substr(pos, eol - pos + 1);
        size_t p = 0;
        while (p < line.size() && (line[p] == ' ' || line[p] == '\t')) ++p;
        if (!replaced && line.compare(p, 8, "language") == 0) {
            size_t q = p + 8;
            while (q < line.size() && (line[q] == ' ' || line[q] == '\t')) ++q;
            if (q < line.size() && line[q] == '=') {
                string ending = (!line.empty() && line.back() == '\n') ?
                    (line.size() >= 2 && line[line.size() - 2] == '\r' ? "\r\n" : "\n") : "";
                out += "language = \"english\"" + ending;
                replaced = true;
                if (eol == string::npos) break;
                pos = eol + 1;
                continue;
            }
        }
        out += line;
        if (eol == string::npos) break;
        pos = eol + 1;
    }
    if (!replaced) {
        if (!out.empty() && out.back() != '\n') out += '\n';
        out += "language = \"english\"\n";
    }
    return out;
}

inline bool backupIfNeeded(const string& src, const string& bak, string& err) {
    if (!installer::missing(bak)) return true;
    std::vector<unsigned char> data;
    if (!nfsmw::readAll(src, kMaxFileSize, data)) {
        err = "Błąd odczytu oryginału do kopii zapasowej";
        return false;
    }
    if (!nfsmw::writeAtomic(bak, data.data(), data.size())) {
        err = "Błąd zapisu kopii zapasowej .bak";
        return false;
    }
    return true;
}

inline bool install(const string& root, const string& bundleRaw, string& err) {
    err.clear();
    if (inspect(root) == Status::Missing) {
        err = "Nie znaleziono portu fable-nx";
        return false;
    }
    std::vector<unsigned char> txt, fnt;
    if (!unpackBundle(bundleRaw, txt, fnt, err)) return false;

    bool alreadyPl = fileMatches(textPath(root), kTextBytes, kTextSha256) &&
                     fileMatches(fontsPath(root), kFontsBytes, kFontsSha256);
    if (!alreadyPl) {
        if (!backupIfNeeded(textPath(root), textBak(root), err)) return false;
        if (!backupIfNeeded(fontsPath(root), fontsBak(root), err)) return false;
    }
    if (!nfsmw::writeAtomic(textPath(root), txt.data(), txt.size())) {
        err = "Błąd zapisu text.biz";
        return false;
    }
    if (!nfsmw::writeAtomic(fontsPath(root), fnt.data(), fnt.size())) {
        err = "Błąd zapisu fonts.biz";
        return false;
    }
    // Optional fable-settings.toml -> language = "english"
    if (!installer::missing(tomlPath(root))) {
        std::vector<unsigned char> tr;
        if (nfsmw::readAll(tomlPath(root), kMaxTomlSize, tr)) {
            string orig(tr.begin(), tr.end());
            string updated = patchToml(orig);
            if (updated != orig) {
                if (!backupIfNeeded(tomlPath(root), tomlBak(root), err)) return false;
                if (!nfsmw::writeAtomic(tomlPath(root),
                        reinterpret_cast<const unsigned char*>(updated.data()), updated.size())) {
                    err = "Błąd zapisu fable-settings.toml";
                    return false;
                }
            }
        }
    }
    return true;
}

inline bool revert(const string& root, string& err) {
    err.clear();
    if (installer::missing(textBak(root)) || installer::missing(fontsBak(root))) {
        err = "Brak kopii zapasowych .bak (text.biz.bak / fonts.biz.bak)";
        return false;
    }
    std::vector<unsigned char> tb, fb;
    if (!nfsmw::readAll(textBak(root), kMaxFileSize, tb) ||
        !nfsmw::readAll(fontsBak(root), kMaxFileSize, fb)) {
        err = "Błąd odczytu kopii .bak";
        return false;
    }
    if (!nfsmw::writeAtomic(textPath(root), tb.data(), tb.size())) {
        err = "Błąd przywracania text.biz";
        return false;
    }
    if (!nfsmw::writeAtomic(fontsPath(root), fb.data(), fb.size())) {
        err = "Błąd przywracania fonts.biz";
        return false;
    }
    remove(textBak(root).c_str());
    remove(fontsBak(root).c_str());
    if (!installer::missing(tomlBak(root))) {
        std::vector<unsigned char> ob;
        if (nfsmw::readAll(tomlBak(root), kMaxTomlSize, ob)) {
            if (!nfsmw::writeAtomic(tomlPath(root), ob.data(), ob.size())) {
                err = "Błąd przywracania fable-settings.toml";
                return false;
            }
            remove(tomlBak(root).c_str());
        }
    }
    return true;
}
}
