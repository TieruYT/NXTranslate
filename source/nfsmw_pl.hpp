#pragma once
#include "installer.hpp"
#include <array>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

// Verified offline Polish language enabler for the native Switch static-recompilation
// port of Need for Speed: Most Wanted (2005) Xbox 360 (nfsmw-nx).
//
// How it works (verified on real Switch hardware):
//   1. ZDIR.BIN: repoints LANGUAGES\ENGLISH.BIN (0x27771a63) fields 1..5 to the native
//      official EA Xbox 360 LANGUAGES\POLISH.BIN (0xad0b67e8) inside ZZDATA4.BIN.
//   2. Global/GlobalMemoryFile.bin: extracts GLOBAL\GLOBALMEMORYFILE.BIN (0x84d0d95d)
//      from ZZDATA0.BIN as a loose override and flips 1 byte in entry [5]'s hash
//      (0x27771a63 -> 0x27771a64) so the game stops serving the preloaded English copy
//      from RAM and loads POLISH.BIN via ZDIR.BIN. Leaves ZZDATA0.BIN untouched.
//   3. nfsmw.toml: sets user_language = 11 (XC_LANGUAGE_POLISH).
//
// Original files are preserved in .bak backups for clean rollback. If the port's files
// are replaced later, the new ones are the originals and an older .bak is never used.
namespace nfsmw {
using std::string;

inline constexpr uint32_t kHashEnglish = 0x27771a63u;
inline constexpr uint32_t kHashEnglishOff = 0x27771a64u;
inline constexpr uint32_t kHashPolish = 0xad0b67e8u;
inline constexpr uint32_t kHashGmf = 0x84d0d95du;
inline constexpr uint32_t kGmfMagic = 0x53219999u;
inline constexpr size_t kZdirEntry = 24u;
inline constexpr size_t kGmfEntry = 20u;
inline constexpr uint64_t kSectorSize = 2048ull;
inline constexpr uint64_t kMaxZdirSize = 1024ull * 1024ull;
inline constexpr uint64_t kMaxGmfSize = 16ull * 1024ull * 1024ull;
inline constexpr uint64_t kMaxTomlSize = 2ull * 1024ull * 1024ull;

enum class Status : uint8_t { Missing, Ready, Enabled, Unsupported };

inline uint32_t rd32(const unsigned char* p) {
    return uint32_t(p[0]) | (uint32_t(p[1]) << 8) | (uint32_t(p[2]) << 16) | (uint32_t(p[3]) << 24);
}
inline void wr32(unsigned char* p, uint32_t v) {
    p[0] = static_cast<unsigned char>(v & 0xffu);
    p[1] = static_cast<unsigned char>((v >> 8) & 0xffu);
    p[2] = static_cast<unsigned char>((v >> 16) & 0xffu);
    p[3] = static_cast<unsigned char>((v >> 24) & 0xffu);
}

inline string baseDir(const string& root) { return root + "/switch/nfsmw-nx"; }
inline string zdirPath(const string& root) { return baseDir(root) + "/game_root/NFS/ZDIR.BIN"; }
inline string zdirBak(const string& root) { return baseDir(root) + "/game_root/NFS/ZDIR.BIN.bak"; }
inline string zz0Path(const string& root) { return baseDir(root) + "/game_root/NFS/ZZDATA0.BIN"; }
inline string gmfDir(const string& root) { return baseDir(root) + "/game_root/Global"; }
inline string gmfPath(const string& root) { return gmfDir(root) + "/GlobalMemoryFile.bin"; }
inline string gmfBak(const string& root) { return gmfDir(root) + "/GlobalMemoryFile.bin.bak"; }
inline string tomlPath(const string& root) { return baseDir(root) + "/nfsmw.toml"; }
inline string tomlBak(const string& root) { return baseDir(root) + "/nfsmw.toml.bak"; }

inline bool readAll(const string& path, uint64_t limit, std::vector<unsigned char>& out) {
    struct stat st{};
    if (installer::info(path, st) || !S_ISREG(st.st_mode)) return false;
    if (st.st_size < 0 || uint64_t(st.st_size) > limit) return false;
    FILE* fp = fopen(path.c_str(), "rb");
    if (!fp) return false;
    out.resize(size_t(st.st_size));
    bool ok = out.empty() || fread(out.data(), 1, out.size(), fp) == out.size();
    bool bad = ferror(fp) != 0;
    fclose(fp);
    return ok && !bad;
}

inline bool readSlice(const string& path, uint64_t off, size_t size, std::vector<unsigned char>& out) {
    struct stat st{};
    if (installer::info(path, st) || !S_ISREG(st.st_mode)) return false;
    if (st.st_size < 0 || off > uint64_t(st.st_size) || size > uint64_t(st.st_size) - off) return false;
    FILE* fp = fopen(path.c_str(), "rb");
    if (!fp) return false;
    out.resize(size);
    bool ok = !fseek(fp, long(off), SEEK_SET) && (!size || fread(out.data(), 1, size, fp) == size);
    bool bad = ferror(fp) != 0;
    fclose(fp);
    return ok && !bad;
}

inline bool writeAtomic(const string& path, const unsigned char* data, size_t size) {
    string tmp = path + ".nxtmp";
    FILE* fp = fopen(tmp.c_str(), "wb");
    if (!fp) return false;
    bool ok = (!size || fwrite(data, 1, size, fp) == size) && fflush(fp) == 0;
    if (fclose(fp) != 0 || !ok) {
        remove(tmp.c_str());
        return false;
    }
    remove(path.c_str());
    if (rename(tmp.c_str(), path.c_str()) != 0) {
        remove(tmp.c_str());
        return false;
    }
    return true;
}

struct ZdirInfo {
    size_t engOff = 0, polOff = 0, gmfOff = 0;
    bool hasEng = false, hasPol = false, hasGmf = false;
    uint32_t gmfFile = 0, gmfSector = 0, gmfSize = 0;
};

inline bool parseZdir(const std::vector<unsigned char>& raw, ZdirInfo& out) {
    out = {};
    if (raw.empty() || raw.size() % kZdirEntry != 0) return false;
    for (size_t i = 0; i < raw.size(); i += kZdirEntry) {
        uint32_t h = rd32(&raw[i]);
        if (h == kHashEnglish) {
            out.engOff = i;
            out.hasEng = true;
        } else if (h == kHashPolish) {
            out.polOff = i;
            out.hasPol = true;
        } else if (h == kHashGmf) {
            out.gmfOff = i;
            out.hasGmf = true;
            out.gmfFile = rd32(&raw[i + 4]);
            out.gmfSector = rd32(&raw[i + 8]);
            out.gmfSize = rd32(&raw[i + 16]);
        }
    }
    return out.hasEng && out.hasPol && out.hasGmf && out.gmfFile == 0 &&
           out.gmfSize >= 16 && out.gmfSize <= kMaxGmfSize;
}

inline int findGmfHash(const std::vector<unsigned char>& gmf, uint32_t target, size_t& byteOff) {
    if (gmf.size() < 16 || rd32(&gmf[8]) != kGmfMagic) return -1;
    uint32_t count = rd32(&gmf[12]);
    if (count == 0 || count > 4096 || uint64_t(16) + uint64_t(count) * kGmfEntry > gmf.size()) return -1;
    for (uint32_t i = 0; i < count; ++i) {
        size_t off = 16 + size_t(i) * kGmfEntry;
        if (rd32(&gmf[off]) == target) {
            byteOff = off;
            return int(i);
        }
    }
    return -1;
}

inline bool zdirSwapped(const std::vector<unsigned char>& raw, const ZdirInfo& info) {
    return std::memcmp(&raw[info.engOff + 4], &raw[info.polOff + 4], kZdirEntry - 4) == 0;
}

inline bool detect(const string& root = "sdmc:") {
    struct stat st{};
    return !installer::info(zdirPath(root), st) && S_ISREG(st.st_mode) &&
           !installer::info(zz0Path(root), st) && S_ISREG(st.st_mode);
}

inline Status inspect(const string& root = "sdmc:") {
    if (!detect(root)) return Status::Missing;
    std::vector<unsigned char> zdir;
    ZdirInfo info;
    if (!readAll(zdirPath(root), kMaxZdirSize, zdir) || !parseZdir(zdir, info))
        return Status::Unsupported;
    bool swapped = zdirSwapped(zdir, info);
    struct stat st{};
    if (!installer::info(gmfPath(root), st) && S_ISREG(st.st_mode)) {
        std::vector<unsigned char> hdr;
        if (!readSlice(gmfPath(root), 0, std::min<uint64_t>(uint64_t(st.st_size), 4096), hdr))
            return Status::Unsupported;
        if (hdr.size() >= 16 && rd32(&hdr[8]) == kGmfMagic) {
            uint32_t count = rd32(&hdr[12]);
            size_t need = 16 + size_t(count) * kGmfEntry;
            if (count > 0 && count <= 4096 && need <= uint64_t(st.st_size)) {
                if (hdr.size() < need && !readSlice(gmfPath(root), 0, need, hdr))
                    return Status::Unsupported;
                size_t dummy = 0;
                if (swapped && findGmfHash(hdr, kHashEnglishOff, dummy) >= 0) return Status::Enabled;
                if (findGmfHash(hdr, kHashEnglish, dummy) >= 0 || findGmfHash(hdr, kHashEnglishOff, dummy) >= 0)
                    return Status::Ready;
            }
        }
        return Status::Unsupported;
    }
    std::vector<unsigned char> gmfHdr;
    uint64_t gmfBase = uint64_t(info.gmfSector) * kSectorSize;
    if (!readSlice(zz0Path(root), gmfBase, std::min<size_t>(info.gmfSize, 4096), gmfHdr))
        return Status::Unsupported;
    if (gmfHdr.size() < 16 || rd32(&gmfHdr[8]) != kGmfMagic) return Status::Unsupported;
    uint32_t count = rd32(&gmfHdr[12]);
    size_t need = 16 + size_t(count) * kGmfEntry;
    if (count == 0 || count > 4096 || need > info.gmfSize) return Status::Unsupported;
    if (gmfHdr.size() < need && !readSlice(zz0Path(root), gmfBase, need, gmfHdr))
        return Status::Unsupported;
    size_t dummy = 0;
    return findGmfHash(gmfHdr, kHashEnglish, dummy) >= 0 ? Status::Ready : Status::Unsupported;
}

inline bool backupIfMissing(const string& src, const string& bak, uint64_t limit) {
    if (!installer::missing(bak)) return true;
    std::vector<unsigned char> data;
    return readAll(src, limit, data) && writeAtomic(bak, data.data(), data.size());
}

inline bool restoreBackup(const string& dst, const string& bak, uint64_t limit) {
    if (installer::missing(bak)) return true;
    std::vector<unsigned char> data;
    if (!readAll(bak, limit, data) || !writeAtomic(dst, data.data(), data.size())) return false;
    remove(bak.c_str());
    return true;
}

// Store `data` as the current original. An older, different backup is kept once as .old.
inline bool refreshBackup(const string& bak, const std::vector<unsigned char>& data, uint64_t limit) {
    if (!installer::missing(bak)) {
        std::vector<unsigned char> old;
        if (readAll(bak, limit, old) && old == data) return true;
        if (installer::missing(bak + ".old") && rename(bak.c_str(), (bak + ".old").c_str()) != 0) return false;
    }
    return writeAtomic(bak, data.data(), data.size());
}

inline constexpr char kTomlMark[] = "# --- Language (added by NX Translate) ---";
inline constexpr char kTomlNote[] = "# 11 = Polish (XC_LANGUAGE_POLISH on Xbox 360)";
inline constexpr char kTomlLine[] = "user_language = 11";

inline string trimmed(const string& s) {
    size_t a = s.find_first_not_of(" \t\r\n");
    return a == string::npos ? "" : s.substr(a, s.find_last_not_of(" \t\r\n") - a + 1);
}
// Value of an active (not commented out) user_language line, or false.
inline bool languageLine(const string& raw, string& value) {
    string line = trimmed(raw);
    const string key = "user_language";
    if (line.compare(0, key.size(), key) != 0) return false;
    size_t eq = line.find_first_not_of(" \t", key.size());
    if (eq == string::npos || line[eq] != '=') return false;
    value = trimmed(line.substr(eq + 1, line.find('#', eq) - eq - 1));
    return true;
}
template <class Visit>
void eachLine(const string& txt, Visit visit) {
    for (size_t pos = 0; pos < txt.size();) {
        size_t end = txt.find('\n', pos);
        end = end == string::npos ? txt.size() : end + 1;
        visit(txt.substr(pos, end - pos));
        pos = end;
    }
}
inline bool hasLanguage(const string& txt) {
    bool found = false;
    string value;
    eachLine(txt, [&](const string& line) { found |= languageLine(line, value); });
    return found;
}
// A key after a [section] header would belong to that section, so go above all of them.
inline string addLanguage(string txt) {
    const string block = string(kTomlMark) + "\n" + kTomlNote + "\n" + kTomlLine + "\n";
    bool sections = false;
    eachLine(txt, [&](const string& line) { sections |= trimmed(line).starts_with("["); });
    if (sections) return block + "\n" + txt;
    while (!txt.empty() && (txt.back() == '\n' || txt.back() == '\r')) txt.pop_back();
    return txt + "\n\n" + block;
}
// Drop only what addLanguage() wrote. A value changed by the user stays.
inline string removeLanguage(const string& txt) {
    string out, value;
    bool done = false;
    eachLine(txt, [&](const string& line) {
        string t = trimmed(line);
        if (t == kTomlMark || t == kTomlNote) return;
        if (!done && languageLine(line, value) && value == "11") {
            done = true;
            return;
        }
        if (done && out.empty() && t.empty()) return;
        out += line;
    });
    return out;
}
inline bool revertToml(const string& root) {
    const string path = tomlPath(root), bak = tomlBak(root);
    if (installer::missing(bak)) return true;
    std::vector<unsigned char> raw, old;
    if (installer::missing(path)) return restoreBackup(path, bak, kMaxTomlSize);
    if (!readAll(path, kMaxTomlSize, raw) || !readAll(bak, kMaxTomlSize, old)) return false;
    const string now(raw.begin(), raw.end()), before(old.begin(), old.end());
    const string clean = now.find(kTomlMark) != string::npos || !hasLanguage(before) ? removeLanguage(now) : now;
    // Untouched since enable(): put back the exact original, otherwise keep the user's edits.
    if (trimmed(clean) == trimmed(before)) return restoreBackup(path, bak, kMaxTomlSize);
    if (clean != now && !writeAtomic(path, reinterpret_cast<const unsigned char*>(clean.data()), clean.size()))
        return false;
    remove(bak.c_str());
    return true;
}

inline bool enable(const string& root, string& err) {
    err.clear();
    if (!detect(root)) {
        err = "Nie znaleziono portu nfsmw-nx";
        return false;
    }
    // 1. Read original ZDIR. A file without our change is the original, even next to an
    //    older .bak. Otherwise use the .bak, so re-running is idempotent.
    std::vector<unsigned char> zdirOrig;
    ZdirInfo info;
    bool zdirOk = readAll(zdirPath(root), kMaxZdirSize, zdirOrig) && parseZdir(zdirOrig, info);
    const bool zdirFresh = zdirOk && !zdirSwapped(zdirOrig, info);
    if (!zdirFresh && !installer::missing(zdirBak(root)))
        zdirOk = readAll(zdirBak(root), kMaxZdirSize, zdirOrig) && parseZdir(zdirOrig, info);
    if (!zdirOk) {
        err = "ZDIR.BIN nie zawiera ENGLISH.BIN / POLISH.BIN";
        return false;
    }
    // 2. Build patched Global/GlobalMemoryFile.bin (never touch ZZDATA0.BIN)
    //    A loose file without our change belongs to the user. One with our change is rebuilt
    //    from its .bak or from ZZDATA0.BIN, which may be newer than the last enable().
    std::vector<unsigned char> gmf;
    size_t entryOff = 0;
    bool userGmf = false;
    if (!installer::missing(gmfPath(root))) {
        if (!readAll(gmfPath(root), kMaxGmfSize, gmf)) {
            err = "Nie można odczytać GlobalMemoryFile.bin";
            return false;
        }
        userGmf = findGmfHash(gmf, kHashEnglishOff, entryOff) < 0;
    }
    if (!userGmf) {
        if (!installer::missing(gmfBak(root))) {
            if (!readAll(gmfBak(root), kMaxGmfSize, gmf)) {
                err = "Nie można odczytać GlobalMemoryFile.bin.bak";
                return false;
            }
        } else if (!readSlice(zz0Path(root), uint64_t(info.gmfSector) * kSectorSize, info.gmfSize, gmf)) {
            err = "Nie można odczytać GLOBALMEMORYFILE z ZZDATA0.BIN";
            return false;
        }
    }
    if (findGmfHash(gmf, kHashEnglish, entryOff) >= 0) {
        if (userGmf && !refreshBackup(gmfBak(root), gmf, kMaxGmfSize)) {
            err = "Błąd kopii zapasowej GlobalMemoryFile.bin";
            return false;
        }
        wr32(&gmf[entryOff], kHashEnglishOff);
    } else if (findGmfHash(gmf, kHashEnglishOff, entryOff) < 0) {
        err = "Brak wpisu ENGLISH.BIN w GlobalMemoryFile.bin";
        return false;
    }
    if (!installer::mkdirSafe(gmfDir(root)) || !writeAtomic(gmfPath(root), gmf.data(), gmf.size())) {
        err = "Błąd zapisu Global/GlobalMemoryFile.bin";
        return false;
    }
    // 3. Back up & patch ZDIR.BIN
    if (!(zdirFresh ? refreshBackup(zdirBak(root), zdirOrig, kMaxZdirSize)
                    : backupIfMissing(zdirPath(root), zdirBak(root), kMaxZdirSize))) {
        err = "Błąd kopii zapasowej ZDIR.BIN";
        return false;
    }
    auto zdirNew = zdirOrig;
    std::memcpy(&zdirNew[info.engOff + 4], &zdirNew[info.polOff + 4], kZdirEntry - 4);
    if (!writeAtomic(zdirPath(root), zdirNew.data(), zdirNew.size())) {
        err = "Błąd zapisu ZDIR.BIN";
        return false;
    }
    // 4. Optional nfsmw.toml user_language = 11
    if (!installer::missing(tomlPath(root))) {
        std::vector<unsigned char> raw;
        if (readAll(tomlPath(root), kMaxTomlSize, raw)) {
            string txt(raw.begin(), raw.end());
            if (!hasLanguage(txt)) {
                if (!backupIfMissing(tomlPath(root), tomlBak(root), kMaxTomlSize)) {
                    err = "Błąd kopii zapasowej nfsmw.toml";
                    return false;
                }
                txt = addLanguage(txt);
                if (!writeAtomic(tomlPath(root), reinterpret_cast<const unsigned char*>(txt.data()), txt.size())) {
                    err = "Błąd zapisu nfsmw.toml";
                    return false;
                }
            }
        }
    }
    return true;
}

inline bool revert(const string& root, string& err) {
    err.clear();
    // Files replaced since enable() are already originals. Never put an older .bak over them.
    std::vector<unsigned char> now;
    ZdirInfo info;
    size_t entry = 0;
    const bool zdirFresh = readAll(zdirPath(root), kMaxZdirSize, now) && parseZdir(now, info) && !zdirSwapped(now, info);
    if (!zdirFresh && !restoreBackup(zdirPath(root), zdirBak(root), kMaxZdirSize)) {
        err = "Błąd przywracania ZDIR.BIN.bak";
        return false;
    }
    const bool gmfFresh = readAll(gmfPath(root), kMaxGmfSize, now) && findGmfHash(now, kHashEnglish, entry) >= 0;
    if (!gmfFresh && !installer::missing(gmfBak(root))) {
        if (!restoreBackup(gmfPath(root), gmfBak(root), kMaxGmfSize)) {
            err = "Błąd przywracania GlobalMemoryFile.bin.bak";
            return false;
        }
    } else if (!installer::missing(gmfPath(root))) {
        std::vector<unsigned char> gmf;
        size_t dummy = 0;
        if (readAll(gmfPath(root), kMaxGmfSize, gmf) && findGmfHash(gmf, kHashEnglishOff, dummy) >= 0) {
            if (remove(gmfPath(root).c_str()) != 0) {
                err = "Błąd usuwania GlobalMemoryFile.bin";
                return false;
            }
        }
    }
    if (!revertToml(root)) {
        err = "Błąd przywracania nfsmw.toml.bak";
        return false;
    }
    return true;
}
}
