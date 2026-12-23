// Run only on a fresh synthetic SD root prepared by tests/inbox.py.
#include "installer.hpp"
#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>

namespace fs=std::filesystem;
using installer::Result;
int main(int argc,char** argv){
    assert(argc==3);
    std::string root=argv[1],id=argv[2];
    fs::path ready=root+"/switch/NXTranslate/inbox/"+id,live=root+"/atmosphere/contents/"+id;
    installer::Package pack;
    assert(installer::parse(ready.string(),id,pack));
    assert(!installer::asset("../bad.txt")&&!installer::asset("a/../bad.txt")&&!installer::asset("a.exe"));
    assert(installer::asset("data/test.pkz")&&installer::asset("assets/level.unity3d"));
    assert(installer::asset("init.patch","0100DCA0064A6000"));
    assert(!installer::asset("init.patch",id)&&!installer::asset("data/init.patch","0100DCA0064A6000"));
    assert(installer::asset("arc/data.trpfd","0100A3D008C5C000"));
    assert(!installer::asset("arc/data.trpfd","01001F5010DFA000"));
    assert(installer::asset("bin/archive/appli/battle_menu_eng.gfpak","01001F5010DFA000"));
    assert(!installer::asset("bin/archive/appli/unknown.gfpak","01001F5010DFA000"));
    for(auto path:{"game.win","translations.ini"}){
        assert(installer::asset(path,"0100217023F6C000"));
        assert(!installer::asset(path,"010012101468C000"));
        assert(!installer::asset(std::string("dir/")+path,"0100217023F6C000"));
    }
    assert(installer::asset("resources/release/master/nxd/text/battle/a.pzd","010038B015560000"));
    assert(installer::asset("resources/release/master/nxd/text.nxd","010038B015560000"));
    assert(!installer::asset("resources/release/master/nxd/a.pzd","010038B015560000"));
    assert(installer::asset("id/us/chapter.idd","010076F0049A2000"));
    assert(installer::asset("mess/jp/common.mes","010076F0049A2000"));
    assert(!installer::asset("mess/jp/../common.mes","010076F0049A2000"));
    assert(installer::asset("data005.cpk","01007960049A0000"));
    assert(!installer::asset("data005.cpk",id)&&!installer::asset("data006.cpk","01007960049A0000"));
    const char* font="bin/font/FOT-RodinNTLGPro-DB.BFOTF";
    assert(installer::asset(font,"010003F003A34000")&&installer::asset(font,"0100187003A36000"));
    assert(installer::asset("bin/font/font_data.prmb","01008DB008C2C000"));
    assert(installer::asset("bin/font/or_font.BFOTF","0100ABF008968000"));
    assert(!installer::asset("bin/font/font_data.prmb","010003F003A34000"));
    assert(!installer::asset("bin/font/other.BFOTF","01008DB008C2C000")&&!installer::asset(font,id));
    auto run=[&](bool undo,bool cancel=false){
        return installer::movePackage(root,id,"1.0.0",undo,pack.zip,[&](uint64_t n){return !cancel||n==0;});
    };
    auto ok=[](uint64_t){return true;};
    assert(installer::movePackage(root,id,"1.0.1",false,pack.zip,ok)==Result::Version);
    assert(run(false,true)==Result::Invalid);
    assert(fs::exists(ready)&&!fs::exists(live));
    fs::create_directories(live/"cheats");
    std::ofstream(live/"cheats"/"a.txt")<<"cheat";
    std::ofstream(live/"romfs_metadata.bin")<<"cache";
    assert(run(false)==Result::Conflict&&!installer::clearVacant(live.string()));
    assert(fs::exists(live/"cheats"/"a.txt")&&fs::exists(live/"romfs_metadata.bin"));
    assert(installer::listing(live.string(),3)=="cheats/");
    // A foreign mod is set aside and brought back as a whole, newest first.
    const fs::path stored=root+"/switch/NXTranslate/stored";
    assert(installer::restoreMod(root,id)==Result::Invalid&&installer::storeMod(root,"../x")==Result::Invalid);
    assert(installer::storeMod(root,id)==Result::Success&&!fs::exists(live));
    assert(fs::exists(stored/(id+"-1")/"cheats"/"a.txt")&&fs::exists(stored/(id+"-1")/"romfs_metadata.bin"));
    assert(installer::storeMod(root,id)==Result::Invalid);
    for(auto name:{"exefs","a b","config.ini","romfs"}){
        fs::create_directories(live);
        std::ofstream(live/name)<<name;
    }
    assert(installer::restoreMod(root,id)==Result::Conflict);
    assert(installer::listing(live.string(),3)=="a b, config.ini, exefs +1");
    assert(installer::storeMod(root,id)==Result::Success&&installer::storedLast(root,id)==2);
    fs::create_directories(live/"romfs"/"empty");
    assert(installer::restoreMod(root,id)==Result::Success&&fs::exists(live/"config.ini"));
    fs::rename(live,live.parent_path()/"second");
    assert(installer::storedLast(root,id)==1&&installer::restoreMod(root,id)==Result::Success);
    assert(fs::exists(live/"cheats"/"a.txt")&&!installer::storedLast(root,id));
    // Every slot taken: nothing is replaced. Own packages keep their own undo.
    for(int i=1;i<=installer::MaxStored;++i)fs::create_directories(installer::storedPath(root,id,i));
    assert(installer::storeMod(root,id)==Result::Storage&&fs::exists(live/"cheats"/"a.txt"));
    fs::remove_all(stored);
    std::ofstream(live/"nx-owner.txt")<<"special";
    assert(installer::storeMod(root,id)==Result::Conflict&&fs::remove(live/"nx-owner.txt"));
    fs::rename(live,live.parent_path()/"other-user-content");
    // Same name as the cache, but not where Atmosphere writes it.
    fs::create_directories(live/"romfs");
    std::ofstream(live/"romfs"/"romfs_metadata.bin")<<"file";
    assert(run(false)==Result::Conflict&&fs::remove(live/"romfs"/"romfs_metadata.bin"));
    std::ofstream(live/"romfs_metadata.bin")<<"cache";
    fs::create_directories(ready/"exefs");
    std::ofstream(ready/"exefs"/"main")<<"ignore";
    assert(run(false)==Result::Invalid);
    fs::rename(ready/"exefs",ready.parent_path()/"extra");
    assert(run(false)==Result::Success);
    assert(fs::exists(live)&&!fs::exists(ready)&&!fs::exists(live/"romfs_metadata.bin"));
    assert(installer::storeMod(root,id)==Result::Conflict&&fs::exists(live/"nxt.txt"));
    fs::path file=live/"romfs"/pack.files.begin()->first;
    fs::rename(file,live.parent_path()/"saved");
    assert(run(true)==Result::Invalid);
    std::ofstream(file)<<"bad";
    assert(run(true)==Result::Invalid);
    fs::rename(file,live.parent_path()/"broken");
    fs::rename(live.parent_path()/"saved",file);
    std::ofstream(live/"romfs"/"extra.txt")<<"other mod";
    assert(run(true)==Result::Invalid);
    fs::rename(live/"romfs"/"extra.txt",live.parent_path()/"extra.txt");
    fs::create_directories(ready);
    assert(run(true)==Result::Conflict);
    fs::rename(ready,ready.parent_path()/"other");
    std::ofstream(live/"romfs_metadata.bin")<<"atmosphere cache";
    assert(run(true)==Result::Success);
    assert(fs::exists(ready)&&!fs::exists(live)&&!fs::exists(ready/"romfs_metadata.bin"));
    assert(installer::verify(ready.string(),pack,ok));
    assert(fs::is_directory(live.parent_path()/"other-user-content"/"cheats"));
    std::cout<<id<<" : "<<pack.files.size()<<" files, "<<pack.bytes<<" bytes. Install, cancel, conflict and rollback OK\n";
}
