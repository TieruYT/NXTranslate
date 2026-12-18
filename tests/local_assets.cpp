#include "local_pl.hpp"
#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>

namespace fs=std::filesystem;
using namespace localpl;
using pak::num;
static void write(const string& path,const string& data){
    fs::create_directories(fs::path(path).parent_path());
    std::ofstream(path,std::ios::binary)<<data;
}
static string dreamFixture(){
    string key="gml_Script__language";
    string gen="GEN8"+num(8)+num(16*256,8);
    string code=num(1)+num(44)+num(0x840f0000)+num(84)+num(4)+num(0)+num(0xfffffff0)+num(0);
    string str=num(1)+num(80)+num(key.size())+key+'\0';
    string body=gen+"CODE"+num(code.size())+code+"STRG"+num(str.size())+str;
    return "FORM"+num(body.size())+body;
}
static string fixture(const Profile& p){
    switch(p.kind){
    case Kind::Metadata:
        return num(0xfab11baf)+num(24)+num(64)+num(8)+num(72)+num(3)+string(40,0)+num(3)+num(0)+"_en";
    case Kind::GameMaker:return dreamFixture();
    case Kind::Header:case Kind::Columns:case Kind::Pairs:{
        string data=string(8,0)+num(17<<24)+num(32<<24)+string(16,0);
        if(p.kind==Kind::Pairs)return data+aligned("en")+aligned("English")+aligned("de")+aligned("German")+aligned("pl")+aligned("Polish");
        return data+aligned("Localization")+aligned("key,English,Polish\r\n1,\"yes, sir\",tak\r\n");
    }
    default:return {};
    }
}
int main(int argc,char** argv){
    assert(argc==2&&installer::initCrypto());
    string sd=argv[1],game=sd+"/game";
    assert(fs::is_empty(sd));
    size_t i=0;
    for(auto& p:assets){
        assert(find(p.id)==&p);
        string src=game+"/"+p.path,dest=live(sd,p),file=dest+"/romfs/"+target(p);
        string original=fixture(p),expected=original;
        if(p.kind==Kind::Pak){
            string base=string(p.path).substr(0,string(p.path).find('/'))+"/Content/Localization/";
            base+=base.starts_with("MarsOrDie")?"MoD/":"Game/";
            auto leaf=base.starts_with("COB")?"COB.locres":base.starts_with("Mars")?"MoD.locres":"Game.locres";
            string en=base+"en/"+leaf,gb=base+"en-GB/"+leaf;
            bool both=base.starts_with("Dungeons")||base.starts_with("ZoneUE4");
            string pl=base+(both?"pl-PL/":"pl/")+leaf;
            pak::Info info;
            info.v=i<6?3+i:8;
            info.narrow=i==5;
            if(i>=5)info.trailer=string(i==5?128:160,0);
            if(i==7){info.v=9;info.trailer+=char(0);}
            assert(pak::build(info,{{en,"hello"},{gb,"colour"},{pl,"polski"}},original));
            pak::Texts output={{en,"polski"}};
            if(both)output.emplace(gb,"polski");
            assert(pak::build(info,output,expected));
            auto bad=original;bad[info.narrow?50:53]^=1;
            bad[bad.size()-info.trailer.size()-1]^=1;
            write(src,bad);
            assert(!change(sd,p,State::ConfigReady,game));
            i++;
        }else if(p.kind==Kind::GameMaker)expected[40]=1;
        else if(p.kind==Kind::Metadata)expected.replace(72,3,"_pl");
        else if(p.kind==Kind::Pairs)
            expected=original.substr(0,32)+aligned("pl")+aligned("Polish")+aligned("de")+aligned("German")+aligned("en")+aligned("English");
        else expected=original.substr(0,32)+aligned("Localization")+aligned(p.kind==Kind::Header?
             "key,Polish,English\r\n1,\"yes, sir\",tak\r\n":"key,English,Polish\r\n1,tak,\"yes, sir\"\r\n");
        write(src,"unknown");
        assert(!change(sd,p,State::ConfigReady,game)&&!fs::exists(dest));
        write(src,original);
        assert(!change(sd,p,State::ConfigReady,""));
        assert(change(sd,p,State::ConfigReady,game));
        assert(inspect(sd,p,true)==State::ConfigActive);
        assert(wonder::matches(file,expected)&&wonder::matches(src,original));
        write(dest+"/extra","keep");
        assert(!change(sd,p,State::ConfigActive,"")&&wonder::matches(dest+"/extra","keep"));
        fs::remove(dest+"/extra");
        assert(change(sd,p,State::ConfigActive,"")&&!fs::exists(dest));
        assert(change(sd,p,State::ConfigReady,game)&&wonder::matches(file,expected));
        write(file,"edited");
        assert(inspect(sd,p,true)==State::ConfigConflict);
        assert(!change(sd,p,State::ConfigActive,""));
        std::cout<<p.id<<" OK"<<std::endl;
    }
    assert(i==8);
    // zlib block generated independently with Python, v5 offsets relative to the entry.
    auto sample=sd+"/compressed";
    const unsigned char bytes[]={120,156,43,200,207,41,206,206,4,0,9,25,2,147};
    string packed(reinterpret_cast<const char*>(bytes),sizeof(bytes));
    write(sample,string(73,0)+packed);
    auto blocks=num(73,8)+num(73+packed.size(),8),digest=pak::sha(packed);
    pak::Entry e{0,packed.size(),6,1,digest,blocks,0,65536,73};
    pak::Info info;info.index=73+packed.size();info.v=5;info.zlib=1;
    auto fp=fopen(sample.c_str(),"rb");
    string plain;
    assert(fp&&e.extract(fp,info,plain)&&plain=="polski");
    e.flags=1;assert(!e.extract(fp,info,plain));
    e.flags=0;blocks[0]=0;assert(!e.extract(fp,info,plain));
    fclose(fp);
    string bad="KEY,ENGLISH,POLISH\nX,one";
    assert(!table(bad,true));
    string invalid=dreamFixture();invalid[40]=2;
    assert(!dream(invalid));
    string duplicated=fixture(assets[5])+aligned("en")+aligned("English");
    assert(!unity(duplicated,Kind::Pairs));
}
