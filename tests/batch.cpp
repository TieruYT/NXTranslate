#include "batch.hpp"
#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>

namespace fs=std::filesystem;
using namespace batch;
int main(int argc,char** argv){
    assert(argc==2&&sodium_init()>=0);
    string sd=argv[1],id="0100000000010000";
    auto folder=inbox(sd,id);
    fs::create_directories(folder+"/romfs");
    auto make=[&](string v,string lang="pl"){
        std::ofstream(folder+"/nxt.txt")<<"NXT-ROMFS-1\n"<<id<<"\nA\nR\n"<<v<<"\n"<<lang
          <<"\nhttps://example.org\n"<<string(64,'a')<<"\n1\n3\n"<<hash("abc")<<"\t3\ten.txt\n";
    };
    auto item=[&](){return inspect(sd,id,"Game","1.0",true);};
    auto go=[](uint64_t){return true;};
    make("-");
    assert(item().state==State::Unknown);
    make("1.2");
    assert(item().state==State::Version);
    make("1.0","es");
    assert(item().state==State::Language);
    make("1.0,1.1");
    assert(inspect(sd,id,"Game","1.0",false).state==State::Absent);
    auto ready=item();
    assert(ready.selected);
    string manifest;
    assert(installer::readManifest(folder,manifest));
    assert(inspect(sd,id,"Game","1.0",true,&manifest).state==State::Inbox);
    make("1.0");
    assert(install(sd,ready,go)==State::Invalid);
    std::ofstream(folder+"/romfs/en.txt")<<"xyz";
    assert(install(sd,item(),go)==State::Failed);
    std::ofstream(folder+"/romfs/en.txt")<<"abc";
    assert(install(sd,item(),[](uint64_t){return false;})==State::Cancelled);
    assert(fs::exists(folder));
    ready=item();
    const auto taken=sd+"/atmosphere/contents/"+id;
    fs::create_directories(taken+"/cheats");
    std::ofstream(taken+"/cheats/0123456789ABCDEF.txt")<<"cheat";
    assert(install(sd,ready,go)==State::Occupied);
    // The reason is named, also when the game version is wrong as well.
    for(auto v:{"1.0","0.9"}){
        auto blocked=inspect(sd,id,"Game",v,true);
        assert(blocked.state==State::Occupied&&blocked.blocking=="cheats/"&&!blocked.selected);
    }
    fs::remove(taken+"/cheats/0123456789ABCDEF.txt");
    // Leftovers of removed mods do not block: empty folders and the cache.
    fs::create_directories(taken+"/romfs/Data/empty");
    std::ofstream(taken+"/romfs_metadata.bin")<<"cache";
    assert(inspect(sd,id,"Game","1.0",true).state==State::Ready);
    assert(inspect(sd,id,"Game","0.9",true).state==State::Version);
    assert(installer::readManifest(folder,manifest));
    assert(install(sd,ready,go)==State::Done);
    assert(!fs::exists(folder));
    // Installed NX mod with identical manifest -> State::Installed
    assert(inspect(sd,id,"Game","1.0",true,&manifest).state==State::Installed);
    // Installed NX mod with newer manifest -> State::Update, atomic update with romfs_metadata.bin cleanup
    std::ofstream(sd+"/atmosphere/contents/"+id+"/romfs_metadata.bin")<<"cache";
    fs::create_directories(folder+"/romfs");
    std::ofstream(folder+"/romfs/en.txt")<<"abcd";
    std::ofstream(folder+"/nxt.txt")<<"NXT-ROMFS-1\n"<<id<<"\nA\nR2\n1.0\npl\nhttps://example.org\n"
      <<string(64,'b')<<"\n1\n4\n"<<hash("abcd")<<"\t4\ten.txt\n";
    auto upd=item();
    assert(upd.state==State::Update&&upd.installedRelease=="R"&&upd.release=="R2");
    upd.selected=true;
    assert(install(sd,upd,go)==State::Done);
    assert(!fs::exists(folder)&&!fs::exists(sd+"/atmosphere/contents/"+id+"/romfs_metadata.bin"));
    // Rollback updated package & delete from Inbox safely
    assert(installer::movePackage(sd,id,"1.0",true,upd.zip,go)==installer::Result::Success);
    assert(item().selected);
    assert(installer::deleteInbox(sd,id)&&!fs::exists(folder));
    // A manually copied translation may share its folder with other mods.
    auto manual=sd+"/atmosphere/contents/"+id;
    fs::create_directories(manual+"/romfs");
    std::ofstream(manual+"/romfs/en.txt")<<"abc";
    std::ofstream(manual+"/romfs/unrelated.dat")<<"untouched";
    assert(installer::externalMatch(sd,id,manifest,go));
    assert(!installer::externalMatch(sd,id,manifest,[](uint64_t n){return n==0;}));
    assert(inspect(sd,id,"Game","1.0",true,&manifest).state==State::Occupied);
    assert(!fs::exists(manual+"/nxt.txt")&&fs::file_size(manual+"/romfs/unrelated.dat")==9);
    std::ofstream(manual+"/romfs/en.txt")<<"abd";
    assert(!installer::externalMatch(sd,id,manifest,go));
    fs::remove(manual+"/romfs/en.txt");
    assert(!installer::externalMatch(sd,id,manifest,go));
    std::cout<<"Selection, conflicts, cancellation, validation, install, update, delete and undo OK\n";
}
