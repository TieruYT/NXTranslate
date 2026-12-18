#include "local_pl.hpp"
#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>
namespace fs=std::filesystem;
using namespace localpl;
static string fixture(const string& second,unsigned ver=22,string title="Localization - Shared",bool tree=false){
    string s(ver==22?48:20,0);
    auto set=[&](size_t i,uint32_t v){v=__builtin_bswap32(v);memcpy(s.data()+i,&v,4);};
    auto append=[&](uint32_t v){s.append(reinterpret_cast<char*>(&v),4);};
    s+="2021.3";s+='\0';append(38);s+=char(tree);append(1);append(49);s.append(19,0);
    if(tree){
        append(1);append(2);s.append(ver>=19?34:26,0);
        if(ver>=21)append(0);
    }
    append(2);s.resize((s.size()+3)&~size_t(3));
    string content;
    for(string script:{string("key\tPolish\tEnglish\r\n1\tWróć\tBack\r\n"),second}){
        auto asset=aligned(content.empty()?title:"Localization - NX")+aligned(script);
        append(content.empty()?1:2);append(0);append(content.size());if(ver==22)append(0);
        append(asset.size());append(0);
        content+=asset;
    }
    set(ver==22?20:0,s.size()-(ver==22?48:20));set(8,ver);set(ver==22?36:12,256);
    s.resize(256);s+=content;set(ver==22?28:4,s.size());
    return s;
}
int main(int argc,char** argv){
    assert(argc==2&&installer::initCrypto());
    string sd=argv[1],game=sd+"/game",trace,out;
    auto& p=*find(string(ocId));
    auto dest=live(sd,p),src=game+"/"+sharedPath;
    fs::create_directories(game+"/Data");
    auto wide=[](View text,bool big,bool bom){
        string result=bom?(big?"\xfe\xff":"\xff\xfe"):"";
        for(char c:text){
            if(big)result+='\0';
            result+=c;
            if(!big)result+='\0';
        }
        return result;
    };
    string input="Text ID\tEN_us\tfr\tpl-PL\r\n1\tMenu\tFR\tOpcje\r\n2\tKeep\tFR\t\r\nEND\t\r\n";
    string expected="Text ID\tEN_us\tfr\tpl-PL\r\n1\tOpcje\tFR\tMenu\r\n2\tKeep\tFR\t\r\nEND\t\r\n";
    for(bool big:{true,false})for(bool bom:{false,true}){
        auto bytes=wide(input,big,bom);
        unitytsv::Tsv sheet(bytes);
        assert(sheet.patch(out)&&sheet.changes==1&&out==wide(expected,big,bom));
    }
    assert(!unitytsv::Tsv("key\tEnglish\tEN\tPL\n1\ta\tb\tc").patch(out));
    assert(!unitytsv::Tsv("key\tEnglish\tSpanish\n1\ta\tb").patch(out));
    assert(!unitytsv::Tsv("key\tEnglish\tPolish\n1\ta\t\"bad").patch(out));
    string padded="key\tEnglish\tPolish"+string(16379,'\t')+"\n1\tBack\tWróć";
    assert(unitytsv::Tsv(padded).patch(out)&&out.ends_with("1\tWróć\tBack"));
    auto partial=fixture("key\tEN\tDE\n1\tHello\tHallo");
    auto saved=partial;
    assert(!unitySheets(partial,&trace,true)&&saved==partial&&trace.starts_with("sheets.header_languages"));
    assert(trace.find("Hello")==string::npos&&trace.find("pl_col=0")!=string::npos);
    auto bad=fixture("key\tEnglish\tPolish\n1\tTest");
    std::ofstream(src)<<bad;
    assert(!change(sd,p,State::ConfigReady,game,&trace)&&trace.starts_with("sheets.rows"));
    assert(!fs::exists(dest));
    auto good=fixture("key\tEnglish\tPolish\n1\t\"Menu\nA\"\tOpcje");
    std::ofstream(src)<<good;
    for(int i=0;i<2;i++){
        assert(change(sd,p,State::ConfigReady,game,&trace));
        assert(inspect(sd,p,false)==State::ConfigActive);
        assert(binaryRead(dest+"/romfs/"+sharedPath,out)&&out.size()==good.size());
        assert(out.find("1\tBack\tWróć\r\n")!=string::npos&&out.find("1\tOpcje\t\"Menu\nA\"")!=string::npos);
        assert(binaryRead(src,out)&&out==good);
        assert(change(sd,p,State::ConfigActive,"",&trace)&&!fs::exists(dest));
    }
    assert(verifiedUnity(ocId,"1.0.19")&&!verifiedUnity(ocId,"1.0.18"));
    assert(!verifiedUnity(probes[0].id,"1.0.19"));
    for(unsigned v=17;v<=22;v++)for(bool tree:{true,false}){
        auto raw=fixture("key\tEN\tPL\n1\tMenu\tOpcje",v,"Translations.tsv",tree);
        assert(unitySheets(raw,&trace,false)&&raw.find("1\tOpcje\tMenu")!=string::npos);
    }
    auto csv=fixture("key,English,Polish\n1,Menu,Opcje\n",19,"Languages");
    assert(unitySheets(csv,&trace,false)&&csv.find("1,Opcje,Menu")!=string::npos);
    unsigned count=0;
    auto trial=[&](const Profile& item){
        if(!unityProfile(item)||View(item.id)==ocId)return;
        ++count;
        auto dir=live(sd,item),resource=game+"/"+resourcePath;
        std::ofstream(resource)<<"no language table";
        assert(change(sd,item,State::ConfigReady,game,&trace));
        assert(inspect(sd,item,false)==State::ConfigActive);
        assert(binaryRead(dir+"/romfs/"+sharedPath,out)&&out.find("1\tBack\tWróć")!=string::npos);
        assert(change(sd,item,State::ConfigActive,"")&&!fs::exists(dir));
        auto resourceBytes=fixture(wide(input,false,true),17,"Localisation.txt");
        std::ofstream(resource,std::ios::binary)<<resourceBytes;
        assert(change(sd,item,State::ConfigReady,game,&trace));
        assert(inspect(sd,item,false)==State::ConfigActive);
        assert(binaryRead(dir+"/romfs/"+resourcePath,out)&&out.find(wide(expected,false,true))!=string::npos);
        assert(change(sd,item,State::ConfigActive,"")&&!fs::exists(dir));
        assert(wonder::matches(resource,resourceBytes)&&wonder::matches(src,good));
        fs::remove(resource);
    };
    for(auto& profile:probes)trial(profile);
    for(auto& profile:assets)trial(profile);
    trial(oddworld);
    assert(count==27);
    std::cout<<count<<" other Unity profiles, both paths, install and undo OK\n";
    good.pop_back();
    assert(!unitySheets(good,&trace,true));
    fs::create_directories(dest);
    std::ofstream(dest+"/other")<<"test";
    assert(inspect(sd,p,true)==State::ConfigConflict&&!change(sd,p,State::ConfigReady,game));
    std::cout<<"OC2 v22 multi-table, invalid rows, bounds, conflict and undo OK\n";
}
