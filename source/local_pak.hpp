#pragma once
#include "local_assets.hpp"
#include <map>
#include <memory>
#ifdef __SWITCH__
#include <mbedtls/sha1.h>
#include <zlib.h>
#else
extern "C" unsigned char* SHA1(const unsigned char*,size_t,unsigned char*);
extern "C" int uncompress(unsigned char*,unsigned long*,const unsigned char*,unsigned long);
#endif

namespace localpl::pak {
constexpr uint32_t Magic=0x5a6f12e1;
constexpr size_t MaxIndex=48*1024*1024,MaxText=16*1024*1024;
inline string sha(View s){
    unsigned char hash[20];
    auto bytes=reinterpret_cast<const unsigned char*>(s.data());
#ifdef __SWITCH__
    if(mbedtls_sha1_ret(bytes,s.size(),hash))return {};
#else
    if(!SHA1(bytes,s.size(),hash))return {};
#endif
    return string(reinterpret_cast<char*>(hash),20);
}
inline string num(uint64_t n,int size=4){return string(reinterpret_cast<char*>(&n),size);}
inline string str(const string& s){return num(s.size()+1)+s+'\0';}
struct Cursor {
    View s;
    size_t i=0;
    bool ok=true;
    View take(size_t n){
        if(!ok||n>s.size()-i){ok=false;return {};}
        auto a=s.substr(i,n);i+=n;return a;
    }
    uint64_t get(size_t n=4){
        uint64_t x=0;
        auto a=take(n);
        if(ok)std::memcpy(&x,a.data(),n);
        return x;
    }
    string name(){
        auto n=get();
        if(!n||n>2048){ok=false;return {};}
        auto a=take(n);
        if(!ok||a.find('\0')!=n-1){ok=false;return {};}
        return string(a.substr(0,n-1));
    }
};
inline bool load(FILE* f,uint64_t offset,size_t n,string& s){
    if(offset>INT64_MAX||fseeko(f,offset,SEEK_SET))return false;
    s.resize(n);
    return fread(s.data(),1,n,f)==n;
}
struct Info {
    unsigned v=0;
    bool narrow=false;
    uint64_t index=0;
    string trailer;
    unsigned zlib=0;
};
inline bool index(FILE* fp,Info& a,string& data){
    if(fseeko(fp,0,SEEK_END))return false;
    auto length=ftello(fp);
    if(length<44)return false;
    for(unsigned extra:{0u,128u,160u,161u}){
        if(uint64_t(length)<extra+44)continue;
        uint64_t pos=length-extra-44;
        string footer;
        if(!load(fp,pos,44+extra,footer)||word(footer,0)!=Magic)continue;
        a.v=word(footer,4);
        if(a.v<3||a.v>9||(a.v<8&&extra)||(a.v==8&&extra!=128&&extra!=160)||
           (a.v==9&&(extra!=161||footer[44])))continue;
        unsigned prefix=a.v>=7?17:a.v>=4?1:0;
        string flags;
        if(pos<prefix||(prefix&&(!load(fp,pos-prefix,prefix,flags)||flags.back())))return false;
        Cursor c{footer,8};
        a.index=c.get(8);
        auto n=c.get(8);
        if(!n||n>MaxIndex||n>pos-prefix||a.index!=pos-prefix-n||!load(fp,a.index,n,data)||
           sha(data)!=c.take(20))return false;
        a.narrow=extra==128;
        a.trailer=footer.substr(44);
        a.zlib=a.v<8?1:0;
        for(size_t j=a.v==9;j+32<=extra;j+=32)
            if(a.trailer.compare(j,5,"Zlib\0",5)==0)a.zlib=1+j/32;
        return true;
    }
    return false;
}
struct Entry {
    uint64_t offset,size,raw,method;
    View hash,blocks;
    unsigned flags,chunk,header;
    bool parse(Cursor& c,const Info& a){
        auto pos=c.i;
        offset=c.get(8);size=c.get(8);raw=c.get(8);method=c.get(a.narrow?1:4);
        hash=c.take(20);
        if(method){
            auto count=c.get();
            if(count>1000000)return false;
            blocks=c.take(16*count);
        }
        flags=c.get(1);chunk=c.get();header=c.i-pos;
        return c.ok;
    }
    bool extract(FILE* fp,const Info& a,string& data)const{
        if(flags||!size||size>MaxText||!raw||raw>MaxText||offset>a.index||
           header>a.index-offset||size>a.index-offset-header)return false;
        string packed;
        if(!load(fp,offset+header,size,packed)||sha(packed)!=hash)return false;
        if(!method){data.swap(packed);return size==raw;}
        if(method!=a.zlib||!chunk||blocks.size()/16!=(raw+chunk-1)/chunk)return false;
        data.resize(raw);
        Cursor c{blocks};
        size_t in=0,out=0;
        while(c.i<blocks.size()){
            auto from=c.get(8),to=c.get(8);
            if(from!=(a.v>=5?0:offset)+header+in||to<=from||to-from>size-in)return false;
            unsigned long n=std::min<uint64_t>(chunk,raw-out),actual=n;
            if(uncompress(reinterpret_cast<unsigned char*>(data.data()+out),&actual,
                reinterpret_cast<const unsigned char*>(packed.data()+in),to-from)||actual!=n)return false;
            out+=n;in+=to-from;
        }
        return out==raw&&in==size;
    }
};
using Texts=std::map<string,string>;
inline bool build(const Info& a,const Texts& texts,string& out){
    if(texts.empty())return false;
    string idx=str("../../../")+num(texts.size());
    out.clear();
    for(auto& [name,data]:texts){
        if(out.size()+data.size()>MaxText)return false;
        auto digest=sha(data);
        if(digest.size()!=20)return false;
        auto entry=num(data.size(),8)+num(data.size(),8)+num(0,a.narrow?1:4)+digest+num(0,5);
        idx+=str(name)+num(out.size(),8)+entry;
        out+=num(0,8)+entry;
        out+=data;
    }
    auto hash=sha(idx);
    if(hash.size()!=20)return false;
    auto pos=out.size();
    out+=idx;
    out+=string(a.v>=7?17:a.v>=4?1:0,0)+num(Magic)+num(a.v)+num(pos,8)+num(idx.size(),8)+hash+a.trailer;
    return true;
}
inline bool patch(const Profile& p,const string& path,string& out){
    struct Close{void operator()(FILE* fp)const{fclose(fp);}};
    std::unique_ptr<FILE,Close> f(fopen(path.c_str(),"rb"));
    string bytes;
    Info a;
    if(!f||!index(f.get(),a,bytes))return false;
    Cursor c{bytes};
    auto mount=c.name();
    auto count=c.get();
    if(!mount.starts_with("../../../")||!mount.ends_with('/')||count>600000)return false;
    string project=string(p.path).substr(0,string(p.path).find('/'));
    string base=project+"/Content/Localization/";
    bool multi=project=="Dungeons"||project=="ZoneUE4";
    std::map<string,Entry> entries;
    for(size_t i=0;i<count;i++){
        auto name=c.name();
        Entry e{};
        if(!e.parse(c,a))return false;
        if(!name.ends_with(".locres"))continue;
        string full=mount.substr(9)+name;
        if(!full.starts_with(base)||full.find("..")!=string::npos||
           full.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_./-")!=string::npos)continue;
        if(entries.size()>1024||!entries.emplace(full,e).second)return false;
    }
    if(!c.ok||c.i!=bytes.size())return false;
    Texts texts;
    size_t total=0;
    for(auto& [name,e]:entries){
        string rel=name.substr(base.size());
        size_t slash=rel.find('/');
        if(!slash||slash==string::npos)continue;
        string category=rel.substr(0,slash);
        if(project=="ZoneUE4"&&category=="ConsoleText")continue;
        if(!multi&&project!="RSG"&&category!=(project=="MarsOrDie"?"MoD":"Game"))continue;
        auto rest=rel.substr(slash+1);
        if(!rest.starts_with("pl/")&&!rest.starts_with("pl-PL/"))continue;
        auto leaf=rest.substr(rest.find('/')+1);
        if(leaf.find('/')!=string::npos)continue;
        auto prefix=base+category+"/";
        if(rest.starts_with("pl/")&&entries.count(prefix+"pl-PL/"+leaf))continue;
        string data;
        if(!e.extract(f.get(),a,data)||data.size()<5)return false;
        for(string lang:{"en","en-GB"}){
            if(lang=="en-GB"&&!multi)continue;
            string target=prefix+lang+"/"+leaf;
            if(!entries.count(target))continue;
            total+=data.size();
            if(total>MaxText||!texts.emplace(target,data).second)return false;
        }
    }
    return build(a,texts,out);
}
}
