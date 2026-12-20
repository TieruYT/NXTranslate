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
// Original files are preserved in .bak backups for clean rollback.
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

inline bool enable(const string& root, string& err) {
    err.clear();
    if (!detect(root)) {
        err = "Nie znaleziono portu nfsmw-nx";
        return false;
    }
    // 1. Read original ZDIR (prefer existing .bak so re-running is idempotent)
    std::vector<unsigned char> zdirOrig;
    const string zSrc = !installer::missing(zdirBak(root)) ? zdirBak(root) : zdirPath(root);
    ZdirInfo info;
    if (!readAll(zSrc, kMaxZdirSize, zdirOrig) || !parseZdir(zdirOrig, info)) {
        err = "ZDIR.BIN nie zawiera ENGLISH.BIN / POLISH.BIN";
        return false;
    }
    // 2. Build patched Global/GlobalMemoryFile.bin (never touch ZZDATA0.BIN)
    std::vector<unsigned char> gmf;
    bool hadLooseGmf = !installer::missing(gmfPath(root));
    bool hadGmfBak = !installer::missing(gmfBak(root));
    if (hadGmfBak) {
        if (!readAll(gmfBak(root), kMaxGmfSize, gmf)) {
            err = "Nie można odczytać GlobalMemoryFile.bin.bak";
            return false;
        }
    } else if (hadLooseGmf) {
        if (!readAll(gmfPath(root), kMaxGmfSize, gmf)) {
            err = "Nie można odczytać GlobalMemoryFile.bin";
            return false;
        }
    } else {
        if (!readSlice(zz0Path(root), uint64_t(info.gmfSector) * kSectorSize, info.gmfSize, gmf)) {
            err = "Nie można odczytać GLOBALMEMORYFILE z ZZDATA0.BIN";
            return false;
        }
    }
    size_t entryOff = 0;
    if (findGmfHash(gmf, kHashEnglish, entryOff) >= 0) {
        if (hadLooseGmf && !hadGmfBak && !backupIfMissing(gmfPath(root), gmfBak(root), kMaxGmfSize)) {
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
    if (!backupIfMissing(zdirPath(root), zdirBak(root), kMaxZdirSize)) {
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
            if (txt.find("user_language") == string::npos) {
                if (!backupIfMissing(tomlPath(root), tomlBak(root), kMaxTomlSize)) {
                    err = "Błąd kopii zapasowej nfsmw.toml";
                    return false;
                }
                while (!txt.empty() && (txt.back() == '\n' || txt.back() == '\r')) txt.pop_back();
                txt += "\n\n# --- Language (added by NX Translate) ---\n# 11 = Polish (XC_LANGUAGE_POLISH on Xbox 360)\nuser_language = 11\n";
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
    if (!restoreBackup(zdirPath(root), zdirBak(root), kMaxZdirSize)) {
        err = "Błąd przywracania ZDIR.BIN.bak";
        return false;
    }
    if (!installer::missing(gmfBak(root))) {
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
    if (!restoreBackup(tomlPath(root), tomlBak(root), kMaxTomlSize)) {
        err = "Błąd przywracania nfsmw.toml.bak";
        return false;
    }
    return true;
}
}
