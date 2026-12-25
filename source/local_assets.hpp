#pragma once
#include <cstring>
#include <map>
#include <string_view>
#include <vector>
#include "rayman_pl.hpp"

// Local, fixed-size language edits following masagrator/FLiNSGM.
// The shipped program contains no game data.
namespace localpl {
using std::string;
using View=std::string_view;
enum class Kind {Config,Metadata,Header,Columns,Pairs,GameMaker,Pak,Oddworld,Probe,Loc8};
struct Profile {
    const char* id;
    const char* path;
    Kind kind=Kind::Config;
    const char* patch=nullptr;
};
constexpr Profile castle{"0100F5500FA0E000","locale.ini"};
constexpr Profile fia{"01007510040E8000","COMMON/SETTINGS/SETTINGS.CFG"};
constexpr Profile assets[]={
    {"010069400B6BE000","Data/Managed/Metadata/global-metadata.dat",Kind::Metadata},
    {"010086B00BB50000","Data/resources.assets",Kind::Header},
    {"010089D00E236000","Data/resources.assets",Kind::Header},
    {"0100DB20107BE000","Data/resources.assets",Kind::Header},
    {"0100A42004718000","Data/resources.assets",Kind::Columns},
    {"010002B00C534000","Data/resources.assets",Kind::Pairs},
    {"01000CB00D094000","game.win",Kind::GameMaker},
    {"01009BC00B872000","COB/Content/Paks/COB-Switch.pak",Kind::Pak,"COB/Content/Paks/COB-Switch_P.pak"},
    {"0100DCF0093EC000","RSG/Content/Paks/pakchunk0-Switch.pak",Kind::Pak,"RSG/Content/Paks/pakchunk0-Switch_P.pak"},
    {"0100A8200C372000","Headsnatchers/Content/Paks/Headsnatchers-Switch.pak",Kind::Pak,"Headsnatchers/Content/Paks/Headsnatchers-Switch_P.pak"},
    {"010044500CF8E000","HellbladeGame/Content/Paks/HellbladeGame-Switch.pak",Kind::Pak,"HellbladeGame/Content/Paks/HellbladeGame-Switch_P.pak"},
    {"01002FC00412C000","Atlas/Content/Paks/Atlas-Switch.pak",Kind::Pak,"Atlas/Content/Paks/Atlas-Switch_P.pak"},
    {"010048200B606000","MarsOrDie/Content/Paks/MarsOrDie-Switch.pak",Kind::Pak,"MarsOrDie/Content/Paks/MarsOrDie-Switch_P.pak"},
    {"01006C100EC08000","Dungeons/Content/Paks/pakchunk0-Switch.pak",Kind::Pak,"Dungeons/Content/Paks/pakchunk0-Switch_P.pak"},
    {"0100E6B00DEA4000","ZoneUE4/Content/Paks/ZoneUE4-Switch.pak",Kind::Pak,"ZoneUE4/Content/Paks/ZoneUE4-Switch_P.pak"},
    {"01005FF002E2A000","enginedata/localisation/localisation.loc8",Kind::Loc8}
};
}
#include "flins.hpp"
namespace localpl {
inline const Profile* find(const string& id){
    if(id==oddworld.id)return &oddworld;
    for(auto& p:probes)if(id==p.id)return &p;
    for(auto& p:assets)if(id==p.id)return &p;
    return id==castle.id?&castle:id==fia.id?&fia:nullptr;
}
inline const char* target(const Profile& p){return p.patch?p.patch:p.path;}
inline uint32_t word(View s,size_t i){
    uint32_t v=0;
    if(i<=s.size()&&s.size()-i>=4)std::memcpy(&v,s.data()+i,4);
    return v;
}
inline bool metadata(string& s){
    if(s.size()<64||word(s,0)!=0xfab11baf||word(s,4)<16||word(s,4)>31)return false;
    size_t index=word(s,8),bytes=word(s,12),data=word(s,16),len=word(s,20);
    if(index<24||bytes%8||index+bytes>data||data+len>s.size())return false;
    size_t found=0;
    for(size_t i=index;i<index+bytes;i+=8){
        size_t n=word(s,i),pos=word(s,i+4);
        if(n+pos>len)return false;
        if(n==3&&s.compare(data+pos,n,"_en")==0){
            if(found)return false;
            found=data+pos;
        }
    }
    if(!found)return false;
    s.replace(found,3,"_pl");
    return true;
}
inline bool table(string& text,bool columns){
    if(text.size()>16*1024*1024||text.find('\0')!=string::npos)return false;
    size_t first=text.find('\n');
    if(first==string::npos||first>8192)return false;
    for(char sep:{',',';','\t','|'}){
        string out;
        size_t width=0,en=0,pl=0,rows=0,start=0;
        bool quoted=false;
        std::vector<View> fields;
        for(size_t i=0;i<=text.size();i++){
            char c=i==text.size()?'\n':text[i];
            if(c=='"')quoted=!quoted;
            if(quoted||(c!=sep&&c!='\n'))continue;
            bool cr=c=='\n'&&i>start&&text[i-1]=='\r';
            fields.push_back(View(text).substr(start,i-start-cr));
            if(fields.size()>512)return false;
            start=i+1;
            if(c==sep)continue;
            if(!rows){
                width=fields.size();
                en=pl=width;
                for(size_t j=0;j<width;j++){
                    auto f=fields[j];
                    if(f.size()>=2&&f.front()=='"'&&f.back()=='"')f=f.substr(1,f.size()-2);
                    if(f=="English"||f=="ENGLISH"){if(en!=width)return false;en=j;}
                    if(f=="Polish"||f=="POLISH"){if(pl!=width)return false;pl=j;}
                }
                if(en==width||pl==width||(columns&&en!=1))break;
            }else if(fields.size()!=width&&!(fields.size()==1&&fields.front().empty()))return false;
            if(fields.size()==width&&(!columns||rows))std::swap(fields[en],fields[pl]);
            for(size_t j=0;j<fields.size();j++){
                if(j)out+=sep;
                out+=fields[j];
            }
            if(cr)out+='\r';
            if(i<text.size())out+='\n';
            if(!columns){out.append(text,i+1);text.swap(out);return true;}
            rows++;
            fields.clear();
        }
        if(columns&&rows>1&&!quoted&&out.size()==text.size()){text.swap(out);return true;}
    }
    return false;
}
inline string aligned(const string& s){
    uint32_t n=s.size();
    string a(reinterpret_cast<const char*>(&n),4);
    a+=s;a.resize((a.size()+3)&~size_t(3));
    return a;
}
inline bool unity(string& s,Kind kind){
    if(s.size()<32)return false;
    auto ver=__builtin_bswap32(word(s,8));
    if(ver<9||ver>22||s[16]!=0)return false;
    size_t start=__builtin_bswap32(word(s,12));
    if(ver==22){
        if(s.size()<48||word(s,32))return false;
        start=__builtin_bswap32(word(s,36));
    }
    if(start<20||start>=s.size())return false;
    if(kind==Kind::Pairs){
        size_t first=0,second=0,span=0;
        for(bool reverse:{false,true}){
            auto pair=[&](const string& code,const string& name){
                return reverse?aligned(name)+aligned(code):aligned(code)+aligned(name);
            };
            auto en=pair("en","English"),pl=pair("pl","Polish");
            size_t a=s.find(en,start),b=s.find(pl,start);
            if(a==string::npos||b==string::npos)continue;
            if(span||a%4||b%4||std::max(a,b)-std::min(a,b)>8192||
               s.find(en,a+1)!=string::npos||s.find(pl,b+1)!=string::npos)return false;
            first=a;second=b;span=en.size();
        }
        if(!span||std::max(first,second)-std::min(first,second)<span)return false;
        std::swap_ranges(s.begin()+first,s.begin()+first+span,s.begin()+second);
        return true;
    }
    size_t at=0,len=0;
    for(auto name:{"Localization","localization","Localization.txt","localization.txt"}){
        auto tag=aligned(name);
        size_t pos=s.find(tag,start);
        if(pos==string::npos)continue;
        if(at||pos%4||s.find(tag,pos+1)!=string::npos)return false;
        at=pos+tag.size()+4;len=word(s,at-4);
    }
    if(!at||!len||len>16*1024*1024||at+len>s.size())return false;
    string data=s.substr(at,len);
    if(!table(data,kind==Kind::Columns)||data.size()!=len)return false;
    s.replace(at,len,data);
    return true;
}
// UbiArt Framework localisation.loc8: rebuild English (lang_id=0) using Polish (lang_id=10)
// strings wherever Polish is non-empty. Entries that are empty or English in the Polish slot
// come from rayman_pl.hpp; the rest falls back to English (preventing "<EMPTY:...>"
// placeholders). Leave all other languages and trailer intact.
inline bool loc8(string& s){
    auto be32=[&](size_t i){return __builtin_bswap32(word(s,i));};
    auto putBe32=[&](string& out,uint32_t v){
        uint32_t b=__builtin_bswap32(v);
        out.append(reinterpret_cast<const char*>(&b),4);
    };
    if(s.size()<16||s.size()>16*1024*1024)return false;
    uint32_t langs=be32(0);
    if(langs<2||langs>64)return false;
    size_t off=4,enStart=0,enEnd=0;
    bool hasEn=false,hasPl=false;
    std::vector<std::pair<uint32_t,View>> enEntries;
    std::map<uint32_t,View> plMap;
    for(uint32_t i=0;i<langs;++i){
        if(off>s.size()||s.size()-off<8)return false;
        size_t blockStart=off;
        uint32_t id=be32(off),count=be32(off+4);
        off+=8;
        if(!count||count>200000)return false;
        if(id==0){if(hasEn)return false;hasEn=true;enStart=blockStart;}
        if(id==10){if(hasPl)return false;hasPl=true;}
        for(uint32_t j=0;j<count;++j){
            if(off>s.size()||s.size()-off<8)return false;
            uint32_t eid=be32(off),len=be32(off+4);
            off+=8;
            if(len>s.size()-off)return false;
            View text(s.data()+off,len);
            if(id==0)enEntries.emplace_back(eid,text);
            else if(id==10)plMap[eid]=text;
            off+=len;
        }
        if(id==0)enEnd=off;
    }
    if(!hasEn||!hasPl||enEntries.size()!=plMap.size()||s.size()-off>4096)return false;
    string rebuilt;
    rebuilt.reserve(enEnd-enStart+65536);
    putBe32(rebuilt,0);
    putBe32(rebuilt,uint32_t(enEntries.size()));
    size_t usedPl=0,fallbackEn=0;
    for(auto [eid,enText]:enEntries){
        auto it=plMap.find(eid);
        View chosen=(it!=plMap.end()&&!it->second.empty())?it->second:enText;
        auto own=raymanpl::find(chosen);
        if(!own.empty())chosen=own;
        if(it!=plMap.end()&&!it->second.empty())++usedPl;
        else if(!enText.empty())++fallbackEn;
        putBe32(rebuilt,eid);
        putBe32(rebuilt,uint32_t(chosen.size()));
        rebuilt.append(chosen.data(),chosen.size());
    }
    if(!usedPl||rebuilt.size()>32*1024*1024)return false;
    string out;
    out.reserve(s.size()-(enEnd-enStart)+rebuilt.size());
    out.append(s.data(),enStart);
    out.append(rebuilt);
    out.append(s.data()+enEnd,s.size()-enEnd);
    s.swap(out);
    return true;
}
inline bool dream(string& s){
    if(s.size()<64||s.compare(0,4,"FORM")||word(s,4)!=s.size()-8||s.compare(8,4,"GEN8")||
       uint8_t(s[17])<15||uint8_t(s[17])>17)return false;
    size_t code=0,end=0,strings=0,limit=0;
    for(size_t pos=8;pos<s.size();){
        size_t next=pos+8+word(s,pos+4);
        if(next>s.size())return false;
        if(!s.compare(pos,4,"CODE")){if(code)return false;code=pos+8;end=next;}
        if(!s.compare(pos,4,"STRG")){if(strings)return false;strings=pos+8;limit=next;}
        pos=next;
    }
    size_t count=word(s,code),found=0;
    if(!strings||!code||count>500000||code+4+4*count>end)return false;
    const string key="gml_Script__language";
    for(size_t i=0;i<count;i++){
        size_t entry=word(s,code+4+4*i);
        if(entry<code+4+4*count||entry+20>end)return false;
        size_t name=word(s,entry);
        if(name<strings+4||name+key.size()>=limit||s.compare(name,key.size(),key))continue;
        if(s[name+key.size()]||word(s,name-4)!=key.size())continue;
        int64_t at=int64_t(entry)+12+int32_t(word(s,entry+12));
        size_t len=word(s,entry+4);
        if(found||len<4||at<int64_t(code+4+4*count)||size_t(at)+len>entry||
           word(s,entry+16)||word(s,at)!=0x840f0000)return false;
        found=at;
    }
    if(!found)return false;
    s[found]=1;
    return true;
}
}
