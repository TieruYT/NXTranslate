#pragma once
#include "wonder.hpp"
#include "ips_profiles.hpp"

namespace language {
using std::string;
using batch::State;
inline const Profile* find(const string& id,const string& version=""){
    if(!version.empty())for(auto& p:profiles)if(id==p.id&&version==p.version)return &p;
    for(auto& p:profiles)if(id==p.id)return &p;
    return nullptr;
}
inline string live(const string& sd,const Profile& p){return wonder::root(sd)+"/NXTranslate-"+p.id;}
inline string box(const string& sd,const Profile& p){return sd+"/switch/NXTranslate/ips/"+p.id+"-"+p.version;}
inline string receipt(const Profile& p){return string("NX-IPS-1 ")+p.id+" "+p.version+"\n";}
inline bool valid(const File& f,const string& data){
    return data.size()==f.size&&batch::hash(data)==f.sha&&
        ((data.starts_with("IPS32")&&data.ends_with("EEOF"))||
         (data.starts_with("PATCH")&&data.ends_with("EOF")));
}
inline bool matches(const string& path,const File& f){
    struct stat st{};
    if(installer::info(path,st)||!S_ISREG(st.st_mode)||st.st_size!=f.size)return false;
    FILE* fp=fopen(path.c_str(),"rb");
    if(!fp)return false;
    string data(f.size,0);
    bool ok=fread(data.data(),1,f.size,fp)==f.size&&fgetc(fp)==EOF&&!ferror(fp);
    fclose(fp);
    return ok&&valid(f,data);
}
inline bool owned(const string& dir,const Profile& p){
    if(!installer::directory(dir)||!wonder::matches(dir+"/owner.nxt",receipt(p)))return false;
    for(auto& f:p.files)if(f.name&&!matches(dir+"/"+f.name,f))return false;
    return wonder::each(dir,[&](const string& name){
        for(auto& f:p.files)if(f.name&&name==f.name)return true;
        return name=="owner.nxt";
    });
}
// Profiles for different versions of one game share a live folder. After a game
// update the patch on SD still belongs to the old profile, which must undo it.
inline const Profile* resolve(const string& sd,const string& id,const string& version){
    for(auto& p:profiles)if(id==p.id&&owned(live(sd,p),p))return &p;
    return find(id,version);
}
inline State inspect(const string& sd,const Profile& p,const string& version){
    auto root=wonder::root(sd),dest=live(sd,p);
    for(auto& dir:{sd+"/atmosphere",root})
        if(!installer::missing(dir)&&!installer::directory(dir))return State::WonderConflict;
    if(!installer::missing(dest)){
        if(!owned(dest,p))return State::WonderConflict;
        return version==p.version?State::WonderManaged:State::WonderOld;
    }
    if(version!=p.version)return State::WonderVersion;
    if(installer::missing(root))return State::WonderPatch;
    unsigned seen=0;
    bool ok=wonder::each(root,[&](const string& folder){
        string dir=root+"/"+folder;
        if(!installer::directory(dir))return true;
        return wonder::each(dir,[&](const string& name){
            string upper=name;
            for(char& c:upper)c=std::toupper(static_cast<unsigned char>(c));
            if(!upper.ends_with(".IPS")||upper.size()<=4)return true;
            upper.resize(upper.size()-4);
            for(unsigned i=0;i<2;i++){
                auto& f=p.files[i];
                if(!f.name)continue;
                string build=f.name;
                build.resize(build.size()-4);
                for(char& c:build)c=std::toupper(static_cast<unsigned char>(c));
                if(!build.starts_with(upper)&&!upper.starts_with(build))continue;
                if((seen&(1u<<i))||!matches(dir+"/"+name,f))return false;
                seen|=1u<<i;
            }
            return true;
        });
    });
    if(!ok||(seen&&seen!=(p.files[1].name?3u:1u)))return State::WonderConflict;
    return seen?State::WonderDetected:State::WonderPatch;
}
template<class Fetch>
bool change(const string& sd,const Profile& p,const string& version,State expected,bool installed,Fetch fetch){
    bool undo=expected==State::WonderManaged||expected==State::WonderOld;
    if(!undo&&(!installed||expected!=State::WonderPatch))return false;
    if(!installer::initCrypto()||inspect(sd,p,version)!=expected)return false;
    for(auto dir:{sd+"/switch",sd+"/switch/NXTranslate",sd+"/switch/NXTranslate/ips"})
        if(!installer::mkdirSafe(dir))return false;
    string cache=box(sd,p),dest=live(sd,p);
    if(undo)return installer::missing(cache)&&owned(dest,p)&&rename(dest.c_str(),cache.c_str())==0;
    if(installer::missing(cache)){
        string data[2];
        for(unsigned i=0;i<2;i++){
            auto& f=p.files[i];
            if(f.name&&(!fetch(f,data[i])||!valid(f,data[i])))return false;
        }
        if(mkdir(cache.c_str(),0777))return false;
        bool ok=wonder::writeNew(cache+"/owner.nxt",receipt(p));
        for(unsigned i=0;i<2&&ok;i++)
            if(p.files[i].name)ok=wonder::writeNew(cache+"/"+p.files[i].name,data[i]);
        if(!ok){
            for(auto& f:p.files)if(f.name)unlink((cache+"/"+f.name).c_str());
            unlink((cache+"/owner.nxt").c_str());
            rmdir(cache.c_str());
            return false;
        }
    }
    return owned(cache,p)&&installer::mkdirSafe(sd+"/atmosphere")&&installer::mkdirSafe(wonder::root(sd))&&
        inspect(sd,p,version)==expected&&installer::missing(dest)&&rename(cache.c_str(),dest.c_str())==0;
}
}
