#pragma once
#include "version.hpp"
#include "download.hpp"
#include <array>
#include <fcntl.h>

namespace updater {
using std::string;
using batch::State;
constexpr char Current[]="0.20.13";
static_assert(std::string_view(Current)==nxver::Current,"Keep version.hpp and update.hpp aligned");
constexpr char PublicKey[]="1585ef12dcdc57d3e8b42015a86dc84912e93f8f7106d09edb6935ae3bc2b500";
constexpr char Releases[]="https://github.com/TieruYT/NXTranslate/releases";
constexpr uint64_t MaxBytes=32*1024*1024;
struct Release {
    string version,digest;
    uint64_t size=0;
};
inline int versionCode(const string& s){
    int code=0;
    size_t pos=0;
    for(int i=0;i<3;i++){
        size_t end=s.find('.',pos);
        if((end==string::npos)!=(i==2))return -1;
        string part=s.substr(pos,end-pos);
        uint64_t n=0;
        if(!installer::number(part,n)||n>999||std::to_string(n)!=part)return -1;
        code=code*1000+int(n);
        pos=end+1;
    }
    return code;
}
inline bool decode(const string& raw,const unsigned char* key,Release& out){
    constexpr size_t offset=crypto_sign_BYTES;
    if(raw.size()<=offset||raw.size()>256||!installer::initCrypto())return false;
    auto p=reinterpret_cast<const unsigned char*>(raw.data());
    if(crypto_sign_verify_detached(p,p+offset,raw.size()-offset,key))return false;
    std::array<string,4> lines;
    size_t pos=offset;
    for(auto& line:lines){
        auto end=raw.find('\n',pos);
        if(end==string::npos)return false;
        line=raw.substr(pos,end-pos);
        pos=end+1;
    }
    uint64_t size=0;
    if(pos!=raw.size()||lines[0]!="NXTRANSLATE-NRO-1"||versionCode(lines[1])<0||
       !installer::number(lines[2],size)||size<0x4000||size>MaxBytes||
       !installer::hashValid(lines[3]))return false;
    out={lines[1],lines[3],size};
    return true;
}
inline bool validPath(const string& path){
    if(!path.starts_with("sdmc:/switch/")||!path.ends_with(".nro")||path.size()>700||
       path.find("//")!=string::npos||path.find("/.")!=string::npos||
       path.find_first_of("\\:",6)!=string::npos)return false;
    return path.size()>path.rfind('/')+5;
}
// Check the homebrew metadata as well as the signed file digest. Never replace
// an unrelated executable even if the launcher passes an unexpected path.
inline bool identity(const string& path,const string& version){
    uint64_t n=0;
    if(!feed::regularSize(path,n)||n<0x4000||n>MaxBytes)return false;
    FILE* f=fopen(path.c_str(),"rb");
    if(!f)return false;
    auto at=[&](uint64_t off,void* dest,size_t size){
        return off<=n&&size<=n-off&&!fseek(f,long(off),SEEK_SET)&&fread(dest,1,size,f)==size;
    };
    char magic[4],title[13]{},v[16]{};
    uint32_t base=0;
    uint64_t nacp=0,len=0;
    bool ok=at(16,magic,4)&&!memcmp(magic,"NRO0",4)&&at(24,&base,4)&&base>=128&&
        at(base,magic,4)&&!memcmp(magic,"ASET",4)&&at(uint64_t(base)+24,&nacp,8)&&
        at(uint64_t(base)+32,&len,8)&&nacp<=n-base&&len>=0x3070&&len<=n-base-nacp&&
        at(base+nacp,title,sizeof(title))&&!memcmp(title,"NX Translate",sizeof(title))&&
        at(base+nacp+0x3060,v,sizeof(v))&&string(v,strnlen(v,sizeof(v)))==version;
    fclose(f);
    return ok;
}
inline bool matches(const string& path,const Release& release){
    uint64_t size=0;
    if(!feed::regularSize(path,size)||size!=release.size||!identity(path,release.version))return false;
    FILE* f=fopen(path.c_str(),"rb");
    if(!f)return false;
    crypto_hash_sha256_state h;
    crypto_hash_sha256_init(&h);
    std::vector<unsigned char> chunk(65536);
    uint64_t total=0;
    while(auto got=fread(chunk.data(),1,chunk.size(),f)){
        crypto_hash_sha256_update(&h,chunk.data(),got);
        total+=got;
    }
    bool ok=!ferror(f)&&total==size;
    fclose(f);
    unsigned char hash[32];char hex[65];
    crypto_hash_sha256_final(&h,hash);
    return ok&&release.digest==sodium_bin2hex(hex,sizeof(hex),hash,sizeof(hash));
}
enum class Result { Success, Invalid, Storage, Recovery };
inline string backup(const string& path){return path+"."+Current+".bak";}
template<class Rename>
Result activate(const string& path,const Release& release,Rename move){
    const string temp=path+".partial",old=backup(path);
    if(versionCode(release.version)<=versionCode(Current)||!identity(path,Current)||
       !matches(temp,release))return Result::Invalid;
    if(!installer::missing(old)||move(path.c_str(),old.c_str()))return Result::Storage;
    if(installer::missing(path)&&!move(temp.c_str(),path.c_str()))return Result::Success;
    if(installer::missing(path)&&!move(old.c_str(),path.c_str()))return Result::Storage;
    return Result::Recovery;
}
template<class Report>
State check(Release& release,Report report){
    feed::Config cfg;
    if(!feed::configure(string(Releases)+"/latest/download",PublicKey,"romfs:/cacert.pem",cfg))
        return State::Invalid;
    string raw;
    feed::Transfer transfer;
    transfer.body=&raw;transfer.limit=256;transfer.progress=report;
    auto state=transfer.get(cfg,"NXTranslate.update");
    if(state!=State::Ready)return state;
    return decode(raw,cfg.key,release)?State::Ready:State::Invalid;
}
// A power loss during an earlier download leaves our own partial file behind.
inline bool clearPartial(const string& temp){
    if(installer::missing(temp))return true;
    struct stat st{};
    return !installer::info(temp,st)&&S_ISREG(st.st_mode)&&!unlink(temp.c_str());
}
template<class Report>
State download(const string& path,const Release& release,Report progress){
    if(!validPath(path)||versionCode(release.version)<=versionCode(Current)||
       !identity(path,Current)||!installer::missing(backup(path)))return State::Invalid;
    const string temp=path+".partial";
    feed::Config cfg;
    if(!feed::configure(string(Releases)+"/download/v"+release.version,PublicKey,"romfs:/cacert.pem",cfg))
        return State::Invalid;
    if(!clearPartial(temp))return State::Storage;
    int fd=open(temp.c_str(),O_WRONLY|O_CREAT|O_EXCL,0600);
    if(fd<0)return State::Storage;
    feed::Transfer transfer;
    transfer.file=fdopen(fd,"wb");
    if(!transfer.file){close(fd);unlink(temp.c_str());return State::Storage;}
    transfer.limit=release.size;transfer.progress=progress;
    State state=transfer.get(cfg,"NXTranslate-"+release.version+".nro");
    if(fclose(transfer.file))state=State::Storage;
    if(state!=State::Ready)unlink(temp.c_str());
    return state;
}
}
