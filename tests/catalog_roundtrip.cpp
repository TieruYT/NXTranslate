// Opt-in integration test. Serve the published feed on loopback. Run in an
// empty temporary directory, with assets/official.txt copied to online.txt.
#include "download.hpp"
#include "compatibility.hpp"
#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>

namespace fs=std::filesystem;
using namespace feed;

int main(int argc,char** argv){
    assert(argc==3&&curl_global_init(CURL_GLOBAL_DEFAULT)==0);
    const string sd="test-sd",home=sd+"/switch/NXTranslate";
    assert(fs::create_directory(sd)&&fs::create_directories(home));
    Config cfg;
    std::ifstream input("online.txt");
    string base,key;
    assert(input>>base>>key);
    assert(configure(argv[1],key,"",cfg));
    Catalog docs,names;
    auto go=[](uint64_t){return true;};
    assert(index(cfg,docs,go,&names)==State::Ready&&docs.size()==std::stoul(argv[2]));
    for(const auto& record:compatibility::records){
        assert(batch::hash(docs.at(record.id))==record.manifest);
    }
    size_t normal=0,trial=0,files=0;
    uint64_t bytes=0;
    for(const auto& [id,data]:docs){
        installer::Package pack;
        assert(installer::parseManifest(data,id,pack));
        const bool unknown=pack.versions=="-";
        // Never represent a synthetic console version as compatibility evidence.
        const string version=unknown?"TEST":pack.versions.substr(0,pack.versions.find(','));
        const string live=sd+"/atmosphere/contents/"+id,in=batch::inbox(sd,id);
        auto inspect=[&](const string& v,bool installed=true){
            return batch::inspect(sd,id,names.at(id),v,installed,&data);
        };
        auto row=inspect(version);
        assert(inspect(version,false).state==State::Absent);
        assert(!batch::canTry(inspect(""))&&!batch::canTry(inspect("-")));
        assert(!batch::canTry(inspect(version,false)));
        if(unknown){
            assert(row.state==State::Unknown&&!row.selected&&batch::canTry(row));
            assert(download(sd,cfg,row,go)==State::Invalid);
            row.selected=true;
            assert(download(sd,cfg,row,go)==State::Invalid);
            row.state=State::Trial;
            trial++;
        }else{
            assert(row.state==State::Ready&&row.selected&&!batch::canTry(row));
            auto wrong=inspect("TEST");
            assert(!wrong.selected&&wrong.state==State::Version&&batch::canTry(wrong));
            normal++;
        }
        assert(download(sd,cfg,row,go)==State::Ready);
        assert(unpack(sd,row,data,go)==State::Ready);
        assert(inspect(version).state==State::Inbox);
        assert(!fs::exists(cacheFile(home,row)));
        if(unknown)assert(installer::movePackage(sd,id,version,false,pack.zip,go)==installer::Result::Version);
        assert(batch::install(sd,row,go)==State::Done);
        string raw;
        installer::Package actual;
        assert(!fs::exists(in)&&installer::managed(sd,id,raw,actual)&&raw==data);
        assert(inspect(version).state==State::Installed);
        assert(installer::verify(live,pack,go));
        std::ofstream(live+"/romfs_metadata.bin")<<"test";
        assert(installer::movePackage(sd,id,version,true,pack.zip,go)==installer::Result::Success);
        assert(!fs::exists(live)&&!fs::exists(in+"/romfs_metadata.bin"));
        assert(installer::readManifest(in,raw)&&raw==data&&installer::verify(in,pack,go));
        assert(installer::deleteInbox(sd,id)&&!fs::exists(in));
        assert(inspect(version).state==(unknown?State::Unknown:State::Ready));
        files+=pack.files.size();
        bytes+=pack.bytes;
        std::cout<<"PASS\t"<<id<<"\t"<<row.game<<"\t"<<pack.versions<<"\t"<<version
                 <<"\t"<<pack.files.size()<<"\t"<<pack.bytes<<"\t"<<row.manifest<<std::endl;
    }
    assert(fs::is_empty(sd+"/atmosphere/contents")&&fs::is_empty(home+"/inbox")&&fs::is_empty(home+"/downloads"));
    std::cout<<"TOTAL\t"<<normal<<"\t"<<trial<<"\t"<<files<<"\t"<<bytes<<std::endl;
    curl_global_cleanup();
}
