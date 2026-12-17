#pragma once
#include "batch.hpp"

// Original IPS32 files by masagrator, supplied unchanged.
// https://grajpopolsku.pl/forum/viewtopic.php?t=4656#p46660
namespace wonder {
using std::string;
using batch::State;
constexpr uint64_t Title=0x010015100B514000ULL;
struct Patch {
    const char* version;
    const char* filename;
    const char* digest;
    unsigned char data[23];
};
constexpr Patch patches[]={
    {"1.1.0","CDD6A04E8603C221AAF2A7060550B3581B96EF38000000000000000000000000.ips",
     "a6b621c401e741ea2f64d3aee2b3949cb21f6b4a3dcb27d0319489ced063c82a",
     {73,80,83,51,50,2,18,200,224,0,8,0,142,141,82,192,3,95,214,69,69,79,70}},
    {"1.2.0","FF773E90972D544EB79406EAA65396D53C43EFB9000000000000000000000000.ips",
     "64770bba10ae619d819f09ca1e1869e188b59b1b729a02bf6e23e5c2dc480dbc",
     {73,80,83,51,50,2,19,76,0,0,8,0,142,141,82,192,3,95,214,69,69,79,70}},
};
inline const Patch* select(const string& version){
    if(version=="1.1.0")return &patches[0];
    if(version=="1.2.0"||version=="1.2.1")return &patches[1];
    return nullptr;
}
inline string payload(const Patch& p){
    return string(reinterpret_cast<const char*>(p.data),sizeof(p.data));
}
inline string root(const string& sd){return sd+"/atmosphere/exefs_patches";}
inline string live(const string& sd){return root(sd)+"/NXTranslate-WonderPL";}
inline string inbox(const string& sd,const Patch& p){
    return sd+"/switch/NXTranslate/ips/Wonder-"+p.version;
}
inline string receipt(const Patch& p){return string("NX-WONDER-1 ")+p.digest+"\n";}
inline bool matches(const string& file,const string& data){
    struct stat st{};
    if(installer::info(file,st)||!S_ISREG(st.st_mode)||uint64_t(st.st_size)!=data.size())return false;
    FILE* f=fopen(file.c_str(),"rb");
    if(!f)return false;
    string raw(data.size(),0);
    bool ok=fread(raw.data(),1,raw.size(),f)==raw.size()&&fgetc(f)==EOF&&!ferror(f);
    fclose(f);
    return ok&&raw==data;
}
template<class Visit>
bool each(const string& path,Visit visit){
    DIR* dir=opendir(path.c_str());
    if(!dir)return false;
    bool ok=true;
    while(ok){
        errno=0;
        auto e=readdir(dir);
        if(!e){ok=!errno||errno==ENOENT;break;}
        string name=e->d_name;
        if(name!="."&&name!="..")ok=visit(name);
    }
    closedir(dir);
    return ok;
}
inline bool owned(const string& dir,const Patch& p){
    return installer::directory(dir)&&matches(dir+"/owner.nxt",receipt(p))&&
        matches(dir+"/"+p.filename,payload(p))&&each(dir,[&](const string& name){
            return name=="owner.nxt"||name==p.filename;
        });
}
inline const Patch* active(const string& sd){
    for(auto& p:patches)if(owned(live(sd),p))return &p;
    return nullptr;
}
inline State inspect(const string& sd,const string& version){
    const auto* p=select(version);
    if(!installer::missing(sd+"/atmosphere")&&!installer::directory(sd+"/atmosphere"))return State::WonderConflict;
    if(!installer::missing(root(sd))&&!installer::directory(root(sd)))return State::WonderConflict;
    if(!installer::missing(live(sd))){
        auto old=active(sd);
        if(!old)return State::WonderConflict;
        return old==p?State::WonderManaged:State::WonderOld;
    }
    if(!p)return State::WonderVersion;
    if(installer::missing(root(sd)))return State::WonderPatch;
    bool manual=false;
    bool safe=each(root(sd),[&](const string& name){
        string dir=root(sd)+"/"+name;
        if(!installer::directory(dir))return true;
        string file=dir+"/"+p->filename;
        if(installer::missing(file))return true;
        if(!matches(file,payload(*p)))return false;
        manual=true;
        return true;
    });
    if(!safe)return State::WonderConflict;
    return manual?State::WonderDetected:State::WonderPatch;
}
inline bool writeNew(const string& file,const string& data){
    if(!installer::missing(file))return false;
    FILE* f=fopen(file.c_str(),"wbx");
    if(!f)return false;
    bool ok=fwrite(data.data(),1,data.size(),f)==data.size();
    return !fclose(f)&&ok&&matches(file,data);
}
inline bool change(const string& sd,const string& version,State expected,bool installed){
    bool undo=expected==State::WonderManaged||expected==State::WonderOld;
    if(!undo&&(!installed||expected!=State::WonderPatch))return false;
    if(inspect(sd,version)!=expected||!installer::initCrypto())return false;
    auto p=undo?active(sd):select(version);
    if(!p||batch::hash(payload(*p))!=p->digest)return false;
    for(auto dir:{sd+"/switch",sd+"/switch/NXTranslate",sd+"/switch/NXTranslate/ips"})
        if(!installer::mkdirSafe(dir))return false;
    auto box=inbox(sd,*p),dest=live(sd);
    if(undo){
        return installer::missing(box)&&owned(dest,*p)&&rename(dest.c_str(),box.c_str())==0;
    }
    if(!installer::mkdirSafe(sd+"/atmosphere")||!installer::mkdirSafe(root(sd)))return false;
    if(installer::missing(box)){
        if(mkdir(box.c_str(),0777))return false;
        if(!writeNew(box+"/owner.nxt",receipt(*p))||!writeNew(box+"/"+p->filename,payload(*p))){
            unlink((box+"/"+p->filename).c_str());
            unlink((box+"/owner.nxt").c_str());
            rmdir(box.c_str());
            return false;
        }
    }
    return owned(box,*p)&&inspect(sd,version)==expected&&installer::missing(dest)&&
        rename(box.c_str(),dest.c_str())==0;
}
}
