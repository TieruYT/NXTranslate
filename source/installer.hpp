#pragma once
#include <algorithm>
#include <cerrno>
#include <cstdint>
#include <cstdio>
#include <cctype>
#include <dirent.h>
#include <map>
#include <set>
#include <string>
#include <vector>
#include <sys/stat.h>
#include <unistd.h>
#include <sodium.h>
#ifdef __SWITCH__
#include <switch/kernel/random.h>
#endif

namespace installer {
using std::string;
inline bool initCrypto(){
#ifdef __SWITCH__
    static bool configured=false;
    if(!configured){
        static const randombytes_implementation nxRng={
            []()->const char*{return "libnx";},
            []()->uint32_t{uint32_t v=0;randomGet(&v,sizeof(v));return v;},
            nullptr,
            nullptr,
            [](void* buf,size_t size){randomGet(buf,size);},
            nullptr
        };
        if(randombytes_set_implementation(&nxRng)!=0)return false;
        configured=true;
    }
#endif
    return sodium_init()>=0;
}
constexpr uint64_t MaxFile=512ULL*1024*1024, MaxTotal=2*MaxFile;
struct File { string digest; uint64_t bytes; };
struct Package {
    string title, author, release, versions, language, source, zip;
    std::map<string,File> files;
    uint64_t bytes=0;
};
inline int info(const string& path,struct stat& st){
#ifdef __SWITCH__
    return stat(path.c_str(),&st);
#else
    return lstat(path.c_str(),&st);
#endif
}
inline bool missing(const string& path){
    struct stat st{};
    return info(path,st)!=0 && errno==ENOENT;
}
inline bool directory(const string& path){
    struct stat st{};
    return !info(path,st)&&S_ISDIR(st.st_mode);
}
inline bool entries(const string& path,std::vector<string>& names){
    names.clear();
    if(!directory(path))return false;
    DIR* d=opendir(path.c_str());
    if(!d)return false;
    bool ok=true;
    while(true){
        errno=0;
        auto* e=readdir(d);
        if(!e){if(errno&&errno!=ENOENT)ok=false;break;}
        string leaf=e->d_name;
        if(leaf!="."&&leaf!="..")names.push_back(leaf);
    }
    closedir(d);
    return ok;
}
// Atmosphere rebuilds this file on its own. It often outlives a removed mod.
inline bool cacheFile(const string& path,const string& leaf,int depth){
    struct stat st{};
    return !depth&&leaf=="romfs_metadata.bin"&&!info(path+"/"+leaf,st)&&S_ISREG(st.st_mode);
}
// Only empty folders and that cache, so there is no mod to lose.
inline bool vacant(const string& path,int depth=0){
    std::vector<string> names;
    if(depth>8||!entries(path,names))return false;
    for(const auto& leaf:names)
        if(!cacheFile(path,leaf,depth)&&!vacant(path+"/"+leaf,depth+1))return false;
    return true;
}
inline bool available(const string& path){
    return missing(path)||vacant(path);
}
// Makes room for a package. rmdir refuses folders that still hold anything.
inline bool clearVacant(const string& path,int depth=0){
    std::vector<string> names;
    if((!depth&&!vacant(path))||!entries(path,names))return false;
    for(const auto& leaf:names){
        const string full=path+"/"+leaf;
        if(cacheFile(path,leaf,depth)?unlink(full.c_str())!=0:!clearVacant(full,depth+1))return false;
    }
    return rmdir(path.c_str())==0;
}
// Names shown to the user when a game folder is taken. Read only.
inline string listing(const string& path,size_t max){
    std::vector<string> names;
    entries(path,names);
    std::sort(names.begin(),names.end());
    string out;
    size_t shown=0,more=0;
    for(auto leaf:names){
        const string full=path+"/"+leaf;
        if(cacheFile(path,leaf,0)||vacant(full,1))continue;
        if(shown==max){++more;continue;}
        for(char& c:leaf)if(static_cast<unsigned char>(c)<32||c==127)c='?';
        out+=(shown++?", ":"")+leaf+(directory(full)?"/":"");
    }
    return more?out+" +"+std::to_string(more):out;
}
inline bool mkdirSafe(const string& path){
    return directory(path)||(missing(path)&&mkdir(path.c_str(),0777)==0);
}
inline bool idValid(const string& id){
    return id.size()==16&&id.starts_with("0100")&&id.ends_with("000")&&id>="0100000000010000"&&
           id.find_first_not_of("0123456789ABCDEF")==string::npos;
}
inline bool hashValid(const string& value){
    return value.size()==64 && value.find_first_not_of("0123456789abcdef")==string::npos;
}
inline bool number(const string& s,uint64_t& n){
    if(s.empty()||s.size()>10||s.find_first_not_of("0123456789")!=string::npos)return false;
    n=0;
    for(char c:s)n=n*10+c-'0';
    return true;
}
inline bool asset(string rel,const string& title=""){
    if(title=="010079901C898000"&&(
        rel=="1/PIX/TBC_EN_HD.DDS"||
        rel=="1/PIX/VERSE_EN_HD.DDS"||
        rel=="1/TEX/FONT0.DDS"||
        rel=="1/TEX/FONT0_OG.DDS"||
        rel=="1/TEX/FONT1.DDS"||
        rel=="2/PIX/THEEND_EN_HD.DDS"||
        rel=="2/TEX/FONT0.DDS"||
        rel=="2/TEX/FONT0_OG.DDS"))return true;
    if(title=="0100217023F6C000"&&(rel=="game.win"||rel=="translations.ini"))return true;
    if(title=="0100066004D68000"&&rel=="Data/StreamingAssets/AssetBundles/data")return true;
    if(title=="01001B700BA7C000"&&rel=="Data/StreamingAssets/Switch/bundle142")return true;
    if(title=="0100D0D00516A000"&&rel=="Data/StreamingAssets/AssetBundles/localization")return true;
    if(title=="0100DCA0064A6000"&&rel=="init.patch")return true;
    // Restrict the extra font formats to the reviewed Pokémon paths.
    if(title=="01001F5010DFA000"&&(rel=="bin/archive/appli/battle_menu_eng.gfpak"||
       rel=="bin/archive/appli/resident_hud_arc01_eng.gfpak"))return true;
    if(title=="0100A3D008C5C000"||title=="01008F6008C5E000"){
        if(rel=="arc/data.trpfd"||rel=="appli/font/bin/FOT-RodinNTLGPro-B.bfotf"||
           rel=="appli/font/bin/FOT-RodinNTLGPro-DB.bfotf"||rel=="appli/font/bin/FOT-UDKakugoC80Pro-B.bfotf"||
           rel=="appli/font/bin/FOT-UDKakugoC80Pro-DB.bfotf")return true;
    }
    const bool galar=title=="0100ABF008968000"||title=="01008DB008C2C000";
    if(galar&&(rel=="bin/font/font_data.prmb"||rel=="bin/font/or_font.BFOTF"))return true;
    if((galar||title=="01001F5010DFA000"||title=="010003F003A34000"||title=="0100187003A36000")&&
       (rel=="bin/font/FOT-RodinNTLGPro-DB.BFOTF"||rel=="bin/font/FOT-UDKakugoC80Pro-DB.BFOTF"))return true;
    static const std::set<string> types={"msbt","msbp","sarc","szs","bea","dict","data","dat","bin",
        "txt","json","csv","xml","locres","po","mo","srt","vtt","pack","zs","zstd","otf","ttf",
        "bffnt","bfnt","bfres","bntx","arc","pak","ucas","utoc","bundle","bytes","assets","resource","ress",
        "tsv","yc","zst","xtx","tbl","fnt","sblarc","sbfarc","srsizetable","brfnt","pkz","unity3d"};
    if(rel.empty()||rel.size()>620||rel.front()=='.'||rel.front()=='/'||rel.find("/.")!=string::npos||
       rel.find("//")!=string::npos||rel.find_first_of("\\:*?\"<>|")!=string::npos||
       std::count(rel.begin(),rel.end(),'/')>35)return false;
    for(unsigned char c:rel)if(c<32||c==127)return false;
    auto dot=rel.rfind('.');
    if(dot==string::npos)return false;
    auto ext=rel.substr(dot+1);
    for(char& c:ext)c=std::tolower(static_cast<unsigned char>(c));
    // Additional RomFS assets only for the reviewed Switch editions.
    if(title=="010038B015560000"&&rel.starts_with("resources/release/master/nxd/")&&
       (ext=="nxd"||(ext=="pzd"&&rel.starts_with("resources/release/master/nxd/text/"))))return true;
    if(title=="010076F0049A2000"&&
       ((ext=="idd"&&(rel.starts_with("id/jp/")||rel.starts_with("id/us/")))||
        (ext=="mes"&&(rel.starts_with("mess/jp/")||rel.starts_with("mess/us/")))))return true;
    if(title=="01007960049A0000"&&rel=="data005.cpk")return true;
    // Reviewed @masagrator Switch RomFS packages (extensions restricted per Title ID).
    if((title=="010000400F582000"||title=="01001A0011798000"||title=="01003E3014AFE000"||
        title=="010064400B138000"||title=="01006B4018ECA000"||title=="010087800DCEA000"||
        title=="010099900CAB2000")&&ext=="cfg")return true;
    if(title=="01000A10041EA000"&&(ext=="ini"||ext=="swf"))return true;
    if(title=="0100366013DA8000"&&ext=="loc")return true;
    if(title=="01003CC00D0BE000"&&(ext=="lang"||ext=="png"))return true;
    if((title=="010043600B6A6000"||title=="010095300B6A4000")&&ext=="oaf")return true;
    if(title=="010064E00A932000"&&ext=="fbq")return true;
    if(title=="01008B900DC0A000"&&(ext=="ddsz"||ext=="fi"||ext=="fl"||ext=="fs"||ext=="png"||ext=="tex"))return true;
    if(title=="010092A00D43C000"&&ext=="gro")return true;
    if((title=="01009D200952E000"||title=="0100CAB006F54000")&&ext=="zip")return true;
    if(title=="0100ADA00AD2E000"&&ext=="png")return true;
    if(title=="0100B8E016F76000"&&(ext=="cpk"||ext=="dtt"))return true;
    if(title=="0100BE500BEA2000"&&ext=="xml_bin")return true;
    if(title=="0100D560102C8000"&&ext=="int")return true;
    if(title=="0100DC0012E48000"&&ext=="trns")return true;
    if(title=="0100EB100AB42000"&&(ext=="fst"||ext=="vbf"))return true;
    return types.count(ext);
}
inline bool supports(const Package& p,const string& version){
    // A missing PL target requires a separate trial. Preserve the existing
    // manual Inbox workflow for non-PL packages outside the PL catalog.
    if(p.versions=="-")return p.language!="pl";
    return !version.empty()&&version.find(',')==string::npos&&
        (","+p.versions+",").find(","+version+",")!=string::npos;
}
inline bool readManifest(const string& folder,string& data){
    const string file=folder+"/nxt.txt";
    struct stat st{};
    if(!directory(folder)||info(file,st)||!S_ISREG(st.st_mode)||
       st.st_size<1||st.st_size>3*1024*1024)return false;
    FILE* f=fopen(file.c_str(),"rb");
    if(!f)return false;
    data.assign(size_t(st.st_size),'\0');
    bool ok=fread(data.data(),1,data.size(),f)==data.size();
    fclose(f);
    return ok;
}
inline bool parseManifest(const string& data,const string& id,Package& p){
    if(!idValid(id)||data.empty()||data.size()>3*1024*1024||data.find('\0')!=string::npos)return false;
    size_t cursor=0;
    auto line=[&]()->string{
        auto end=data.find('\n',cursor);
        if(end==string::npos||end-cursor>2048)return {};
        string s=data.substr(cursor,end-cursor);
        cursor=end+1;
        return s;
    };
    if(line()!="NXT-ROMFS-1"||line()!=id)return false;
    p={};
    p.title=id;p.author=line();p.release=line();p.versions=line();p.language=line();p.source=line();p.zip=line();
    for(auto field:{p.author,p.release,p.versions,p.language,p.source}){
        if(field.empty())return false;
        for(unsigned char c:field)if(c<32||c==127)return false;
    }
    uint64_t count=0,total=0;
    if(!hashValid(p.zip)||!number(line(),count)||!count||count>4096||
       !number(line(),p.bytes)||!p.bytes||p.bytes>MaxTotal)return false;
    for(size_t i=0;i<count;++i){
        auto s=line();
        auto a=s.find('\t'),b=s.rfind('\t');
        if(a!=64||b<=a)return false;
        auto name=s.substr(b+1),digest=s.substr(0,a);
        uint64_t bytes;
        if(!hashValid(digest)||!number(s.substr(a+1,b-a-1),bytes)||bytes>MaxFile||!asset(name,id)||
           !p.files.emplace(name,File{digest,bytes}).second)return false;
        total+=bytes;
    }
    return cursor==data.size()&&total==p.bytes;
}

inline bool parse(const string& folder,const string& id,Package& p){
    string data;
    return idValid(id)&&readManifest(folder,data)&&parseManifest(data,id,p);
}

template<class Report>
bool checkFile(const string& path,const File& expected,uint64_t& bytes,
               std::vector<unsigned char>& buffer,Report& progress){
    bool ok=true;
    FILE* f=fopen(path.c_str(),"rb");
    if(!f)return false;
    crypto_hash_sha256_state h;
    crypto_hash_sha256_init(&h);
    uint64_t n=0;
    while(auto got=fread(buffer.data(),1,buffer.size(),f)){
        n+=got;bytes+=got;
        if(n>expected.bytes||!progress(bytes)){ok=false;break;}
        crypto_hash_sha256_update(&h,buffer.data(),got);
    }
    if(ferror(f))ok=false;
    fclose(f);
    if(!ok||n!=expected.bytes)return false;
    unsigned char hash[32];char hex[65];
    crypto_hash_sha256_final(&h,hash);
    if(expected.digest!=sodium_bin2hex(hex,sizeof(hex),hash,sizeof(hash)))return false;
    return true;
}

// Read only. Extra mods may coexist with a translation. Never adopt the
// directory or reuse this less restrictive check to authorize moves/deletion.
template<class Report>
bool externalMatch(const string& sd,const string& id,const string& manifest,Report progress){
    Package p;
    if(!initCrypto()||!parseManifest(manifest,id,p)||p.language!="pl")return false;
    string folder=sd+"/atmosphere/contents/"+id;
    if(!directory(folder)||!missing(folder+"/nxt.txt"))return false;
    uint64_t bytes=0;
    std::vector<unsigned char> buffer(65536);
    for(const auto& [rel,file]:p.files){
        if(!progress(bytes))return false;
        string path=folder+"/romfs/"+rel;
        // The original Tieru ZIP puts the MIT notice outside the title tree.
        // Only relax read-only recognition, never installation or removal.
        if(id=="010079901C898000"&&rel=="Nosgothica-LICENSE.txt"&&missing(path)&&
           file.digest=="7e8a3bfa35469f8032cc318348a7d61445c66d5e015263ee4a1b6becab0a964f"){
            bytes+=file.bytes;
            continue;
        }
        struct stat st{};
        if(info(path,st)||!S_ISREG(st.st_mode)||uint64_t(st.st_size)!=file.bytes||
           !checkFile(path,file,bytes,buffer,progress))return false;
    }
    return bytes==p.bytes;
}

// Verify the actual tree, including unexpected files outside romfs.
// A move is allowed only after the entire directory matches the manifest.
template<class Report>
bool verify(const string& folder,const Package& p,Report progress,bool allowCache=false){
    if(!initCrypto())return false;
    std::vector<string> todo={""};
    uint64_t bytes=0;
    size_t files=0,visited=0;
    bool marker=false;
    std::vector<unsigned char> buffer(65536);
    while(!todo.empty()){
        auto dir=todo.back();todo.pop_back();
        string root=dir.empty()?folder:folder+"/"+dir;
        if(!directory(root)||!progress(bytes))return false;
        DIR* d=opendir(root.c_str());
        if(!d)return false;
        std::vector<string> leaves;
        bool ok=true;
        while(true){
            errno=0;
            auto* entry=readdir(d);
            if(!entry){if(errno&&errno!=ENOENT)ok=false;break;}
            string leaf=entry->d_name;
            if(leaf=="."||leaf=="..")continue;
            if(++visited>20000||leaf.empty()||leaf.front()=='.'||leaf.find_first_of("\\/:")!=string::npos){
                ok=false;break;
            }
            leaves.push_back(leaf);
        }
        closedir(d);
        if(!ok||leaves.empty())return false;
        for(const auto& leaf:leaves){
            string rel=dir.empty()?leaf:dir+"/"+leaf;
            string path=folder+"/"+rel;
            struct stat st{};
            if(info(path,st))return false;
            if(dir.empty()&&leaf=="nxt.txt"&&S_ISREG(st.st_mode)){marker=true;continue;}
            if(allowCache&&dir.empty()&&leaf=="romfs_metadata.bin"&&S_ISREG(st.st_mode))continue;
            if(S_ISDIR(st.st_mode)){
                if(rel!="romfs"){
                    if(!rel.starts_with("romfs/"))return false;
                    string prefix=rel.substr(6)+"/";
                    auto it=p.files.lower_bound(prefix);
                    if(it==p.files.end()||!it->first.starts_with(prefix))return false;
                }
                todo.push_back(rel);
                continue;
            }
            if(!S_ISREG(st.st_mode)||!rel.starts_with("romfs/"))return false;
            auto it=p.files.find(rel.substr(6));
            if(it==p.files.end()||uint64_t(st.st_size)!=it->second.bytes)return false;
            if(!checkFile(path,it->second,bytes,buffer,progress))return false;
            ++files;
        }
    }
    return marker&&files==p.files.size()&&bytes==p.bytes;
}
enum class Result { Success, Conflict, Version, Invalid, Storage };
template<class Report>
Result movePackage(const string& sd,const string& id,const string& version,bool undo,
                   const string& expectedDigest,Report progress,const string* trialManifest=nullptr){
    if(!idValid(id))return Result::Invalid;
    string inbox=sd+"/switch/NXTranslate/inbox",mods=sd+"/atmosphere/contents";
    string from=(undo?mods:inbox)+"/"+id,to=(undo?inbox:mods)+"/"+id;
    Package p;
    string raw;
    if(!readManifest(from,raw)||!parseManifest(raw,id,p)||p.zip!=expectedDigest)return Result::Invalid;
    if(trialManifest){
        if(undo||*trialManifest!=raw||p.language!="pl"||version.empty()||version=="-"||
           version.find(',')!=string::npos||supports(p,version))return Result::Invalid;
    }else if(!undo&&!supports(p,version))return Result::Version;
    if(undo?!missing(to):!available(to))return Result::Conflict;
    if(!verify(from,p,progress,undo)||!progress(p.bytes))return Result::Invalid;
    if(undo){
        if(!mkdirSafe(sd+"/switch")||!mkdirSafe(sd+"/switch/NXTranslate")||!mkdirSafe(inbox))
            return Result::Storage;
    }else if(!mkdirSafe(sd+"/atmosphere")||!mkdirSafe(mods))return Result::Storage;
    if(undo){
        if(!missing(to))return Result::Conflict;
        string cache=from+"/romfs_metadata.bin";
        struct stat st{};
        if(!info(cache,st)&&S_ISREG(st.st_mode)&&unlink(cache.c_str())!=0)return Result::Storage;
    }else if(!missing(to)){
        if(!clearVacant(to))return Result::Conflict;
    }
    // One same-volume rename. Never delete or overwrite another title directory.
    return rename(from.c_str(),to.c_str())==0?Result::Success:Result::Storage;
}
inline bool managed(const string& sd,const string& id,string& raw,Package& p){
    if(!idValid(id))return false;
    string live=sd+"/atmosphere/contents/"+id;
    return readManifest(live,raw)&&parseManifest(raw,id,p);
}
// A mod from another source can be set aside as a whole and brought back later.
// Folders are numbered, the highest number is the most recent one.
constexpr int MaxStored=9;
inline string storedPath(const string& sd,const string& id,int number){
    return sd+"/switch/NXTranslate/stored/"+id+"-"+std::to_string(number);
}
inline int storedLast(const string& sd,const string& id){
    int number=MaxStored;
    while(number&&missing(storedPath(sd,id,number)))--number;
    return number;
}
inline Result storeMod(const string& sd,const string& id){
    if(!idValid(id))return Result::Invalid;
    const string live=sd+"/atmosphere/contents/"+id,home=sd+"/switch/NXTranslate";
    if(!directory(live)||vacant(live))return Result::Invalid;
    // Packages installed by this app have their own undo, some with files elsewhere.
    string raw;Package p;
    if(managed(sd,id,raw,p)||!missing(live+"/nx-owner.txt"))return Result::Conflict;
    int number=storedLast(sd,id)+1;
    if(number>MaxStored||!mkdirSafe(sd+"/switch")||!mkdirSafe(home)||!mkdirSafe(home+"/stored"))
        return Result::Storage;
    return rename(live.c_str(),storedPath(sd,id,number).c_str())==0?Result::Success:Result::Storage;
}
inline Result restoreMod(const string& sd,const string& id){
    int number=idValid(id)?storedLast(sd,id):0;
    if(!number)return Result::Invalid;
    const string from=storedPath(sd,id,number),mods=sd+"/atmosphere/contents",live=mods+"/"+id;
    if(!directory(from))return Result::Invalid;
    if(!available(live))return Result::Conflict;
    if(!mkdirSafe(sd+"/atmosphere")||!mkdirSafe(mods))return Result::Storage;
    if(!missing(live)&&!clearVacant(live))return Result::Conflict;
    return rename(from.c_str(),live.c_str())==0?Result::Success:Result::Storage;
}
// Remove only verified files listed in the manifest plus nxt.txt and optional
// Atmosphere cache, then rmdir empty subdirectories bottom-up.
inline bool removeManaged(const string& folder,const Package& p){
    std::set<string> dirs;
    for(const auto& [rel,_]:p.files){
        string path=folder+"/romfs/"+rel;
        if(unlink(path.c_str())!=0&&errno!=ENOENT)return false;
        for(size_t i=rel.find('/');i!=string::npos;i=rel.find('/',i+1))
            dirs.insert(folder+"/romfs/"+rel.substr(0,i));
    }
    std::vector<string> sorted(dirs.begin(),dirs.end());
    std::sort(sorted.begin(),sorted.end(),[](const string& a,const string& b){return a.size()>b.size();});
    for(const auto& d:sorted)rmdir(d.c_str());
    rmdir((folder+"/romfs").c_str());
    unlink((folder+"/romfs_metadata.bin").c_str());
    unlink((folder+"/nxt.txt").c_str());
    return rmdir(folder.c_str())==0;
}
template<class Report>
Result updatePackage(const string& sd,const string& id,const string& version,
                     const string& expectedDigest,Report progress){
    if(!idValid(id))return Result::Invalid;
    string home=sd+"/switch/NXTranslate",inbox=home+"/inbox",backupRoot=home+"/backup";
    string from=inbox+"/"+id,live=sd+"/atmosphere/contents/"+id;
    Package next,prev;
    string prevRaw;
    if(!parse(from,id,next)||next.zip!=expectedDigest)return Result::Invalid;
    if(!supports(next,version))return Result::Version;
    if(!managed(sd,id,prevRaw,prev))return Result::Conflict;
    if(!verify(from,next,progress,false)||!progress(next.bytes))return Result::Invalid;
    if(!verify(live,prev,[](uint64_t){return true;},true))return Result::Conflict;
    if(!mkdirSafe(sd+"/switch")||!mkdirSafe(home)||!mkdirSafe(backupRoot))return Result::Storage;
    string backup;
    for(int i=0;i<100;++i){
        string cand=backupRoot+"/"+id+"-"+std::to_string(i);
        if(missing(cand)){backup=cand;break;}
    }
    if(backup.empty())return Result::Storage;
    string cache=live+"/romfs_metadata.bin";
    struct stat st{};
    if(!info(cache,st)&&S_ISREG(st.st_mode)&&unlink(cache.c_str())!=0)return Result::Storage;
    if(rename(live.c_str(),backup.c_str())!=0)return Result::Storage;
    if(rename(from.c_str(),live.c_str())!=0){
        rename(backup.c_str(),live.c_str());
        return Result::Storage;
    }
    removeManaged(backup,prev);
    return Result::Success;
}
inline bool deleteInbox(const string& sd,const string& id){
    if(!idValid(id))return false;
    string folder=sd+"/switch/NXTranslate/inbox/"+id;
    Package p;
    if(!parse(folder,id,p)||!verify(folder,p,[](uint64_t){return true;},false))return false;
    return removeManaged(folder,p);
}
}
