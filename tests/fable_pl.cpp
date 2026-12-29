#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>
#include "fable_pl.hpp"

namespace fs = std::filesystem;

static std::string readBin(const fs::path& p) {
    std::ifstream f(p, std::ios::binary);
    return {std::istreambuf_iterator<char>(f), std::istreambuf_iterator<char>()};
}
static void writeBin(const fs::path& p, const std::string& s) {
    fs::create_directories(p.parent_path());
    std::ofstream f(p, std::ios::binary);
    f.write(s.data(), std::streamsize(s.size()));
}

int main(int argc, char** argv) {
    assert(argc == 3);
    fs::path tmp = fs::path(argv[1]) / "sd_fable";
    fs::remove_all(tmp);
    std::string root = tmp.string();

    assert(!fablepl::detect(root));
    assert(fablepl::inspect(root) == fablepl::Status::Missing);

    std::string origText = std::string("biz!") + "ORIGINAL_TEXT";
    std::string origFonts = std::string("biz!") + "ORIGINAL_FONTS";
    std::string origToml = "# test\nlanguage = \"auto\"\nfps_cap = 30\n";

    writeBin(tmp / "switch/fable/game/Data/lang/English/text.biz", origText);
    writeBin(tmp / "switch/fable/game/Data/lang/English/fonts.biz", origFonts);
    writeBin(tmp / "switch/fable/fable-settings.toml", origToml);

    assert(fablepl::detect(root));
    assert(fablepl::inspect(root) == fablepl::Status::Ready);

    std::string bundle = readBin(argv[2]);
    std::string err;

    // Tampered bundle must fail without modifying originals
    std::string bad = bundle;
    bad[bad.size() / 2] ^= 1;
    assert(!fablepl::install(root, bad, err));
    assert(readBin(tmp / "switch/fable/game/Data/lang/English/text.biz") == origText);
    assert(fablepl::inspect(root) == fablepl::Status::Ready);

    // Real bundle installs cleanly and backs up originals
    assert(fablepl::install(root, bundle, err));
    assert(fablepl::inspect(root) == fablepl::Status::Enabled);
    assert(fs::exists(tmp / "switch/fable/game/Data/lang/English/text.biz.bak"));
    assert(fs::exists(tmp / "switch/fable/game/Data/lang/English/fonts.biz.bak"));
    assert(readBin(tmp / "switch/fable/fable-settings.toml").find("language = \"english\"") != std::string::npos);

    // Revert restores exact original files and removes .bak backups
    assert(fablepl::revert(root, err));
    assert(fablepl::inspect(root) == fablepl::Status::Ready);
    assert(readBin(tmp / "switch/fable/game/Data/lang/English/text.biz") == origText);
    assert(readBin(tmp / "switch/fable/game/Data/lang/English/fonts.biz") == origFonts);
    assert(readBin(tmp / "switch/fable/fable-settings.toml") == origToml);
    assert(!fs::exists(tmp / "switch/fable/game/Data/lang/English/text.biz.bak"));
    assert(!fs::exists(tmp / "switch/fable/fable-settings.toml.bak"));

    fs::remove_all(tmp);
    std::cout << "fable_pl unit tests OK (detect, tamper reject, install, backup, TOML, revert)\n";
    return 0;
}
