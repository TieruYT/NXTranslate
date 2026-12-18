#pragma once
#include "game_build.hpp"

namespace gamebuild {
inline bool matchesBuild(const string& filename,const string& build){
    if(!userips::fileOK(filename)||build.size()!=64)return false;
    string stem=filename.substr(0,filename.size()-4);
    for(char& c:stem)c=std::toupper(static_cast<unsigned char>(c));
    return build.starts_with(stem);
}
inline bool prepare(const string& sd,const string& id,const string& v,userips::Candidate& c){
    using batch::State;
    const auto& info=get(id);
    // Always retain undo for a managed file, even after an update or a read failure.
    if(c.load(sd,id,v)){
        if(c.state==State::ImportReady&&!info.build.empty()&&!matchesBuild(c.name,info.build))
            c.state=State::ImportConflict;
        return true;
    }
    if(!target(id)||!userips::versionOK(v)||info.patch.empty()||
       !userips::format(info.patch)||!userips::fileOK(info.build+".ips")||
       info.build.size()!=64||!installer::initCrypto())return false;
    c.id=id;c.version=v;c.name=info.build+".ips";c.data=info.patch;
    c.digest=batch::hash(c.data);
    c.key="user-"+v+"-"+batch::hash(c.name+":"+c.digest);
    auto state=language::inspect(sd,c.profile(),c.key);
    c.state=state==State::WonderPatch?State::ImportReady:
            state==State::WonderDetected?State::WonderDetected:State::ImportConflict;
    return true;
}
inline bool generated(const userips::Candidate& c){
    auto& info=get(c.id);
    return !info.patch.empty()&&c.name==info.build+".ips"&&c.data==info.patch;
}
inline bool apply(const string& sd,const userips::Candidate& shown,const Info& fresh,bool installed){
    userips::Candidate c;
    if(!installed||shown.state!=batch::State::ImportReady||!generated(shown)||
       fresh.build!=get(shown.id).build||fresh.patch!=shown.data||
       !prepare(sd,shown.id,shown.version,c)||c.state!=shown.state||c.key!=shown.key)return false;
    return language::change(sd,c.profile(),c.key,batch::State::WonderPatch,true,
        [&](const language::File&,string& data){data=c.data;return true;});
}
// Only a hint until confirmed against a local NSO. Sources in docs/IMPORT-IPS.md.
inline string expected(const string& id,const string& v){
    if(id==Doom&&v=="1.4")return "2847991952B3D7AB";
    if(id==Burnout&&v=="1.0.0")return "74570FA2709ED714";
    return {};
}
inline string localMain(const string& sd,const string& id,const string& v){
    return sd+"/switch/NXTranslate/exefs/"+id+"/"+v+"/main";
}
template<class Pump>
Info fromSD(const string& sd,const string& id,const string& v,bool deep,Info original,Pump pump){
    auto prefix=expected(id,v);
    if(prefix.empty()||!original.build.empty())return original;
    auto path=localMain(sd,id,v);
    struct stat st{};
    if(installer::info(path,st)||!S_ISREG(st.st_mode)||st.st_size<256||st.st_size>0x40000000){
        original.detail+=" main-missing expected="+prefix;
        return original;
    }
    FILE* fp=fopen(path.c_str(),"rb");
    if(!fp){original.detail+=" main-open";return original;}
    auto info=inspect(id,v,st.st_size,deep,[&](size_t off,char* out,size_t n){
        if(fseek(fp,long(off),SEEK_SET))return false;
        while(n){
            auto len=std::min<size_t>(n,1048576);
            if(!pump()||fread(out,1,len,fp)!=len)return false;
            n-=len;out+=len;
        }
        return true;
    });
    fclose(fp);
    if(!info.build.starts_with(prefix)){
        original.detail+=" main-mismatch expected="+prefix+" found="+info.build;
        return original;
    }
    info.detail+=" source=SD "+original.detail;
    return info;
}
#ifdef __SWITCH__
inline Info error(const char* stage,Result rc){
    char s[80];
    snprintf(s,sizeof s,"%s=0x%08X",stage,unsigned(rc));
    return {"",s,{}};
}
struct Loader {
    Result rc=fsldrInitialize();
    ~Loader(){if(R_SUCCEEDED(rc))fsldrExit();}
    Info scan(uint64_t tid,const string& id,const string& version,bool deep,bool& cancel){
        auto result=direct(tid,id,version,deep,cancel);
        if(cancel||!target(id))return result;
        return fromSD("sdmc:",id,version,deep,result,[&](){
            if(!proceed())cancel=true;
            return !cancel;
        });
    }
    Info direct(uint64_t tid,const string& id,const string& version,bool deep,bool& cancel){
        if(R_FAILED(rc))return error("fsp-ldr",rc);
        if(hosversionBefore(20,0,0))return error("needs-hos20",0);
        // Prefer the installed update. Never substitute a base executable if it fails.
        NcmStorageId store=NcmStorageId_None;
        bool patch=false;
        u32 latest=0;
        for(int pos=0;pos<4096;){
            NsApplicationContentMetaStatus entries[16]{};
            s32 n=0;
            Result r=nsListApplicationContentMetaStatus(tid,pos,entries,16,&n);
            if(R_FAILED(r)||n<0||n>16)return error("ns-meta",r);
            for(int i=0;i<n;++i){
                auto& e=entries[i];
                bool update=e.meta_type==NcmContentMetaType_Patch;
                if(!update&&e.meta_type!=NcmContentMetaType_Application)continue;
                if(e.storageID!=NcmStorageId_GameCard&&e.storageID!=NcmStorageId_SdCard&&
                   e.storageID!=NcmStorageId_BuiltInUser)continue;
                if(store==NcmStorageId_None||(update&&!patch)||(update==patch&&e.version>latest)){
                    store=NcmStorageId(e.storageID);patch=update;latest=e.version;
                }
            }
            pos+=n;
            if(n<16)break;
            if(pos==4096)return error("meta-limit",0);
        }
        if(store==NcmStorageId_None)return error("no-storage",0);
        FsFileSystem fs{};
        FsCodeInfo signature{};
        Result r=fsldrOpenCodeFileSystem(&signature,tid,store,"",FsContentAttributes_None,&fs);
        string meta=" storage="+std::to_string(int(store))+" revision="+std::to_string(latest);
        if(R_FAILED(r)){
            Info out=error("code-fs",r);out.detail+=meta;return out;
        }
        FsFile file{};
        r=fsFsOpenFile(&fs,"/main",FsOpenMode_Read,&file);
        if(R_FAILED(r)){fsFsClose(&fs);return error("open-main",r);}
        s64 size=0;
        r=fsFileGetSize(&file,&size);
        Info out;
        if(R_FAILED(r)||size<0)out=error("main-size",r);
        else out=inspect(id,version,size,deep,[&](size_t offset,char* data,size_t n){
            for(size_t done=0;done<n;){
                if(n>256&&!proceed()){cancel=true;return false;}
                u64 got=0;
                size_t block=std::min<size_t>(n-done,1024*1024);
                r=fsFileRead(&file,offset+done,data+done,block,FsReadOption_None,&got);
                if(R_FAILED(r)||got!=block)return false;
                done+=block;
            }
            return true;
        });
        fsFileClose(&file);
        fsFsClose(&fs);
        if(R_FAILED(r))out.detail=error("read-main",r).detail;
        if(cancel)out.detail="cancelled";
        out.detail+=meta;
        return out;
    }
};
inline bool fullMode(){
    auto t=appletGetAppletType();
    return t==AppletType_Application||t==AppletType_SystemApplication;
}
inline void collect(){
    scans.clear();
    if(hosversionBefore(20,0,0)){
        for(auto& g:games)scans[hexid(g.id)].detail="needs-hos20";
        return;
    }
    Loader loader;
    bool stop=false;
    for(size_t i=0;i<games.size();i++){
        auto& g=games[i];
        auto id=hexid(g.id);
        if(!installer::idValid(id))continue;
        if(R_FAILED(loader.rc)&&!target(id)){scans[id]=error("fsp-ldr",loader.rc);continue;}
        if(!proceed())stop=true;
        if(quit)return;
        if(stop){scans[id].detail="skipped";continue;}
        if(i%5==0||target(id))fetch(g,false);
        if(i%5==0||target(id))
            status(tr("Sprawdzam Build ID","Checking Build IDs"),to_string(i+1)+" / "+to_string(games.size())+"   "+g.name,
                target(id)?tr("Analiza języka • B pomija","Language analysis • B skips"):tr("B   Pomiń","B   Skip"),int(100*i/games.size()));
        scans[id]=loader.scan(g.id,id,g.version,fullMode()&&target(id),stop);
    }
}
#endif
}
