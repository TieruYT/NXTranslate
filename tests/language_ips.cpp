#include "language_ips.hpp"
#include "download.hpp"
#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>

namespace fs=std::filesystem;
using namespace language;
int main(int argc,char** argv){
    assert(argc==2&&installer::initCrypto()&&!curl_global_init(CURL_GLOBAL_DEFAULT));
    string sd=argv[1];
    assert(fs::is_empty(sd));
    int count=0;
    for(auto& p:profiles){
        assert(find(p.id)==&p);
        string version=p.version,dest=live(sd,p),cache=box(sd,p);
        auto never=[](const File&,string&){std::abort();return false;};
        auto cancel=[](const File&,string&){return false;};
        auto corrupt=[](const File& f,string& data){data.assign(f.size,'X');return true;};
        assert(inspect(sd,p,"")==State::WonderVersion);
        assert(!change(sd,p,"9.9",State::WonderPatch,true,never));
        assert(!change(sd,p,version,State::WonderPatch,false,never));
        assert(!change(sd,p,version,State::WonderPatch,true,cancel));
        assert(!change(sd,p,version,State::WonderPatch,true,corrupt));
        assert(!fs::exists(cache)&&!fs::exists(dest));
        auto get=[&](const File& f,string& data){
            feed::Config cfg;cfg.base=Base;cfg.ca="assets/mozilla-ca.crt";
            feed::Transfer t;t.body=&data;t.limit=f.size;t.progress=[](uint64_t){return true;};
            assert(t.get(cfg,f.path)==State::Ready&&valid(f,data));
            count++;
            return true;
        };
        if(p.files[1].name){
            assert(!change(sd,p,version,State::WonderPatch,true,[&](const File& f,string& s){
                return &f==p.files&&get(f,s);
            }));
            assert(!fs::exists(dest)&&!fs::exists(cache));
        }
        assert(change(sd,p,version,State::WonderPatch,true,get));
        assert(inspect(sd,p,version)==State::WonderManaged);
        std::ofstream(dest+"/other")<<"test";
        assert(!change(sd,p,version,State::WonderManaged,true,never));
        assert(inspect(sd,p,version)==State::WonderConflict);
        fs::remove(dest+"/other");
        assert(change(sd,p,"9.9",State::WonderOld,false,never));
        assert(owned(cache,p)&&!fs::exists(dest));
        assert(change(sd,p,version,State::WonderPatch,true,never));
        assert(change(sd,p,version,State::WonderManaged,true,never));
        string mod=wonder::root(sd)+"/manual";
        fs::create_directory(mod);
        for(auto& f:p.files)if(f.name){
            fs::copy_file(cache+"/"+f.name,mod+"/"+f.name);
            if(&f==p.files&&p.files[1].name)assert(inspect(sd,p,version)==State::WonderConflict);
        }
        assert(inspect(sd,p,version)==State::WonderDetected);
        assert(!change(sd,p,version,State::WonderPatch,true,never));
        std::ofstream(mod+"/"+p.files[0].name)<<"corrupt";
        assert(inspect(sd,p,version)==State::WonderConflict);
        fs::remove_all(mod);
        std::ofstream(cache+"/"+p.files[0].name)<<"corrupt";
        assert(!change(sd,p,version,State::WonderPatch,true,never));
        assert(!fs::exists(dest));
        std::cout<<p.id<<" "<<version<<" OK"<<std::endl;
    }
    assert(count==10);
    curl_global_cleanup();
}
