#include <cassert>
#include <filesystem>
#include <iostream>
#include "nfsmw_pl.hpp"

namespace fs = std::filesystem;

static void writeFile(const fs::path& p, const std::vector<unsigned char>& data) {
    fs::create_directories(p.parent_path());
    FILE* fp = fopen(p.string().c_str(), "wb");
    assert(fp);
    assert(data.empty() || fwrite(data.data(), 1, data.size(), fp) == data.size());
    assert(fclose(fp) == 0);
}

static std::vector<unsigned char> readFile(const fs::path& p) {
    std::vector<unsigned char> out;
    assert(nfsmw::readAll(p.string(), nfsmw::kMaxGmfSize, out));
    return out;
}

int main(int argc, char** argv) {
    assert(argc == 2);
    const fs::path root = fs::path(argv[1]) / "sd_nfsmw";
    fs::remove_all(root);

    // 1. Missing port
    assert(!nfsmw::detect(root.string()));
    assert(nfsmw::inspect(root.string()) == nfsmw::Status::Missing);

    // 2. Build synthetic nfsmw-nx directory matching real Xbox 360 layout
    const fs::path nfs = root / "switch/nfsmw-nx/game_root/NFS";
    fs::create_directories(nfs);

    // Synthetic GMF (magic + count=2 + 2 entries of 20B + payload)
    std::vector<unsigned char> gmf(128, 0);
    nfsmw::wr32(&gmf[8], nfsmw::kGmfMagic);
    nfsmw::wr32(&gmf[12], 2);
    nfsmw::wr32(&gmf[16], 0xda18a301u); // unrelated entry [0]
    nfsmw::wr32(&gmf[36], nfsmw::kHashEnglish); // entry [1] = ENGLISH.BIN
    nfsmw::wr32(&gmf[40], 64);
    nfsmw::wr32(&gmf[44], 32);
    nfsmw::wr32(&gmf[48], 32);
    nfsmw::wr32(&gmf[52], 0x008c6000u);

    // Place GMF at sector 2 inside ZZDATA0.BIN
    std::vector<unsigned char> zz0(2 * 2048 + gmf.size(), 0xAA);
    std::copy(gmf.begin(), gmf.end(), zz0.begin() + 2 * 2048);
    writeFile(nfs / "ZZDATA0.BIN", zz0);

    // Synthetic ZDIR.BIN with 3 entries: ENG, GMF, POL
    std::vector<unsigned char> zdir(3 * 24, 0);
    auto putZ = [&](size_t idx, uint32_t h, uint32_t f, uint32_t sec, uint32_t g, uint32_t sz, uint32_t f5) {
        unsigned char* p = &zdir[idx * 24];
        nfsmw::wr32(p + 0, h);
        nfsmw::wr32(p + 4, f);
        nfsmw::wr32(p + 8, sec);
        nfsmw::wr32(p + 12, g);
        nfsmw::wr32(p + 16, sz);
        nfsmw::wr32(p + 20, f5);
    };
    putZ(0, nfsmw::kHashEnglish, 4, 100, 500, 232392, 0xa578a2abu);
    putZ(1, nfsmw::kHashGmf, 0, 2, 2, uint32_t(gmf.size()), 0x12345678u);
    putZ(2, nfsmw::kHashPolish, 4, 200, 600, 242568, 0xb13e1242u);
    writeFile(nfs / "ZDIR.BIN", zdir);

    const std::string tomlOrig = "input_xbox_layout = false\n";
    writeFile(root / "switch/nfsmw-nx/nfsmw.toml", {tomlOrig.begin(), tomlOrig.end()});

    assert(nfsmw::detect(root.string()));
    assert(nfsmw::inspect(root.string()) == nfsmw::Status::Ready);

    // 3. Enable Polish
    std::string err;
    assert(nfsmw::enable(root.string(), err));
    assert(err.empty());
    assert(nfsmw::inspect(root.string()) == nfsmw::Status::Enabled);

    // ZZDATA0.BIN must remain untouched
    assert(readFile(nfs / "ZZDATA0.BIN") == zz0);

    // ZDIR.BIN must keep ENG hash while matching POL fields 1..5
    auto zdirNew = readFile(nfs / "ZDIR.BIN");
    assert(nfsmw::rd32(&zdirNew[0]) == nfsmw::kHashEnglish);
    assert(nfsmw::rd32(&zdirNew[4]) == 4);
    assert(nfsmw::rd32(&zdirNew[8]) == 200);
    assert(nfsmw::rd32(&zdirNew[12]) == 600);
    assert(nfsmw::rd32(&zdirNew[16]) == 242568);
    assert(nfsmw::rd32(&zdirNew[20]) == 0xb13e1242u);
    assert(readFile(nfs / "ZDIR.BIN.bak") == zdir);

    // Loose GlobalMemoryFile.bin must differ by exactly 1 byte (0x63 -> 0x64)
    auto gmfNew = readFile(root / "switch/nfsmw-nx/game_root/Global/GlobalMemoryFile.bin");
    assert(gmfNew.size() == gmf.size());
    size_t diffs = 0;
    for (size_t i = 0; i < gmf.size(); ++i) {
        if (gmf[i] != gmfNew[i]) {
            assert(i == 36 && gmf[i] == 0x63 && gmfNew[i] == 0x64);
            ++diffs;
        }
    }
    assert(diffs == 1);

    // nfsmw.toml must have user_language = 11 and backup
    auto tomlNew = readFile(root / "switch/nfsmw-nx/nfsmw.toml");
    std::string tomlStr(tomlNew.begin(), tomlNew.end());
    assert(tomlStr.find("user_language = 11") != std::string::npos);
    auto tomlBakData = readFile(root / "switch/nfsmw-nx/nfsmw.toml.bak");
    assert(std::string(tomlBakData.begin(), tomlBakData.end()) == tomlOrig);

    // 4. Idempotent re-enable
    assert(nfsmw::enable(root.string(), err));
    assert(nfsmw::inspect(root.string()) == nfsmw::Status::Enabled);

    // 5. Revert back to original English
    assert(nfsmw::revert(root.string(), err));
    assert(err.empty());
    assert(nfsmw::inspect(root.string()) == nfsmw::Status::Ready);
    assert(readFile(nfs / "ZDIR.BIN") == zdir);
    assert(!fs::exists(nfs / "ZDIR.BIN.bak"));
    assert(!fs::exists(root / "switch/nfsmw-nx/game_root/Global/GlobalMemoryFile.bin"));
    auto tomlRestored = readFile(root / "switch/nfsmw-nx/nfsmw.toml");
    assert(std::string(tomlRestored.begin(), tomlRestored.end()) == tomlOrig);
    assert(!fs::exists(root / "switch/nfsmw-nx/nfsmw.toml.bak"));

    // 6. Safety: revert must NOT delete an unrelated loose GlobalMemoryFile.bin
    std::vector<unsigned char> customGmf = gmf;
    nfsmw::wr32(&customGmf[36], 0xdeadbeefu);
    writeFile(root / "switch/nfsmw-nx/game_root/Global/GlobalMemoryFile.bin", customGmf);
    assert(nfsmw::revert(root.string(), err));
    assert(fs::exists(root / "switch/nfsmw-nx/game_root/Global/GlobalMemoryFile.bin"));

    fs::remove(root / "switch/nfsmw-nx/game_root/Global/GlobalMemoryFile.bin");

    // 7. Port files replaced after enable: the new files win over older backups
    const fs::path toml = root / "switch/nfsmw-nx/nfsmw.toml", loose = root / "switch/nfsmw-nx/game_root/Global/GlobalMemoryFile.bin";
    auto text = [&] { auto d = readFile(toml); return std::string(d.begin(), d.end()); };
    auto setText = [&](const std::string& s) { writeFile(toml, {s.begin(), s.end()}); };
    assert(nfsmw::enable(root.string(), err));
    auto zdirNext = zdir;
    putZ(1, nfsmw::kHashGmf, 0, 3, 2, uint32_t(gmf.size()), 0x87654321u);
    zdirNext.swap(zdir);
    // zdir is the first original again, zdirNext the updated port with its GMF one sector later
    auto gmfNext = gmf;
    gmfNext[120] = 0x5A;
    std::vector<unsigned char> zz0Next(3 * 2048 + gmfNext.size(), 0xBB);
    std::copy(gmfNext.begin(), gmfNext.end(), zz0Next.begin() + 3 * 2048);
    writeFile(nfs / "ZDIR.BIN", zdirNext);
    writeFile(nfs / "ZZDATA0.BIN", zz0Next);
    assert(nfsmw::inspect(root.string()) == nfsmw::Status::Ready);
    assert(nfsmw::revert(root.string(), err) && readFile(nfs / "ZDIR.BIN") == zdirNext);
    assert(nfsmw::enable(root.string(), err) && nfsmw::inspect(root.string()) == nfsmw::Status::Enabled);
    assert(nfsmw::rd32(&readFile(nfs / "ZDIR.BIN")[24 + 20]) == 0x87654321u);
    assert(readFile(nfs / "ZDIR.BIN.bak") == zdirNext && readFile(nfs / "ZDIR.BIN.bak.old") == zdir);
    assert(readFile(loose)[120] == 0x5A);
    assert(nfsmw::enable(root.string(), err) && readFile(nfs / "ZDIR.BIN.bak") == zdirNext);
    assert(nfsmw::revert(root.string(), err) && readFile(nfs / "ZDIR.BIN") == zdirNext && !fs::exists(loose));

    // 8. nfsmw.toml: sections, comments, later user edits and a value set by the user
    const std::string sections = "vsync = true\n[input]\nxbox = false\n# user_language = 1\n";
    setText(sections);
    assert(nfsmw::enable(root.string(), err));
    assert(text().find("\nuser_language = 11\n") < text().find("[input]"));
    assert(nfsmw::revert(root.string(), err) && text() == sections);
    for (const std::string& original : {sections, tomlOrig}) {
        setText(original);
        assert(nfsmw::enable(root.string(), err));
        setText(text() + "mychange = 1\n");
        assert(nfsmw::revert(root.string(), err));
        assert(text().starts_with(original) && text().ends_with("mychange = 1\n"));
        assert(!nfsmw::hasLanguage(text()) && text().find("NX Translate") == std::string::npos);
        assert(!fs::exists(toml.string() + ".bak"));
    }
    // Rewritten by the game without comments: only our value goes away
    setText(tomlOrig);
    assert(nfsmw::enable(root.string(), err));
    setText("user_language = 11\nfullscreen = true\n");
    assert(nfsmw::revert(root.string(), err) && text() == "fullscreen = true\n");
    setText(tomlOrig);
    assert(nfsmw::enable(root.string(), err));
    setText("user_language = 3\n");
    assert(nfsmw::revert(root.string(), err) && text() == "user_language = 3\n");
    // Installed by an older release, which appended the key after the last section
    setText("[input]\nxbox = false\n\n# --- Language (added by NX Translate) ---\n# 11 = Polish (XC_LANGUAGE_POLISH on Xbox 360)\nuser_language = 11\n");
    writeFile(toml.string() + ".bak", {'[', 'i', 'n', 'p', 'u', 't', ']', '\n', 'x', 'b', 'o', 'x', ' ', '=', ' ', 'f', 'a', 'l', 's', 'e', '\n'});
    assert(nfsmw::revert(root.string(), err) && text() == "[input]\nxbox = false\n");
    // A language chosen by the user is left alone in both directions
    setText("user_language=1\n");
    assert(nfsmw::enable(root.string(), err) && text() == "user_language=1\n");
    assert(nfsmw::revert(root.string(), err) && text() == "user_language=1\n");

    std::cout << "nfsmw_pl unit tests OK (detect, 1-byte GMF patch, ZDIR swap, TOML, idempotency, revert, safety, replaced files, user edits)\n";
    return 0;
}
