#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>
#include "special_dl.hpp"

namespace fs = std::filesystem;

int main(int argc, char** argv) {
    assert(argc == 3); // <tmpDir> <special_wifi_dir>
    const fs::path root = fs::path(argv[1]) / "sd_specdl";
    const fs::path packs = fs::path(argv[2]);
    fs::remove_all(root);
    fs::create_directories(root);

    // 1. Path safety checks
    assert(specialdl::validRel("romfs/Text/Menu/Menu.asr_pl"));
    assert(specialdl::validRel("4EEA2970DF38ECE1CB72DF182C8CC4743B2E3060000000000000000000000000.ips"));
    assert(!specialdl::validRel(""));
    assert(!specialdl::validRel("/abs"));
    assert(!specialdl::validRel("../escape"));
    assert(!specialdl::validRel("a/../b"));
    assert(!specialdl::validRel("a\\b"));
    assert(!specialdl::validRel("a:b"));
    assert(!specialdl::validRel("nx-owner.txt"));
    assert(!specialdl::validRel("romfs/nx-owner.txt"));

    // 2. Test unpacking, inspecting, installing, and rolling back REAL packs (if present)
    auto okProg = [](uint64_t) { return true; };
    const char* testIds[] = {
        "010007B010FCC000", // Sniper Elite 4 (RomFS + IPS!)
        "01007BB017812000", // Portal (RomFS + ExeFS)
        "0100ABD01785C000", // Portal 2 (RomFS + ExeFS)
        "010060801843A000", // Rubber Bandits (ExeFS plugin)
        "0100207007EB2000", // Smoke and Sacrifice (ExeFS plugin)
        "0100DE600BEEE000", // Saints Row III (config.ini + IPS)
        "0100E65002BB8000", // Stardew Valley (220 files)
        "0100DFC01D57A000", // Worms Armageddon (RomFS)
        "0100854015868000", // KOTOR (RomFS)
        "0100B2C016252000", // KOTOR II (RomFS)
        "0100D680194B2000", // Pikmin 2 (RomFS)
    };
    int tested = 0;
    for (const char* id : testIds) {
        auto p = special::find(id);
        assert(p && special::hasWifi(*p));
        fs::path pack = packs / specialdl::assetName(*p);
        assert(fs::exists(pack));
        assert(fs::file_size(pack) == special::wifiPackSize(*p));

        fs::path sd = root / id;
        fs::remove_all(sd);
        fs::create_directories(sd);
        special::Paths x(sd.string(), *p);
        std::string err;
        assert(specialdl::unpack(pack.string(), x, *p, okProg, err));
        assert(err.empty());
        assert(!fs::exists(x.box + "/dl-tmp"));

        special::Check chk{*p, okProg};
        assert(chk.inspect(x, p->version, true) == special::State::LocalReady);
        assert(special::change(x, *p, p->version, true, special::State::LocalReady, okProg));
        assert(chk.inspect(x, p->version, true) == special::State::LocalActive);
        assert(special::change(x, *p, p->version, true, special::State::LocalActive, okProg));
        assert(chk.inspect(x, p->version, true) == special::State::LocalReady);
        ++tested;
    }

    // 3. Corrupted pack must fail SHA-256 and leave no dl-tmp/ or data/
    {
        auto p = special::find("0100DE600BEEE000");
        assert(p);
        fs::path src = packs / specialdl::assetName(*p);
        fs::path bad = root / "bad.nxt";
        fs::copy_file(src, bad, fs::copy_options::overwrite_existing);
        {
            std::fstream f(bad, std::ios::binary | std::ios::in | std::ios::out);
            f.seekp(-1, std::ios::end);
            char c = 0;
            f.get(c);
            f.seekp(-1, std::ios::end);
            f.put(char(c ^ 0xFF));
        }
        fs::path sd = root / "corrupt";
        fs::create_directories(sd);
        special::Paths x(sd.string(), *p);
        std::string err;
        assert(!specialdl::unpack(bad.string(), x, *p, okProg, err));
        assert(!err.empty());
        assert(!fs::exists(x.box + "/dl-tmp"));
        assert(!fs::exists(x.data));
        assert(!fs::exists(x.patch));
    }

    std::cout << "special_dl tests OK: " << tested << "/11 real packs unpacked, SHA-256 verified, installed & rolled back; corrupt rejected\n";
    return 0;
}
