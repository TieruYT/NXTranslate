#include "local_pl.hpp"
#include "ips_import.hpp"
#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>

namespace fs=std::filesystem;
using namespace localpl;
static void write(const string& path,const string& data){
    fs::create_directories(fs::path(path).parent_path());
    std::ofstream(path,std::ios::binary)<<data;
}
static void set32(string& data,size_t at,uint32_t n){std::memcpy(data.data()+at,&n,4);}
static string fixture(size_t stride){
    string s(512+stride,0);
    set32(s,0,0xfab11baf);set32(s,4,stride==88?27:24);
    set32(s,24,200);set32(s,28,150);
    size_t width=stride==104?16:12;
    set32(s,96,400);set32(s,100,width*5);
    set32(s,160,512);set32(s,164,stride);
    set32(s,512+stride-20,5);set32(s,512+stride-8,3);
    s.replace(200,8,"Language");
    int i=0;
    for(string n:{"value__","English","French","German","Polish"}){
        set32(s,400+i*width,20+i*16);
        s.replace(220+i*16,n.size(),n);
        i++;
    }
    return s;
}
int main(int argc,char** argv){
    assert(argc==2&&installer::initCrypto());
    string sd=argv[1],game=sd+"/game";
    for(size_t stride:{88,92,100,104}){
        auto before=fixture(stride),after=before;
        assert(oddworldLanguage(after));
        size_t width=stride==104?16:12;
        assert(word(after,400+width)==84&&word(after,400+4*width)==36);
        set32(before,400+width,84);set32(before,400+width*4,36);
        assert(after==before);
        auto bad=fixture(stride);set32(bad,160,0xffffffff);
        assert(!oddworldLanguage(bad));
        bad=fixture(stride);bad[200]='X';assert(!oddworldLanguage(bad));
    }
    for(auto p:{oddworldRoot,oddworld}){
        write(game+"/"+p.path,fixture(92));
        assert(change(sd,oddworld,State::ConfigReady,game));
        assert(inspect(sd,oddworld,false)==State::ConfigActive);
        assert(fs::exists(live(sd,p)+"/romfs/"+p.path));
        assert(change(sd,oddworld,State::ConfigActive,""));
        fs::remove(game+"/"+p.path);
    }
    string header=string(8,0)+pak::num(17<<24)+pak::num(32<<24)+string(16,0)+aligned("Localization");
    string en=header+aligned("key,English,Polish\n1,one,jeden\n2,two,dwa\n");
    string pl=header+aligned("key,English,Polish\n1,jeden,one\n2,dwa,two\n");
    for(auto& p:probes){
        assert(find(p.id)==&p);
        write(game+"/"+p.path,header+aligned("key,English,Spanish\n1,a,b\n"));
        assert(!change(sd,p,State::ConfigReady,game)&&!fs::exists(live(sd,p)));
        write(game+"/"+p.path,en);
        assert(change(sd,p,State::ConfigReady,game)&&wonder::matches(live(sd,p)+"/romfs/"+p.path,pl));
        assert(change(sd,p,State::ConfigActive,"")&&wonder::matches(game+"/"+p.path,en));
    }
    string v="1.2.0",name=string(32,'A')+".ips";
    string data="PATCH"+string("\0\1\0\0\1X",6)+"EOF";
    assert(userips::format(data)&&userips::format("IPS32"+string("\0\0\1\0\0\1X",7)+"EEOF"));
    for(size_t i=0;i<data.size();i++)assert(!userips::format(data.substr(0,i)));
    assert(!userips::format(data+"x")&&!userips::versionOK("../other")&&!userips::fileOK("bad.ips"));
    assert(!userips::supported(oddworld.id)&&!userips::supported("010007B010FCC000"));
    std::set<string> checked;
    for(string id:imports){
        assert(checked.insert(id).second);
        string dir=userips::inbox(sd,id,v);
        userips::Candidate file;
        write(dir+"/"+name,"broken");
        assert(file.load(sd,id,v)&&file.state==State::ImportConflict);
        write(dir+"/"+name,data);
        assert(!file.load(sd,id,"2.0"));
        assert(file.load(sd,id,v)&&file.state==State::ImportReady);
        assert(!userips::change(sd,file,v,false));
        write(dir+"/"+name,data+"x");
        assert(!userips::change(sd,file,v,true));
        write(dir+"/"+name,data);
        auto external=wonder::root(sd)+"/manual/"+name;
        write(external,data);
        auto lower=name;
        for(char& c:lower)c=std::tolower(static_cast<unsigned char>(c));
        fs::rename(dir+"/"+name,dir+"/"+lower);
        userips::Candidate dupe;
        assert(dupe.load(sd,id,v)&&dupe.state==State::ImportConflict);
        fs::rename(dir+"/"+lower,dir+"/"+name);
        assert(!userips::change(sd,file,v,true));
        fs::remove(external);
        assert(userips::change(sd,file,v,true));
        assert(file.load(sd,id,v)&&file.state==State::ImportActive);
        assert(file.load(sd,id,"2.0")&&file.state==State::ImportOld);
        assert(userips::change(sd,file,"2.0",false));
        assert(file.load(sd,id,v)&&file.state==State::ImportReady);
        assert(userips::change(sd,file,v,true));
        auto active=language::live(sd,file.profile());
        write(active+"/keep","keep");
        assert(file.load(sd,id,v)&&file.state==State::ImportConflict);
        assert(!userips::change(sd,file,v,true));
        fs::remove(active+"/keep");
        assert(file.load(sd,id,v)&&userips::change(sd,file,v,true));
        assert(wonder::matches(dir+"/"+name,data));
    }
    assert(checked.size()==36&&std::size(probes)==21);
    std::cout<<"Oddworld x 4 layouts / 2 paths, 21 synthetic Unity probes, 36 IPS import IDs OK\n";
}
