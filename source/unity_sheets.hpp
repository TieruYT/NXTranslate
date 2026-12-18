#pragma once
#include "probe_report.hpp"
#include "unity_tsv.hpp"

namespace localpl {
inline constexpr char sharedPath[]="Data/sharedassets0.assets";
inline constexpr char resourcePath[]="Data/resources.assets";
inline constexpr char ocId[]="01006FD0080B2000";
inline bool verifiedUnity(View id,View version){return id==ocId&&version=="1.0.19";}
inline bool unityProfile(const Profile& p){
    return p.kind==Kind::Probe||p.kind==Kind::Header||p.kind==Kind::Columns||
           p.kind==Kind::Pairs||p.kind==Kind::Metadata||p.kind==Kind::Oddworld;
}

// Unity SerializedFile v17-22. Only class 49 (TextAsset) with bounded TSV scripts.
// Validate every object before committing any edits to the in-memory copy.
inline bool unitySheets(string& data,string* trace,bool strict){
    View s=data;
    auto be=[&](size_t i){return __builtin_bswap32(word(s,i));};
    auto version=be(8);
    bool extended=version==22;
    size_t pos=extended?48:20,base=be(extended?36:12),end=pos+be(extended?20:0);
    size_t record=extended?24:20;
    unsigned texts=0,tables=0,localized=0,eligible=0,wide=0;
    bool baseChanged=false;
    string sample,issue,firstHeader;
    auto fail=[&](const char* reason){
        if(trace)*trace=string("sheets.")+reason+" pos="+std::to_string(pos)+
            " text_assets="+std::to_string(texts)+" localized="+std::to_string(localized)+
            " eligible="+std::to_string(eligible)+" wide="+std::to_string(wide)+
            " tables="+std::to_string(tables)+" base_changed="+std::to_string(baseChanged)+sample+(eligible?"":firstHeader);
        if(trace)detail(trace,"unity_format="+std::to_string(version));
        return false;
    };
    if(s.size()<64||version<17||version>22||s[16]||
       (extended?(be(24)||be(28)!=s.size()||be(32)):be(4)!=s.size())||
       end>base||base>=s.size())return fail("header");
    auto skip=[&](uint64_t n){
        if(pos>end||n>end-pos)return false;
        pos+=n;
        return true;
    };
    auto zero=s.substr(pos,64).find('\0');
    if(zero==View::npos||!skip(zero+10))return fail("version");
    unsigned tree=static_cast<unsigned char>(s[pos-5]),count=word(s,pos-4);
    if(tree>1||count>65536)return fail("types");
    std::vector<uint32_t> classes;
    for(unsigned i=0;i<count;i++){
        auto id=word(s,pos);
        classes.push_back(id);
        if(!skip(id==114?39:23))return fail("type");
        if(tree){
            if(!skip(8ull+(version>=19?32ull:24ull)*word(s,pos)+word(s,pos+4))||
               (version>=21&&!skip(4ull+4ull*word(s,pos))))return fail("tree");
        }
    }
    unsigned objects=word(s,pos);
    if(!skip(4)||objects>500000||objects>(end-pos)/record)return fail("objects");
    std::vector<std::pair<size_t,size_t>> ranges;
    std::vector<std::pair<size_t,string>> edits;
    size_t processed=0;
    for(unsigned i=0;i<objects;i++){
        if(!skip((4-pos%4)%4)||!skip(record))return fail("index");
        size_t at=base+word(s,pos-record+8),len=word(s,pos-8),type=word(s,pos-4);
        if(type>=count||(extended&&word(s,pos-12))||at>s.size()||len>s.size()-at)return fail("bounds");
        if(len)ranges.emplace_back(at,at+len);
        if(classes[type]!=49)continue;
        ++texts;
        size_t off=4+((size_t(word(s,at))+3)&~size_t(3));
        if(off+4>len)return fail("name");
        size_t n=word(s,at+off);
        off+=4;
        if(n>len-off)return fail("script");
        View script=s.substr(at+off,n);
        View name=s.substr(at+4,word(s,at));
        unitytsv::Tsv t(script);
        wide+=t.stride==2;
        if(firstHeader.empty()){
            string header(s.substr(at+off,std::min<size_t>(n,32768)));
            unitytsv::Tsv peek(header);
            string tmp;
            peek.patch(tmp);
            firstHeader=" first_sample"+peek.stats();
        }
        // For other games accept only explicit names of language tables.
        // Never infer column numbers from the game's language enum.
        string normalized;
        if(!strict&&name.size()<=100){
            normalized=string(name);
            for(char& c:normalized)if(c>='A'&&c<='Z')c+='a'-'A';
            if(normalized.ends_with(".txt")||normalized.ends_with(".tsv"))normalized.resize(normalized.size()-4);
        }
        bool generic=normalized=="localization"||normalized=="localisation"||
            normalized=="languages"||normalized=="translations"||normalized=="localization - shared"||
            normalized=="localisation - shared"||normalized=="localization - nx"||normalized=="localisation - nx";
        if(!generic&&!name.starts_with("Localization")&&!name.starts_with("Localisation"))continue;
        ++localized;
        bool shared=name.ends_with(" - Shared"),nx=name.ends_with(" - NX");
        bool baseTable=generic||name=="Localization - Shared"||name=="Localisation - Shared"||
                       name=="Localization"||name=="Localisation";
        if(!shared&&!nx&&!baseTable)continue;
        ++eligible;
        processed+=n;
        if(processed>s.size()||n>16*1024*1024||len-off-n>3)return fail("size");
        string copy;
        bool ok=t.patch(copy);
        if((!ok&&issue.empty())||(baseTable&&sample.empty())){
            sample+=string(" sheet=")+(baseTable?"base":nx?"nx":"shared")+t.stats();
            if(sample.size()>1200)sample.resize(1200);
        }
        // Preserve the older comma/semicolon/pipe resources format only
        // inside a validated TextAsset and only with a full EN/PL header.
        if(!strict&&!ok&&t.width==1&&t.stride==1&&
           std::count(script.begin(),script.end(),'\n')>=2){
            copy.assign(script);
            ok=table(copy,true);
            if(ok&&copy!=script)t.changes=1;
        }
        if(!ok){
            if(issue.empty())issue=t.row?"rows":"header_languages";
            continue;
        }
        ++tables;
        if(t.changes){
            if(baseTable)baseChanged=true;
            edits.emplace_back(at+off,std::move(copy));
        }
    }
    if(!issue.empty())return fail(issue.c_str());
    if(!baseChanged)return fail("no_changes");
    std::sort(ranges.begin(),ranges.end());
    for(size_t i=1;i<ranges.size();i++)
        if(ranges[i].first<ranges[i-1].second)return fail("overlap");
    for(auto& [at,copy]:edits)data.replace(at,copy.size(),copy);
    return true;
}
}
