#pragma once
#include "ips_import.hpp"
#include <memory>
#include <string_view>
#ifdef __SWITCH__
#include <lz4.h>
#else
extern "C" int LZ4_decompress_safe(const char*,char*,int,int);
#endif

// Local language selection according to masagrator/FLiNSGM (DOOM and
// Burnout Paradise Remastered). Never copy game segments to SD or a server.
namespace gamebuild {
using std::string;
using View=std::string_view;
constexpr char Doom[]="0100416004C00000", Burnout[]="0100DBF01000A000";
inline bool target(const string& id){return id==Doom||id==Burnout;}
struct Info {
    string build,detail,patch;
};
inline std::map<string,Info> scans;
inline const Info& get(const string& id){
    static const Info empty;
    auto it=scans.find(id);
    return it==scans.end()?empty:it->second;
}
inline uint32_t word(View v,size_t i){
    uint32_t x;memcpy(&x,v.data()+i,4);return x;
}
using Changes=std::map<uint32_t,uint32_t>;
inline string encode(const Changes& changes){
    string out="IPS32";
    for(auto [at,w]:changes){
        if(at%4||at>=0x1fffff00)return {};
        for(int shift=24;shift>=0;shift-=8)out+=char((at+0x100)>>shift);
        out+=char(0);out+=char(4);
        for(int shift=0;shift<32;shift+=8)out+=char(w>>shift);
    }
    out+="EEOF";
    return userips::format(out)?out:"";
}
struct Ref {uint32_t start,end;View value;};
// Only exact NUL-terminated locale literals in read-only data.
inline bool refs(View code,View ro,uint32_t base,std::vector<Ref>& found){
    for(uint32_t i=0;i+4<=code.size();i+=4){
        uint32_t op=word(code,i);
        if((op&0x1f000000)!=0x10000000||(op&31)==31)continue;
        int64_t delta=((op>>29)&3)|((op>>3)&0x1ffffc);
        if(delta>=0x100000)delta-=0x200000;
        bool page=op>>31;
        int64_t addr=page?(i&~4095u)+delta*4096:i+delta;
        if(page&&(addr+4095<base||addr>=int64_t(base+ro.size())))continue;
        for(uint32_t j=i;j<=i+24&&j+4<=code.size();j+=4){
            int64_t at=addr;
            if(page){
                if(j==i)continue;
                uint32_t add=word(code,j);
                if((add&0xffc003e0)!=(0x91000000|((op&31)<<5))){
                    if((add&31)==(op&31)||(add&0x7c000000)==0x14000000)break;
                    continue;
                }
                at+=(add>>10)&4095;
            }
            if(at>=base&&uint64_t(at-base)<ro.size()){
                auto sub=ro.substr(at-base,16);
                auto n=sub.find('\0');
                if(n!=View::npos&&n>=2){
                    auto v=sub.substr(0,n);
                    if(v=="english"||v=="en"||v=="en-GB"||v=="en-US"||v=="ja"||v=="de"||
                       v=="fr"||v=="fr-CA"||v=="es"||v=="it"||v=="es-419"||
                       v=="german"||v=="russian"||v=="french"||v=="japanese"||
                       v=="spanish"||v=="italian"||v=="portuguese"){
                        if(found.size()>=8192)return false;
                        found.push_back({i,j,v});
                    }
                }
            }
            break;
        }
    }
    return true;
}
inline bool redirect(View code,Ref ref,uint32_t to,Changes& edits){
    uint32_t op=word(code,ref.start);
    int64_t d=int64_t(to)-ref.start;
    if(ref.start!=ref.end){
        auto add=word(code,ref.end);
        if((op&31)!=(add&31)||ref.end!=ref.start+4)return false;
        d=int64_t(to>>12)-(ref.start>>12);
        edits[ref.end]=(add&~0x3ffc00u)|((to&4095)<<10);
    }
    if(d<-(1<<20)||d>=(1<<20))return false;
    edits[ref.start]=(op&0x9f00001f)|((uint32_t(d)&3)<<29)|((uint32_t(d)&0x1ffffc)<<3);
    return true;
}
inline void analyze(Info& info,const string& id,View code,View ro,uint32_t base){
    info.patch.clear();
    std::vector<Ref> all;
    if(!target(id)||!refs(code,ro,base,all)){info.detail="invalid-refs";return;}
    std::vector<Changes> matches;
    auto count=[&](View v){return std::count_if(all.begin(),all.end(),[&](Ref r){return r.value==v;});};
    info.detail="refs="+std::to_string(all.size());
    if(id==Burnout){
        // The published layout has two distinct English returns 16 bytes apart.
        int pairs=0;
        for(uint32_t i=0x114;i+20<=code.size();i+=4){
            auto a=word(code,i),b=word(code,i+16);
            if((a!=0x32000be0&&a!=0x528000e0)||(b!=0x52800100&&b!=0x321d03e0))continue;
            pairs++;
            std::set<View> names;
            for(auto r:all)if(r.start>=i-0x114&&r.end<i)names.insert(r.value);
            if(names.contains("en-US")&&names.contains("en-GB")&&names.contains("ja")&&
               names.contains("fr-CA")&&names.contains("es-419")&&names.size()>=7)
                matches.push_back({{i,0x52800260},{i+16,0x52800260}});
            if(matches.size()>1||pairs>256)break;
        }
        info.detail+=" pairs="+std::to_string(pairs)+" en-US="+std::to_string(count("en-US"));
    }else{
        // Resolve existing Polish literals only. Never overwrite a shared language string.
        auto literal=[&](View v){
            auto pos=ro.find(v);
            while(pos!=View::npos&&pos&&ro[pos-1]!=0)pos=ro.find(v,pos+1);
            return pos;
        };
        auto pl=literal(View("polish\0",7)),abbr=literal(View("pl\0",3));
        info.detail+=" english="+std::to_string(count("english"))+" en="+std::to_string(count("en"))+
            " en-GB="+std::to_string(count("en-GB"))+" polish="+std::to_string(pl!=View::npos);
        if(pl==View::npos)return;
        size_t nearby=0,locales=0;
        bool linked=false;
        for(auto gb:all)if(gb.value=="en-GB"){
            std::set<View> languages;
            std::vector<Ref> codes{gb},engs;
            for(auto n:all){
                if(n.start+0x200>=gb.start&&n.start<=gb.start+0x200){
                    if(n.value=="en")codes.push_back(n);
                    if(n.value=="english")engs.push_back(n);
                }
                if(n.start+0x600>=gb.start&&n.start<=gb.start+0x600){
                    if(n.value=="german"||n.value=="russian"||n.value=="french"||n.value=="japanese"||
                       n.value=="spanish"||n.value=="italian"||n.value=="portuguese")languages.insert(n.value);
                }
            }
            nearby=std::max(nearby,codes.size());
            locales=std::max(locales,languages.size());
            if(languages.size()<3||codes.size()!=2||engs.empty()||engs.size()>2)continue;
            linked=true;
            Changes edits;
            bool ok=true;
            for(auto r:engs)if(!redirect(code,r,base+pl,edits)){ok=false;break;}
            if(!ok)continue;
            if(abbr!=View::npos&&(!redirect(code,codes[0],base+abbr,edits)||
                                  !redirect(code,codes[1],base+abbr,edits)))continue;
            matches.push_back(edits);
            if(matches.size()>1)break;
        }
        info.detail+=" pl="+std::to_string(abbr!=View::npos)+" nearby="+std::to_string(nearby)+
                     " locales="+std::to_string(locales)+" linked="+std::to_string(linked);
    }
    info.detail+=" matches="+std::to_string(matches.size());
    if(matches.size()==1)info.patch=encode(matches.front());
}
template<class Read>
Info inspect(const string& id,const string& version,uint64_t size,bool deep,Read read){
    Info info;
    char h[0x100];
    if(size<sizeof(h)||!read(0,h,sizeof(h))||memcmp(h,"NSO0",4)){
        info.detail="invalid-header";return info;
    }
    View header(h,sizeof(h));
    auto u=[&](int i){return word(header,i);};
    for(int i=0x40;i<0x60;i++){
        constexpr char hex[]="0123456789ABCDEF";
        info.build+=hex[uint8_t(h[i])>>4];info.build+=hex[h[i]&15];
    }
    if(info.build.find_first_not_of('0')==string::npos){
        info.build.clear();info.detail="no-build";return info;
    }
    info.detail="header";
    if(!target(id))return info;
    if(version!=(id==Doom?"1.4":"1.0.0")){info.detail="unsupported-version";return info;}
    if(!deep){info.detail="full-mode-required";return info;}
    if(u(0x14)||u(0x18)%4||u(0x24)<u(0x18)||u(0x24)>0x18000000){
        info.detail="invalid-layout";return info;
    }
    std::unique_ptr<char[]> bytes[2];
    View segment[2];
    uint64_t previous=sizeof(h);
    for(int i=0;i<2;i++){
        uint32_t offset=u(16+i*16),n=u(24+i*16);
        bool compressed=u(12)&(1u<<i);
        uint32_t packed=compressed?u(0x60+i*4):n;
        if(!n||!packed||n>128*1024*1024||packed>132*1024*1024||
           offset<previous||uint64_t(offset)+packed>size){info.detail="invalid-segment";return info;}
        previous=uint64_t(offset)+packed;
        bytes[i].reset(new(std::nothrow) char[n]);
        std::unique_ptr<char[]> buf(compressed?new(std::nothrow) char[packed]:nullptr);
        if(!bytes[i]||(compressed&&!buf)){info.detail="memory";return info;}
        if(!read(offset,compressed?buf.get():bytes[i].get(),packed)){info.detail="read";return info;}
        if(compressed&&LZ4_decompress_safe(buf.get(),bytes[i].get(),packed,n)!=int(n)){
            info.detail="lz4";return info;
        }
        unsigned char digest[32];
        crypto_hash_sha256(digest,reinterpret_cast<unsigned char*>(bytes[i].get()),n);
        if(memcmp(digest,h+0xa0+32*i,32)){info.detail="segment-hash";return info;}
        segment[i]=View(bytes[i].get(),n);
    }
    analyze(info,id,segment[0],segment[1],u(0x24));
    return info;
}
}
