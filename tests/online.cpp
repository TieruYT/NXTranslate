#include "download.hpp"
#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>

using namespace feed;
namespace fs=std::filesystem;
int main(int argc,char** argv){
    assert(argc==2&&sodium_init()>=0&&curl_global_init(CURL_GLOBAL_DEFAULT)==0);
    string sd=argv[1],home=sd+"/switch/NXTranslate";
    Config cfg;
    assert(!configure("http://example.org",string(64,'a'),"",cfg));
    assert(!configure("http://127.0.0.1",string(62,'a'),"",cfg));
    assert(loadConfig(home,cfg));
    Catalog docs;
    auto go=[](uint64_t){return true;};
    auto stop=[](uint64_t){return false;};
    auto bad=cfg;bad.key[0]^=1;
    assert(index(bad,docs,go)==State::Invalid&&docs.empty());
    Catalog names;
    string verified;
    assert(index(cfg,docs,go,&names,&verified)==State::Ready&&!docs.empty()&&names.size()==docs.size());
    auto path=home+"/official-catalog.nxt";
    Catalog offline;
    assert(saveSnapshot(path,verified)&&loadSnapshot(cfg,path,offline)&&offline==docs);
    assert(!loadSnapshot(bad,path,offline));
    verified.back()^=1;
    assert(saveSnapshot(path,verified)&&!loadSnapshot(cfg,path,offline));
    assert(!saveSnapshot(path,""));
    int passed=0,skipped=0;
    for(auto& [id,data]:docs){
        installer::Package pack;
        assert(installer::parseManifest(data,id,pack));
        auto version=pack.versions.substr(0,pack.versions.find(','));
        auto row=batch::inspect(sd,id,id,version,true,&data);
        if(version=="-"){assert(row.state==State::Unknown);skipped++;continue;}
        assert(row.state==State::Ready&&row.selected);
        assert(batch::inspect(sd,id,id,"999.test",true,&data).state==State::Version);
        auto cache=cacheFile(home,row),inbox=batch::inbox(sd,id);
        if(!passed){
            assert(download(sd,cfg,row,[](uint64_t n){return n<65536;})==State::Cancelled);
            assert(fs::file_size(cache)>0&&fs::file_size(cache)<row.bytes);
        }
        assert(download(sd,cfg,row,go)==State::Ready);
        if(!passed){
            assert(unpack(sd,row,data,stop)==State::Cancelled&&!fs::exists(inbox));
            assert(unpack(sd,row,data+"x",go)==State::Invalid&&!fs::exists(inbox));
            std::fstream change(cache,std::ios::in|std::ios::out|std::ios::binary);
            char c=0;
            change.get(c);
            change.seekp(0);change.put(c^1);change.close();
            assert(unpack(sd,row,data,go)==State::Failed&&!fs::exists(inbox)&&!fs::exists(cache));
            assert(download(sd,cfg,row,go)==State::Ready);
        }
        assert(unpack(sd,row,data,go)==State::Ready&&!fs::exists(cache));
        assert(unpack(sd,row,data,go)==State::Inbox);
        assert(batch::install(sd,row,go)==State::Done);
        assert(installer::movePackage(sd,id,version,true,pack.zip,go)==installer::Result::Success);
        assert(installer::verify(inbox,pack,go));
        std::cout<<id<<"  "<<pack.files.size()<<" files OK"<<std::endl;
        passed++;
    }
    assert(passed);
    std::cout<<passed<<" downloads, installs and rollbacks. "<<skipped<<" without versions skipped"<<std::endl;
    curl_global_cleanup();
}
