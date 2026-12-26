#pragma once
#include "download.hpp"
#include "special.hpp"
#include <cstring>

// Downloads and SHA-256-verifies NXT-SPEC-1 bundles for supported special.hpp profiles
// directly from NXTranslate-feed over Wi-Fi, then stages them into switch/NXTranslate/special/
// so existing special::change() handles installation and rollback identically to local packs.
namespace specialdl {
using special::Paths;
using special::Profile;
using special::Progress;
using std::string;

inline constexpr char Magic[] = "NXT-SPEC-1\n";
inline constexpr size_t MagicLen = sizeof(Magic) - 1;
inline constexpr uint32_t MaxEntries = 9000;
inline constexpr uint64_t MaxPackOverhead = 4ULL * 1024 * 1024;
inline constexpr char FeedBase[] = "https://github.com/TieruYT/NXTranslate-feed/releases/download/feed";

inline bool hasWifi(const Profile& p) { return special::hasWifi(p); }

inline string assetName(const Profile& p) {
    return string("spec-") + p.id + "-" + string(p.dataHash, 12) + ".nxt";
}

inline uint16_t rd16(const unsigned char* b) {
    return uint16_t(uint16_t(b[0]) | (uint16_t(b[1]) << 8));
}
inline uint32_t rd32(const unsigned char* b) {
    return uint32_t(b[0]) | (uint32_t(b[1]) << 8) | (uint32_t(b[2]) << 16) | (uint32_t(b[3]) << 24);
}
inline uint64_t rd64(const unsigned char* b) {
    uint64_t v = 0;
    for (int i = 0; i < 8; ++i) v |= uint64_t(b[i]) << (i * 8);
    return v;
}

inline bool validRel(const string& rel) {
    if (rel.empty() || rel.size() > 320 || rel.front() == '/' || rel.back() == '/') return false;
    if (rel.find('\\') != string::npos || rel.find(':') != string::npos) return false;
    for (unsigned char c : rel) if (c < 32 || c == 127) return false;
    size_t pos = 0;
    while (pos < rel.size()) {
        size_t slash = rel.find('/', pos);
        string seg = rel.substr(pos, slash == string::npos ? string::npos : slash - pos);
        if (seg.empty() || seg == "." || seg == ".." || seg == "nx-owner.txt") return false;
        if (slash == string::npos) break;
        pos = slash + 1;
    }
    return true;
}

inline bool ensureParents(const string& base, const string& rel) {
    size_t pos = 0;
    string cur = base;
    while (true) {
        size_t slash = rel.find('/', pos);
        if (slash == string::npos) return true;
        cur += "/" + rel.substr(pos, slash - pos);
        if (!installer::mkdirSafe(cur)) return false;
        pos = slash + 1;
    }
}

// Used strictly for our own staging directories (dl-tmp/) and never on user folders.
inline bool removeTree(const string& path) {
    struct stat st{};
    if (installer::info(path, st) != 0) return errno == ENOENT;
    if (!S_ISDIR(st.st_mode)) return remove(path.c_str()) == 0;
    std::vector<string> leaves;
    wonder::each(path, [&](const string& leaf) {
        if (leaf != "." && leaf != "..") leaves.push_back(leaf);
        return true;
    });
    bool ok = true;
    for (const auto& leaf : leaves)
        if (!removeTree(path + "/" + leaf)) ok = false;
    return rmdir(path.c_str()) == 0 && ok;
}

inline bool writeOwner(const string& dir, const string& id, const string& digest) {
    string content = id + " " + digest + "\n";
    string path = dir + "/nx-owner.txt";
    FILE* fp = fopen(path.c_str(), "wb");
    if (!fp) return false;
    bool ok = fwrite(content.data(), 1, content.size(), fp) == content.size();
    return fclose(fp) == 0 && ok;
}

enum class Phase : uint8_t { Download, Unpack, Verify };
using PhaseFn = std::function<void(Phase)>;

inline bool unpack(const string& packPath, const Paths& x, const Profile& p, Progress report, string& err,
                   const PhaseFn& onPhase = {}) {
    if (onPhase) onPhase(Phase::Unpack);
    err.clear();
    if (!x.safe() || !installer::initCrypto()) {
        err = "Niebezpieczna ścieżka docelowa";
        return false;
    }
    for (const auto& dir : {x.sd + "/switch", x.sd + "/switch/NXTranslate",
                            x.sd + "/switch/NXTranslate/special", x.box}) {
        if (!installer::mkdirSafe(dir)) {
            err = "Nie można utworzyć folderu staging";
            return false;
        }
    }
    const string tmp = x.box + "/dl-tmp";
    const string tmpData = tmp + "/data";
    const string tmpPatch = tmp + "/patch";
    removeTree(tmp);
    auto cleanup = [&]() { removeTree(tmp); };

    if (!installer::mkdirSafe(tmp) || !installer::mkdirSafe(tmpData) ||
        (*p.ipsName && !installer::mkdirSafe(tmpPatch))) {
        cleanup();
        err = "Błąd tworzenia folderów tymczasowych";
        return false;
    }

    FILE* fp = fopen(packPath.c_str(), "rb");
    if (!fp) {
        cleanup();
        err = "Nie można otworzyć pobranej paczki";
        return false;
    }
    auto closeFp = [&]() {
        if (fp) { fclose(fp); fp = nullptr; }
    };

    unsigned char hdr[MagicLen + 4]{};
    if (fread(hdr, 1, sizeof(hdr), fp) != sizeof(hdr) || std::memcmp(hdr, Magic, MagicLen) != 0) {
        closeFp(); cleanup();
        err = "Nieprawidłowy nagłówek paczki";
        return false;
    }
    uint32_t count = rd32(hdr + MagicLen);
    if (count == 0 || count > MaxEntries) {
        closeFp(); cleanup();
        err = "Nieprawidłowa liczba plików w paczce";
        return false;
    }

    bool needIps = *p.ipsName != '\0';
    size_t dataCount = 0, ipsCount = 0;
    uint64_t dataBytes = 0, ipsBytes = 0, done = 0;
    std::vector<unsigned char> buf(65536);

    for (uint32_t i = 0; i < count; ++i) {
        if (!report(done)) {
            closeFp(); cleanup();
            err = "Anulowano";
            return false;
        }
        unsigned char eh[3]{};
        if (fread(eh, 1, sizeof(eh), fp) != sizeof(eh)) {
            closeFp(); cleanup();
            err = "Uszkodzony wpis paczki";
            return false;
        }
        uint8_t target = eh[0];
        uint16_t rlen = rd16(eh + 1);
        if ((target != 0 && target != 1) || (target == 1 && !needIps) || rlen == 0 || rlen > 320) {
            closeFp(); cleanup();
            err = "Niedozwolony cel wpisu paczki";
            return false;
        }
        string rel(rlen, '\0');
        unsigned char sb[8]{};
        if (fread(rel.data(), 1, rlen, fp) != rlen || fread(sb, 1, sizeof(sb), fp) != sizeof(sb) || !validRel(rel)) {
            closeFp(); cleanup();
            err = "Nieprawidłowa ścieżka pliku w paczce";
            return false;
        }
        uint64_t fsz = rd64(sb);
        if (target == 0) {
            if (fsz > p.bytes - dataBytes || ++dataCount > p.files) {
                closeFp(); cleanup();
                err = "Przekroczony rozmiar danych paczki";
                return false;
            }
            dataBytes += fsz;
        } else {
            if (rel != p.ipsName || fsz > 65536ULL - ipsBytes || ++ipsCount > 1) {
                closeFp(); cleanup();
                err = "Nieprawidłowy plik IPS w paczce";
                return false;
            }
            ipsBytes += fsz;
        }
        const string root = target == 0 ? tmpData : tmpPatch;
        if (!ensureParents(root, rel)) {
            closeFp(); cleanup();
            err = "Błąd tworzenia podfolderów";
            return false;
        }
        FILE* out = fopen((root + "/" + rel).c_str(), "wb");
        if (!out) {
            closeFp(); cleanup();
            err = "Błąd zapisu pliku na SD";
            return false;
        }
        uint64_t left = fsz;
        bool writeOk = true;
        while (left > 0) {
            size_t want = size_t(std::min<uint64_t>(left, buf.size()));
            size_t got = fread(buf.data(), 1, want, fp);
            if (got != want || fwrite(buf.data(), 1, got, out) != got) {
                writeOk = false;
                break;
            }
            left -= got;
            done += got;
            if (!report(done)) {
                writeOk = false;
                err = "Anulowano";
                break;
            }
        }
        if (fclose(out) != 0 || !writeOk) {
            closeFp(); cleanup();
            if (err.empty()) err = "Błąd rozpakowywania na SD";
            return false;
        }
    }
    int trailing = fgetc(fp);
    bool eofOk = trailing == EOF && !ferror(fp);
    closeFp();
    if (!eofOk || dataCount != p.files || (needIps && ipsCount != 1)) {
        cleanup();
        err = "Niepełna paczka";
        return false;
    }

    // Verify exact SHA-256 manifest against hardcoded special::Profile
    if (onPhase) onPhase(Phase::Verify);
    special::Check chk{p, report};
    if (chk.treeSpec(tmpData, p.id, p.files, p.bytes, p.dataHash, false, false) != special::Kind::Manual ||
        (needIps && chk.treeSpec(tmpPatch, p.id, 1, 65536ULL, p.ipsHash, true, false) != special::Kind::Manual)) {
        cleanup();
        err = "Nieprawidłowa suma kontrolna SHA-256";
        return false;
    }
    if (!writeOwner(tmpData, p.id, p.dataHash) || (needIps && !writeOwner(tmpPatch, p.id, p.ipsHash))) {
        cleanup();
        err = "Błąd zapisu nx-owner.txt";
        return false;
    }
    if (!installer::missing(x.data) || (needIps && !installer::missing(x.patch))) {
        cleanup();
        err = "Folder paczki już istnieje";
        return false;
    }
    if (rename(tmpData.c_str(), x.data.c_str()) != 0) {
        cleanup();
        err = "Błąd przenoszenia danych do special/";
        return false;
    }
    if (needIps && rename(tmpPatch.c_str(), x.patch.c_str()) != 0) {
        rename(x.data.c_str(), tmpData.c_str());
        cleanup();
        err = "Błąd przenoszenia IPS do special/";
        return false;
    }
    cleanup();
    return true;
}

// Swap an earlier pack for the current one. The old files leave only after the
// new ones are downloaded and verified, and return when the swap fails.
template<class Report, class Fetch>
inline bool replace(const Paths& x, const Profile& p, const string& version, bool installed,
                    Report report, Fetch download, string& err) {
    special::Check chk{p, report};
    const auto* o = chk.old(x);
    if (!o) { err = "Zmieniono pliki starszej paczki"; return false; }
    const bool live = !installer::available(x.live);
    const string keep = x.box + "/old-" + string(o->dataHash).substr(0, 12);
    err = "Nie można odłożyć starszej paczki";
    if (!removeTree(keep) || (!live && rename(x.data.c_str(), keep.c_str()) != 0)) return false;
    err.clear();
    if (!download()) {
        if (!live) rename(keep.c_str(), x.data.c_str());
        return false;
    }
    bool aside = !live || rename(x.live.c_str(), keep.c_str()) == 0;
    if (aside && special::change(x, p, version, installed, special::State::LocalReady, report)) {
        removeTree(keep);
        return true;
    }
    removeTree(x.data);
    if (aside) rename(keep.c_str(), (live ? x.live : x.data).c_str());
    err = "Przerwano. Starsza paczka działa dalej.";
    return false;
}

template<class Report>
inline bool fetch(const Paths& x, const Profile& p, const feed::Config& cfg, Report report, string& err,
                  const PhaseFn& onPhase = {}) {
    err.clear();
    if (!special::hasWifi(p)) {
        err = "Ta paczka nie jest jeszcze dostępna przez Wi-Fi";
        return false;
    }
    if (!x.safe() || !installer::mkdirSafe(x.sd + "/switch") ||
        !installer::mkdirSafe(x.sd + "/switch/NXTranslate") ||
        !installer::mkdirSafe(x.sd + "/switch/NXTranslate/special") ||
        !installer::mkdirSafe(x.box)) {
        err = "Nie można przygotować folderu pobierania";
        return false;
    }
    const string partial = x.box + "/dl.partial";
    remove(partial.c_str());
    if (onPhase) onPhase(Phase::Download);
    feed::Transfer tr;
    tr.limit = special::wifiPackSize(p);
    tr.progress = report;
    tr.file = fopen(partial.c_str(), "wb");
    if (!tr.file) {
        err = "Nie można utworzyć pliku tymczasowego";
        return false;
    }
    auto st = tr.get(cfg, assetName(p));
    bool closed = fclose(tr.file) == 0;
    if (st != batch::State::Ready || !closed) {
        remove(partial.c_str());
        err = st == batch::State::Cancelled ? "Anulowano" : "Nie udało się pobrać paczki (sprawdź Wi-Fi)";
        return false;
    }
    bool ok = unpack(partial, x, p, report, err, onPhase);
    remove(partial.c_str());
    return ok;
}
}
