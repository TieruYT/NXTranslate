#include <cassert>
#include <filesystem>
#include <iostream>
#include <fstream>
#include "local_pl.hpp"
#include "build_scan.hpp"
extern "C" int LZ4_compress_default(const char*,char*,int,int);
using namespace gamebuild;
using batch::State;
namespace fs=std::filesystem;
static void set(string& s,int at,uint32_t x){memcpy(&s.at(at),&x,4);}
static string fixture(bool doom,bool ambiguous,bool compress,bool realLayout=false){
    string h(256,0),code(8192,0),ro(8192,0);
    h.replace(0,4,"NSO0");h[0x40]=doom?1:2;
    set(h,0xc,compress?27:24);
    set(h,0x24,8192);
    size_t off=32;
    auto ref=[&](uint32_t at,string name){
        ro.replace(off,name.size(),name);
        if(at){
            if(doom){
                set(code,at,0x90000002|(((2-(at>>12))&3)<<29));
                set(code,at+4,0x91000042|(off<<10));
            }else{
                uint32_t d=8192+off-at;
                set(code,at,0x10000001|((d&3)<<29)|((d&0x1ffffc)<<3));
            }
        }
        off+=16;
    };
    for(int i=0;i<=(ambiguous?1:0);i++){
        auto start=0x100+i*4096;
        int x=start+8;
        if(doom){
            for(auto name:{"german","russian","english","en-GB","en","japanese"}){ref(x,name);x+=12;}
            if(realLayout){ref(x,"english");x+=12;}
            ref(0,"polish");ref(0,"pl");
        }else{
            for(auto name:{"en-US","en-GB","ja","de","fr","fr-CA","es","es-419","it"}){ref(x,name);x+=16;}
            set(code,start+0x114,0x32000be0);set(code,start+0x124,realLayout?0x321d03e0:0x52800100);
        }
    }
    for(int i=0;i<2;++i){
        string data=i?ro:code;
        set(h,16+16*i,h.size());set(h,24+16*i,data.size());
        crypto_hash_sha256(reinterpret_cast<unsigned char*>(h.data()+0xa0+32*i),
            reinterpret_cast<unsigned char*>(data.data()),data.size());
        if(compress){
            string tmp(9000,0);
            int n=LZ4_compress_default(data.data(),tmp.data(),data.size(),tmp.size());
            assert(n>0);data=tmp.substr(0,n);
        }
        set(h,0x60+i*4,data.size());h+=data;
    }
    return h;
}
int main(int argc,char** argv){
    assert(argc==2&&installer::initCrypto());
    string sd=argv[1];
    for(bool doom:{false,true}){
        string id=doom?Doom:Burnout,version=doom?"1.4":"1.0.0";
        auto parse=[&](string image,string ver,bool deep=true){
            return inspect(id,ver,image.size(),deep,[&](size_t pos,char* out,size_t n){
                assert(n+pos<=image.size());memcpy(out,image.data()+pos,n);return true;
            });
        };
        auto image=fixture(doom,false,false);
        auto result=parse(image,version);
        auto local=[&](bool ok){return fromSD(sd,id,version,true,{"","fsp-ldr=0x00000615",{}},[&](){return ok;});};
        assert(local(true).detail.find("main-missing")!=string::npos);
        auto path=localMain(sd,id,version);
        fs::create_directories(fs::path(path).parent_path());
        std::ofstream(path,std::ios::binary)<<image;
        assert(local(true).detail.find("main-mismatch")!=string::npos&&local(true).patch.empty());
        auto other=image;
        for(int i=0;i<8;i++)other[64+i]=char(std::stoi(expected(id,version).substr(i*2,2),nullptr,16));
        std::ofstream(path,std::ios::binary)<<other;
        assert(local(false).patch.empty()&&local(true).patch==result.patch&&!local(true).patch.empty());
        assert(local(true).build.starts_with(expected(id,version)));
        std::cout<<"SD fallback, wrong BID and cancellation OK\n";
        std::cout<<id<<" "<<result.detail<<"\n";
        assert(result.build.size()==64&&userips::format(result.patch));
        assert(parse(fixture(doom,false,true),version).patch==result.patch);
        assert(parse(fixture(doom,true,false),version).patch.empty());
        assert(parse(image,"1.0.9").patch.empty());
        assert(parse(image,version,false).patch.empty());
        assert(parse(image.substr(0,0x105),version).patch.empty());
        image.back()^=1;
        assert(parse(image,version).patch.empty());
        assert(result.patch.size()==size_t(doom?69:29));
        auto realRes=parse(fixture(doom,false,true,true),version);
        assert(realRes.patch.size()==size_t(doom?89:29));
        if(!doom)assert(word(result.patch,11)==0x52800260&&word(result.patch,21)==0x52800260&&realRes.patch==result.patch);
        else assert(word(result.patch,21)==(0x91000042|(128<<10)));
        scans[id]=result;
        userips::Candidate file;
        assert(prepare(sd,id,version,file)&&file.state==State::ImportReady);
        auto wrong=result;wrong.build[0]='A';
        assert(!apply(sd,file,wrong,true)&&!apply(sd,file,result,false));
        assert(apply(sd,file,result,true)&&!apply(sd,file,result,true));
        scans.clear();
        assert(prepare(sd,id,version,file)&&file.state==State::ImportActive);
        assert(userips::change(sd,file,version,true));
        assert(!fs::exists(wonder::root(sd)+"/NXTranslate-"+id));
        scans[id]=result;
        assert(prepare(sd,id,version,file)&&apply(sd,file,result,true));
        assert(prepare(sd,id,"9.9",file)&&file.state==State::ImportOld);
        assert(userips::change(sd,file,"9.9",true));
        fs::create_directories(userips::inbox(sd,id,version));
        assert(wonder::writeNew(userips::inbox(sd,id,version)+"/"+wrong.build+".ips",result.patch));
        assert(prepare(sd,id,version,file)&&file.state==State::ImportConflict);
    }
    std::cout<<"NSO, LZ4, exact patch bytes, ambiguity, conflict, install and undo OK\n";
}
