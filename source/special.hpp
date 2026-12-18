#pragma once
#include "wonder.hpp"
#include <functional>

namespace special {
using batch::State;
using std::string;
struct Profile {
    const char *id,*version,*release,*author;
    size_t files;
    uint64_t bytes;
    const char *dataHash,*ipsName,*ipsHash;
};
inline constexpr char Saints3[]="0100DE600BEEE000";
inline constexpr char Noire[]="0100830004FB6000";
constexpr Profile profiles[]={
    {Saints3,"1.6.1","PL","MasaGratoR",1,56,
     "c0205038e0b45b467c57c0d88bc06b4e2a08cf4ef8cbc75f39ad4ea4773368cc",
     "A8631EDCC001304592B3843F661F9B2D.ips",
     "0d1909511d3276398988e81a68e36885ab42fba5908547d71ca1ea6d3ceba0f7"},
    {Noire,"1.2","PL","MasaGratoR",7,1071109482,
     "758ae414ca6047d010588e8e890802e5e881de0bb7887e8abb8460dc47dc2d2c",
     "40F973CE3B5EC8D79551BFD61FDD4301.ips",
     "b75bf80cc77231239d409a0e13936b56633a6ecf132c5988e9fe3a8dc2ee19fa"},
    {"0100F2C0115B6000","1.4.3","3.2","pogo",6,12973545,
     "7bbfb944d8c93adda7d815c41ede74a09a93b1ae0f6cf66809c163abf6aa6879","",""},
    {"010055D009F78000","1.2.0","0.89","Niux",3820,143144783,
     "2f86f465fabca241929fbfca7f9176cb057b41716d0ea95e7c049c9a90013c34",
     "89048449BA238C8CF565518B83BF02D300000000000000000000000000000000.ips",
     "dc1a5cbb9a97ece13b357522d8eb2be3aab244dcbf3eac587fab4f129cf834d2"},
    {"010069401ADB8000","1.05","1.0.0","pogo",2,521245848,
     "a4492a5cb61a13b50ed6888628e0e88f6d2eddad3c3e44c2eb1ed5ab999dd48d",
     "C841FFE2717FF03A13990480C51DA73F091C04FA000000000000000000000000.ips",
     "7326fdca5f424567e64f90bd9406f46078311e0906b60164cf8ac2111cf2849d"}
};
inline const Profile* find(const string& id){
    for(auto& p:profiles)if(id==p.id)return &p;
    return nullptr;
}
using Progress=std::function<bool(uint64_t)>;
struct Paths {
    string sd,box,data,patch,live,ips;
    Paths(const string& base,const Profile& p):sd(base),box(sd+"/switch/NXTranslate/special/"+p.id),
        data(box+"/data"),patch(box+"/ips"),live(sd+"/atmosphere/contents/"+p.id),
        ips(wonder::root(sd)+"/NXT-"+p.id){}
    bool safe()const{
        for(auto& path:{sd,sd+"/switch",sd+"/switch/NXTranslate",sd+"/switch/NXTranslate/special",
                        box,sd+"/atmosphere",sd+"/atmosphere/contents",wonder::root(sd)})
            if(!installer::missing(path)&&!installer::directory(path))return false;
        return true;
    }
};
enum class Kind { Bad, Owned, Manual };
struct Check {
    const Profile& p;
    Progress progress;
    uint64_t done=0;
    bool stopped=false;
    bool tick(){
        if(!progress(done))stopped=true;
        return !stopped;
    }
    // Hash the sorted names and individual file digests, including executable
    // components. A local manifest can never authorize a different payload.
    Kind tree(const string& dir,bool ips=false,bool preview=false){
        if(!installer::directory(dir)||!installer::initCrypto())return Kind::Bad;
        string digest=ips?p.ipsHash:p.dataHash;
        bool owner=!installer::missing(dir+"/nx-owner.txt");
        if(owner&&!wonder::matches(dir+"/nx-owner.txt",string(p.id)+" "+digest+"\n"))return Kind::Bad;
        std::vector<string> todo={""};
        std::map<string,uint64_t> files;
        size_t visited=0;
        uint64_t total=0;
        while(!todo.empty()){
            string prefix=todo.back();todo.pop_back();
            bool populated=false;
            bool ok=wonder::each(dir+"/"+prefix,[&](const string& leaf){
                if(!tick()||++visited>9000||leaf.empty()||leaf[0]=='.'||leaf.find_first_of("\\/:")!=string::npos)return false;
                string rel=prefix+leaf;
                if(rel.size()>320)return false;
                struct stat st{};
                if(installer::info(dir+"/"+rel,st))return false;
                if(S_ISDIR(st.st_mode)){
                    if(ips||std::count(rel.begin(),rel.end(),'/')>20)return false;
                    todo.push_back(rel+"/");
                }else{
                    if(!S_ISREG(st.st_mode)||st.st_size<0)return false;
                    if(rel=="nx-owner.txt")return owner;
                    if(!ips&&((!*p.ipsName&&rel=="ZeldaPL/loader-v3.2.log")||
                       (*p.ipsName&&rel=="romfs_metadata.bin")))return true;
                    if(ips&&rel!=p.ipsName)return false;
                    if(uint64_t(st.st_size)>p.bytes-total)return false;
                    total+=st.st_size;
                    files.emplace(rel,st.st_size);
                }
                populated=true;
                return true;
            });
            if(!ok||!populated)return Kind::Bad;
        }
        if(files.size()!=(ips?1:p.files))return Kind::Bad;
        // The large Noire pack is hashed on confirmation. Preview can never
        // authorize a move, and manual installs always need the full digest.
        if(preview&&owner&&!ips&&string(p.id)==Noire){
            if(total!=p.bytes-17||!files.count("config.ini"))return Kind::Bad;
            return Kind::Owned;
        }
        std::vector<unsigned char> buffer(65536);
        string manifest;
        for(auto& [name,size]:files){
            if(!tick())return Kind::Bad;
            FILE* f=fopen((dir+"/"+name).c_str(),"rb");
            if(!f)return Kind::Bad;
            crypto_hash_sha256_state h;
            crypto_hash_sha256_init(&h);
            bool ok=true;
            while(auto n=fread(buffer.data(),1,buffer.size(),f)){
                if(n>size||!tick()){ok=false;break;}
                size-=n;done+=n;
                crypto_hash_sha256_update(&h,buffer.data(),n);
            }
            if(ferror(f)||size)ok=false;
            fclose(f);
            if(!ok)return Kind::Bad;
            unsigned char hash[32];char hex[65];
            crypto_hash_sha256_final(&h,hash);
            manifest+=sodium_bin2hex(hex,sizeof(hex),hash,sizeof(hash));
            manifest+="  "+name+"\n";
        }
        if(batch::hash(manifest)!=digest)return Kind::Bad;
        return owner?Kind::Owned:Kind::Manual;
    }
    State inspect(const Paths& x,const string& version,bool installed,bool preview=false){
        if(!x.safe())return State::LocalConflict;
        bool paired=*p.ipsName,loaded=!installer::available(x.live),hasIps=!installer::missing(x.ips);
        string other;
        auto root=wonder::root(x.sd);
        if(paired&&!installer::missing(root+"/"+p.ipsName))return State::LocalConflict;
        if(paired&&!installer::missing(root)&&!wonder::each(root,[&](const string& name){
            string dir=root+"/"+name;
            if(dir==x.ips||!installer::directory(dir))return true;
            if(installer::missing(dir+"/"+p.ipsName))return true;
            if(!other.empty())return false;
            other=dir;return true;
        }))return State::LocalConflict;
        if(loaded){
            Kind k=tree(x.live,false,preview);
            if(k==Kind::Manual){
                if(paired&&(hasIps||other.empty()||tree(other,true)!=Kind::Manual))return State::LocalConflict;
                return State::LocalManual;
            }
            if(!other.empty()||k!=Kind::Owned||!installer::missing(x.data))return State::LocalConflict;
            if(paired){
                if(!hasIps&&tree(x.patch,true)==Kind::Owned)return State::LocalRecover;
                if(!hasIps||!installer::missing(x.patch)||tree(x.ips,true)!=Kind::Owned)return State::LocalConflict;
            }
            return State::LocalActive;
        }
        if(hasIps||!other.empty())return State::LocalConflict;
        if(!installed)return State::Absent;
        if(version!=p.version)return State::LocalVersion;
        if(installer::missing(x.data))return State::LocalMissing;
        if(tree(x.data,false,preview)!=Kind::Owned||(paired&&tree(x.patch,true)!=Kind::Owned))return State::LocalConflict;
        return State::LocalReady;
    }
};
inline bool actionable(State s){
    return s==State::LocalReady||s==State::LocalActive||s==State::LocalRecover;
}
using Move=int(*)(const char*,const char*);
inline bool change(const Paths& x,const Profile& p,const string& version,bool installed,
                   State expected,Progress report,Move move=::rename){
    Check check{p,report};
    if(!actionable(expected)||check.inspect(x,version,installed)!=expected||!check.tick())return false;
    bool install=expected==State::LocalReady;
    for(const auto& path:{x.sd+"/switch",x.sd+"/switch/NXTranslate",x.sd+"/switch/NXTranslate/special",x.box,
                          x.sd+"/atmosphere",x.sd+"/atmosphere/contents"})
        if(!installer::mkdirSafe(path))return false;
    if(*p.ipsName&&!installer::mkdirSafe(wonder::root(x.sd)))return false;
    auto transfer=[&](const string& a,const string& b){
        return installer::directory(a)&&installer::missing(b)&&move(a.c_str(),b.c_str())==0;
    };
    if(install&&!installer::missing(x.live)&&(!installer::emptyDir(x.live)||rmdir(x.live.c_str())))return false;
    // Both directions use the same recoverable midpoint: data live, IPS offline.
    // Never enable an IPS before its data. No user cancellation between renames.
    if(!*p.ipsName||expected==State::LocalRecover)
        return install?transfer(x.data,x.live):transfer(x.live,x.data);
    const auto& a=install?x.data:x.ips;
    const auto& b=install?x.live:x.patch;
    if(!transfer(a,b))return false;
    if(install?transfer(x.patch,x.ips):transfer(x.live,x.data))return true;
    transfer(b,a);
    return false;
}
}
