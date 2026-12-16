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
    fs::create_directories(sd+"/atmosphere/contents/"+id+"/cheats");
    assert(install(sd,ready,go)==State::Occupied);
    fs::remove(sd+"/atmosphere/contents/"+id+"/cheats");
    assert(inspect(sd,id,"Game","1.0",true).state==State::Ready);
    assert(install(sd,ready,go)==State::Done);
    assert(!fs::exists(folder));
    assert(installer::movePackage(sd,id,"1.0",true,ready.zip,go)==installer::Result::Success);
    assert(item().selected);
    std::cout<<"Selection, conflicts, cancellation, validation, install and undo OK\n";
}
