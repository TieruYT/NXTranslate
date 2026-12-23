#include "local_pl.hpp"
#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>
using namespace localpl;
namespace fs=std::filesystem;
int main(int argc,char** argv){
    assert(argc==2&&installer::initCrypto());
    string sd=argv[1],game=sd+"/game",out;
    assert(fs::is_empty(sd));
    string one=string(16,'\n')+"English\r\nPolski\r\n";
    string two="Other = 7\nEngine.Locale = {\n Languages = [\"English\", \"Polish\"],\n"
        " Other = { Languages = {en,pl,fr} }\n}\nLanguages = [FR]";
    assert(transform(castle,one,out)&&out==string(16,'\n')+"Polski\r\nPolski\r\n");
    assert(!transform(castle,"x\n"+one,out)&&!transform(castle,"English",out));
    assert(transform(fia,two,out)&&out=="Other = 7\nEngine.Locale = {\n Languages = [\"Polish\"],\n"
        " Other = { Languages = {pl} }\n}\nLanguages = [FR]");
    for(string bad:{two+two,two.substr(0,two.find('}')),string("Engine.Locale={Languages=[en,de]}"),
        string("Engine.Locale={Languages=[en,pl,pl]}"),string("Engine.Locale={Languages=[en,pl] Languages=[fr]}"),
        string("#Engine.Locale={Languages=[en,pl]}")})assert(!transform(fia,bad,out));
    for(auto p:{&castle,&fia}){
        assert(find(p->id)==p);
        auto dest=live(sd,*p),path=game+"/"+p->path;
        fs::create_directories(fs::path(path).parent_path());
        fs::create_directories(dest+"/romfs");
        assert(inspect(sd,*p,false)==State::ConfigHost);
        assert(!change(sd,*p,State::ConfigReady,""));
        std::ofstream(path)<<"broken";
        assert(!change(sd,*p,State::ConfigReady,game)&&installer::vacant(dest));
        string original=p==&castle?one:two;
        std::ofstream(path)<<original;
        assert(change(sd,*p,State::ConfigReady,game));
        assert(inspect(sd,*p,false)==State::ConfigActive);
        assert(wonder::matches(path,original));
        std::ofstream(dest+"/foreign")<<"keep";
        assert(!change(sd,*p,State::ConfigActive,""));
        assert(wonder::matches(dest+"/foreign","keep"));
        fs::remove(dest+"/foreign");
        std::ofstream(dest+"/romfs_metadata.bin")<<"cache";
        assert(change(sd,*p,State::ConfigActive,"")&&!fs::exists(dest));
        assert(change(sd,*p,State::ConfigReady,game)&&!fs::exists(dest+"/romfs_metadata.bin"));
        std::ofstream(dest+"/romfs/"+p->path)<<"changed";
        assert(inspect(sd,*p,true)==State::ConfigConflict);
        assert(!change(sd,*p,State::ConfigActive,""));
    }
    assert(installer::asset("1/TEX/FONT0.DDS","010079901C898000"));
    assert(!installer::asset("1/TEX/FONT0.DDS",castle.id));
    assert(!installer::asset("1/TEX/OTHER.DDS","010079901C898000"));
    assert(!installer::asset("locale.ini",castle.id));
    std::cout<<"Two synthetic configs, invalid input, undo, conflicts, DDS scope OK\n";
}
