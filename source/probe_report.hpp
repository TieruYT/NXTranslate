#pragma once
#include "local_metadata.hpp"
#include <dirent.h>
#include <sys/stat.h>
namespace localpl {
inline void detail(string* dst,const string& field){
    if(dst&&dst->size()<3600)*dst+=" "+field;
}
inline void describeUnity(View s,string* dst){
    if(!dst)return;
    auto ver=__builtin_bswap32(word(s,8));
    detail(dst,"unity_format="+std::to_string(ver));
    for(auto marker:{"Localization","Localisation","English","Polish","Polski","I2Languages","LanguageSource","SmartLocalization"}){
        if(s.find(marker)!=View::npos)detail(dst,string("marker=")+marker);
    }
    for(auto name:{"Localization","localization","Localization.txt","localization.txt"}){
        auto tag=aligned(name);
        auto p=s.find(tag);
        if(p==View::npos)continue;
        size_t at=p+tag.size()+4,n=word(s,at-4);
        detail(dst,string("tag=")+name+" size="+std::to_string(n)+" duplicate="+
            std::to_string(s.find(tag,p+1)!=View::npos));
        if(at>s.size()||n>s.size()-at)continue;
        auto sample=s.substr(at,n);
        auto header=sample.substr(0,std::min<size_t>(sample.find('\n'),8192));
        detail(dst,"header_en="+std::to_string(header.find("English")!=View::npos||header.find("ENGLISH")!=View::npos)+
            " header_pl="+std::to_string(header.find("Polish")!=View::npos||header.find("POLISH")!=View::npos)+
            " commas="+std::to_string(std::count(header.begin(),header.end(),','))+
            " tabs="+std::to_string(std::count(header.begin(),header.end(),'\t'))+
            " semicolons="+std::to_string(std::count(header.begin(),header.end(),';')));
    }
}
// Only names of likely language containers in the game's read-only mount.
inline string layout(const string& game){
    string out;
    for(string path:{"Data/Managed/Metadata/global-metadata.dat","Managed/Metadata/global-metadata.dat",
                     "resources.assets","Data/resources.assets","Data/globalgamemanagers.assets"}){
        struct stat st{};
        if(!stat((game+"/"+path).c_str(),&st))detail(&out,path+"="+std::to_string(st.st_size));
    }
    for(string dir:{"","Data","Data/StreamingAssets","Data/StreamingAssets/AssetBundles","Data/StreamingAssets/aa/Switch"}){
        DIR* d=opendir((game+"/"+dir).c_str());
        if(!d)continue;
        unsigned n=0,hits=0;
        while(n<512){
            auto e=readdir(d);
            if(!e)break;
            string name=e->d_name;
            if(name=="."||name=="..")continue;
            ++n;
            if(dir=="Data"&&name.ends_with(".assets")&&name.size()<80&&
               name.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_-.")==string::npos){
                struct stat st{};
                if(!stat((game+"/"+dir+"/"+name).c_str(),&st))detail(&out,name+"="+std::to_string(st.st_size));
            }
            for(char& c:name)c=std::tolower(static_cast<unsigned char>(c));
            if(hits>=8||name.size()>80||name.find_first_not_of("abcdefghijklmnopqrstuvwxyz0123456789_-. ")!=string::npos)continue;
            if(name.find("local")!=string::npos||name.find("lang")!=string::npos||name.find("polish")!=string::npos||
               name.find("translat")!=string::npos||name.find("i2")!=string::npos){
                detail(&out,"candidate="+dir+"/"+name);++hits;
            }
        }
        closedir(d);
        detail(&out,"dir="+dir+"/ entries="+std::to_string(n));
    }
    return out;
}
}
