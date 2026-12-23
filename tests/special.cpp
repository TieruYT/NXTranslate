#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>
#include "special.hpp"
namespace fs=std::filesystem;
using namespace special;
int calls=0;
bool interrupt=false;
int failSecond(const char* a,const char* b){
    ++calls;
    if(calls==2||(interrupt&&calls==3))return -1;
    return ::rename(a,b);
}
int main(int argc,char** argv){
    assert(argc==2);
    char root[]="/tmp/nxt-XXXXXX";
    assert(mkdtemp(root));
    for(auto& p:profiles){
        Paths x(root,p);
        auto ok=[](uint64_t){return true;};
        auto inspect=[&](){return Check{p,ok}.inspect(x,p.version,true);};
        auto changeState=[&](State s,Move fn=::rename){return change(x,p,p.version,true,s,ok,fn);};
        assert(inspect()==State::LocalMissing);
        fs::create_directories(fs::path(x.box).parent_path());
        fs::copy(fs::path(argv[1])/p.id,x.box,fs::copy_options::recursive);
        fs::create_directories(x.live+"/romfs/empty");
        std::ofstream(x.live+"/romfs_metadata.bin")<<"cache";
        assert(!change(x,p,"9.9",true,State::LocalReady,ok));
        assert(!change(x,p,p.version,false,State::LocalReady,ok));
        assert(!change(x,p,p.version,true,State::LocalReady,[](uint64_t n){return n==0;}));
        Check c{p,ok};
        assert(c.inspect(x,p.version,true)==State::LocalReady&&c.done==p.bytes);
        assert((Check{p,ok}.inspect(x,p.version,true,true)==State::LocalReady));
        if(std::string(p.id)==Noire){
            // Preview is fast. Confirmation must still reject same-size edits.
            auto config=x.data+"/config.ini";
            std::fstream f(config,std::ios::binary|std::ios::in|std::ios::out);
            int saved=f.get();
            f.seekp(0);f.put('!');f.flush();
            assert(!changeState(State::LocalReady));
            assert(fs::exists(config)&&!fs::exists(x.ips));
            f.seekp(0);f.put(char(saved));f.close();
        }
        if(*p.ipsName){
            fs::create_directories(wonder::root(x.sd));
            auto loose=wonder::root(x.sd)+"/"+p.ipsName;
            std::ofstream(loose)<<"foreign";
            assert(inspect()==State::LocalConflict);
            assert(fs::remove(loose));
            calls=0;interrupt=false;
            assert(!changeState(State::LocalReady,failSecond));
            assert(inspect()==State::LocalReady);
            calls=0;interrupt=true;
            assert(!changeState(State::LocalReady,failSecond));
            assert(inspect()==State::LocalRecover);
            assert(changeState(State::LocalRecover));
        }
        assert(changeState(State::LocalReady));
        auto log=std::string(*p.ipsName?"/romfs_metadata.bin":"/ZeldaPL/loader-v3.2.log");
        std::ofstream(x.live+log)<<"cache";
        assert(inspect()==State::LocalActive);
        std::ofstream(x.live+"/foreign")<<"keep";
        assert(!changeState(State::LocalActive));
        assert(fs::remove(x.live+"/foreign"));
        assert((Check{p,ok}.inspect(x,p.version,true,true)==State::LocalActive));
        if(*p.ipsName){
            calls=0;interrupt=false;
            assert(!changeState(State::LocalActive,failSecond));
            assert(inspect()==State::LocalActive);
        }
        assert(change(x,p,"old",false,State::LocalActive,ok));
        assert(fs::exists(x.data+log));
        assert(changeState(State::LocalReady));
        fs::remove(x.live+"/nx-owner.txt");
        if(*p.ipsName){
            fs::remove(x.ips+"/nx-owner.txt");
            fs::rename(x.ips,x.ips+"-manual");
        }
        assert(inspect()==State::LocalManual);
        assert(!changeState(State::LocalActive));
        assert(fs::exists(x.live+log));
        for(auto& f:fs::recursive_directory_iterator(x.live)){
            if(!f.is_regular_file()||f.path()==x.live+log||!f.file_size())continue;
            std::fstream file(f.path(),std::ios::in|std::ios::out|std::ios::binary);
            auto first=file.get();
            file.seekp(0);file.put(char(first^1));break;
        }
        assert(inspect()==State::LocalConflict);
        std::cout<<"PASS "<<p.id<<" "<<c.done<<std::endl;
    }
    fs::remove_all(root);
}
