#include "reports.hpp"
#include "local_pl.hpp"
#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>
namespace fs=std::filesystem;
using namespace localpl;
int main(int argc,char** argv){
    assert(argc==2&&installer::initCrypto());
    string sd=argv[1],game=sd+"/game",id="01006FD0080B2000",trace;
    fs::create_directories(game+"/Data/StreamingAssets");
    auto p=find(id);
    assert(p&&p->kind==Kind::Probe);
    reports::start(sd,"0.13.1","abc",id);
    auto failure=[&](const string& code){
        assert(!change(sd,*p,State::ConfigReady,game,&trace)&&trace.starts_with(code));
        auto details=trace+layout(game);
        errno=EDOM;
        assert(reports::error("local.install",details,id,"1.0.19")&&errno==EDOM);
        assert(!fs::exists(live(sd,*p)));
    };
    failure("local.source_unavailable");
    auto path=game+"/"+p->path;
    std::ofstream(path)<<"broken";
    failure("unity.header_short");
    fs::resize_file(path,MaxAsset+1);
    failure("local.over_limit");
    string h=string(8,0)+pak::num(17<<24)+pak::num(32<<24)+string(16,0);
    std::ofstream(path)<<h<<"unrelated Polish marker";
    failure("unity.no_localization_tag");
    std::ofstream(game+"/Data/StreamingAssets/localization.bundle")<<"private text";
    std::ofstream(path)<<h<<aligned("Localization")<<aligned("key,English,Spanish\n1,private text,hola\n");
    failure("unity.columns_or_rows");
    string log;
    assert(binaryRead(reports::path,log));
    assert(log.find("private text")==string::npos&&log.find("localization.bundle")!=string::npos);
    assert(log.find("header_en=1 header_pl=0")!=string::npos&&log.find("version=1.0.19")!=string::npos);
    assert(std::count(log.begin(),log.end(),'\n')==5&&reports::saved==5&&!reports::failed);
    auto old=reports::path;
    reports::start(sd,"0.13.1","abc",id);
    assert(reports::error("scan.sd","line1\nline2")&&reports::path!=old);
    assert(wonder::matches(old,log));
    fs::resize_file(reports::path,256*1024);
    auto full=reports::path;
    assert(reports::error("inbox.delete")&&reports::path!=full);
    reports::start(path,"0.13.1","abc",id);
    assert(!reports::error("read")&&reports::failed==1);
    std::cout<<"OC2 missing, oversized, malformed, missing tag, columns, log isolation and rotation OK\n";
}
