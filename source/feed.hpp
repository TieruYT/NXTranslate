#pragma once
#include "batch.hpp"
#include <arpa/inet.h>
#include <unistd.h>
#include <cstring>

namespace feed {
using batch::State;
using batch::Item;
using std::string;
constexpr size_t MaxIndex=4*1024*1024;
struct Config {
    string base,ca;
    unsigned char key[crypto_sign_PUBLICKEYBYTES]{};
};
using Catalog=std::map<string,string>;
inline bool configure(const string& url,const string& key,const string& ca,Config& config){
    if(!installer::hashValid(key)||url.size()>1024||url.empty()||url.back()=='/'||
       url.find_first_not_of("ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789_./-:")!=string::npos)
        return false;
    bool secure=url.starts_with("https://");
    if(!secure&&!url.starts_with("http://"))return false;
    auto host=url.substr(secure?8:7);
    host.resize(std::min(host.size(),host.find_first_of(":/")));
    if(host.empty())return false;
    if(!secure){
        in_addr ip{};
        if(inet_pton(AF_INET,host.c_str(),&ip)!=1)return false;
        uint32_t a=ntohl(ip.s_addr);
        bool lan=(a>>24)==10||(a>>20)==0xac1||(a>>16)==0xc0a8||(a>>24)==127;
        if(!lan)return false;
    }
    config.base=url;config.ca=ca;
    return sodium_hex2bin(config.key,sizeof(config.key),key.data(),key.size(),nullptr,nullptr,nullptr)==0;
}
inline bool loadConfig(const string& home,Config& config){
    char raw[1200];
    FILE* f=fopen((home+"/online.txt").c_str(),"rb");
    if(!f)return false;
    size_t n=fread(raw,1,sizeof(raw),f);
    bool ok=!ferror(f)&&n<sizeof(raw);
    fclose(f);
    if(!ok)return false;
    string data(raw,n);
    data.erase(std::remove(data.begin(),data.end(),'\r'),data.end());
    if(!data.empty()&&data.back()=='\n')data.pop_back();
    auto sep=data.find('\n');
    return sep!=string::npos&&configure(data.substr(0,sep),data.substr(sep+1),home+"/cacert.pem",config);
}
inline bool decode(const Config& cfg,const string& raw,Catalog& catalog,Catalog* names=nullptr){
    catalog.clear();
    constexpr size_t offset=crypto_sign_BYTES;
    if(raw.size()<=offset||raw.size()>MaxIndex||!installer::initCrypto())return false;
    auto data=reinterpret_cast<const unsigned char*>(raw.data());
    if(crypto_sign_verify_detached(data,data+offset,raw.size()-offset,cfg.key)!=0)return false;
    const string magic="NXT-FEED-1\n";
    if(raw.compare(offset,magic.size(),magic))return false;
    size_t cursor=offset+magic.size();
    Catalog result,titles;
    while(cursor<raw.size()){
        size_t eol=raw.find('\n',cursor);
        if(eol==string::npos||eol-cursor<18||raw[cursor+16]!=' '||result.size()>=512)return false;
        string id=raw.substr(cursor,16);
        auto sep=raw.find(' ',cursor+17);
        if(sep>=eol||sep+1>=eol||eol-sep>641)return false;
        string title=raw.substr(sep+1,eol-sep-1);
        for(unsigned char c:title)if(c<32||c==127)return false;
        titles.emplace(id,title);
        uint64_t len=0;
        if(!installer::idValid(id)||!installer::number(raw.substr(cursor+17,sep-cursor-17),len)||
           !len||len>raw.size()-eol-1)return false;
        string manifest=raw.substr(eol+1,len);
        installer::Package p;
        if(!installer::parseManifest(manifest,id,p)||!result.emplace(id,std::move(manifest)).second)return false;
        cursor=eol+1+len;
    }
    catalog.swap(result);
    if(names)names->swap(titles);
    return !catalog.empty();
}
// Only use a signed snapshot for display. Downloads still require a fresh index.
inline bool loadSnapshot(const Config& cfg,const string& path,Catalog& catalog){
    FILE* f=fopen(path.c_str(),"rb");
    if(!f)return false;
    bool ok=fseek(f,0,SEEK_END)==0;
    long n=ok?ftell(f):-1;
    ok=n>0&&size_t(n)<=MaxIndex&&fseek(f,0,SEEK_SET)==0;
    string raw(ok?size_t(n):0,'\0');
    ok=ok&&fread(raw.data(),1,raw.size(),f)==raw.size();
    fclose(f);
    return ok&&decode(cfg,raw,catalog);
}
inline bool saveSnapshot(const string& path,const string& verified){
    if(verified.empty()||verified.size()>MaxIndex)return false;
    // The bundled catalog remains available if a write is interrupted.
    const string temp=path+".tmp";
    FILE* f=fopen(temp.c_str(),"wb");
    if(!f)return false;
    bool ok=fwrite(verified.data(),1,verified.size(),f)==verified.size();
    if(fclose(f))ok=false;
    if(ok&&(installer::missing(path)||!unlink(path.c_str()))&&!rename(temp.c_str(),path.c_str()))return true;
    unlink(temp.c_str());
    return false;
}
inline string cacheFile(const string& home,const Item& item){
    return home+"/downloads/"+item.manifest+".partial";
}
inline bool regularSize(const string& path,uint64_t& bytes){
    struct stat s{};
    if(installer::info(path,s)!=0){bytes=0;return errno==ENOENT;}
    if(!S_ISREG(s.st_mode)||s.st_size<0)return false;
    bytes=s.st_size;
    return true;
}
inline uint64_t required(const string& home,const std::vector<Item>& list){
    uint64_t reserve=16*1024*1024,total=0;
    for(auto& item:list)if(item.selected){
        uint64_t cached=0;
        if(!regularSize(cacheFile(home,item),cached)||cached>item.bytes)cached=0;
        total+=item.bytes;
        reserve=std::max(reserve,item.bytes-cached+16*1024*1024);
    }
    return total+reserve;
}
// Remove only paths created by this attempt. Never merge with an existing Inbox.
struct Stage {
    std::vector<string> files,dirs;
    bool published=false;
    ~Stage(){
        if(published)return;
        for(auto& name:files)unlink(name.c_str());
        for(auto it=dirs.rbegin();it!=dirs.rend();++it)rmdir(it->c_str());
    }
    bool directory(const string& path){
        if(!installer::missing(path)||mkdir(path.c_str(),0777)!=0)return false;
        dirs.push_back(path);
        return true;
    }
    FILE* create(const string& path){
        if(!installer::missing(path))return nullptr;
        FILE* file=fopen(path.c_str(),"wb");
        if(file)files.push_back(path);
        return file;
    }
};
template<class Report>
State unpack(const string& sd,const Item& item,const string& manifest,Report report){
    const string home=sd+"/switch/NXTranslate",inbox=home+"/inbox";
    installer::Package pack;
    if(!item.selected||!installer::idValid(item.id)||batch::hash(manifest)!=item.manifest||
       !installer::parseManifest(manifest,item.id,pack)||pack.bytes!=item.bytes)return State::Invalid;
    auto check=batch::eligibility(sd,item,pack,true,true);
    if(check!=State::Ready&&check!=State::Update)return check;
    const string cache=cacheFile(home,item),target=inbox+"/"+item.id;
    uint64_t length=0;
    if(!regularSize(cache,length)||length!=item.bytes)return State::Transfer;
    if(!installer::mkdirSafe(inbox))return State::Storage;
    string root;
    Stage stage;
    for(int i=0;i<100;i++){
        root=inbox+"/tmp-"+item.manifest.substr(0,16)+"-"+std::to_string(i);
        if(installer::missing(root))break;
    }
    if(!stage.directory(root)||!stage.directory(root+"/romfs"))return State::Storage;
    std::set<string> parents;
    FILE* in=fopen(cache.c_str(),"rb");
    if(!in)return State::Storage;
    std::vector<unsigned char> buffer(65536);
    State result=State::Ready;
    uint64_t done=0;
    for(auto& [rel,file]:pack.files){
        if(!report(done)){result=State::Cancelled;break;}
        string path=root+"/romfs/"+rel;
        for(size_t i=rel.find('/');i!=string::npos;i=rel.find('/',i+1)){
            string dir=root+"/romfs/"+rel.substr(0,i);
            if(parents.insert(dir).second&&(!stage.directory(dir)||parents.size()+pack.files.size()+2>20000)){
                result=State::Storage;break;
            }
        }
        if(result!=State::Ready)break;
        FILE* out=stage.create(path);
        if(!out){result=State::Storage;break;}
        crypto_hash_sha256_state h;
        crypto_hash_sha256_init(&h);
        uint64_t left=file.bytes;
        while(left){
            size_t n=std::min<uint64_t>(left,buffer.size());
            if(fread(buffer.data(),1,n,in)!=n||fwrite(buffer.data(),1,n,out)!=n){
                result=State::Storage;break;
            }
            crypto_hash_sha256_update(&h,buffer.data(),n);
            left-=n;done+=n;
            if(!report(done)){result=State::Cancelled;break;}
        }
        if(fclose(out))result=State::Storage;
        if(result!=State::Ready)break;
        unsigned char sha[32];char hex[65];
        crypto_hash_sha256_final(&h,sha);
        if(file.digest!=sodium_bin2hex(hex,sizeof(hex),sha,32)){result=State::Failed;break;}
    }
    fclose(in);
    if(result==State::Failed)unlink(cache.c_str());
    if(result!=State::Ready)return result;
    FILE* meta=stage.create(root+"/nxt.txt");
    if(!meta)return State::Storage;
    bool ok=fwrite(manifest.data(),1,manifest.size(),meta)==manifest.size();
    if(fclose(meta)||!ok)return State::Storage;
    if(!report(done))return State::Cancelled;
    // The batch installer verifies the complete tree again before activation.
    if(!installer::missing(target))return State::Inbox;
    if(rename(root.c_str(),target.c_str()))return State::Storage;
    stage.published=true;
    unlink(cache.c_str());
    return State::Ready;
}
}
