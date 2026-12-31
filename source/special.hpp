#pragma once
#include "wonder.hpp"
#include <functional>

namespace special {
using batch::State;
using std::string;
struct Extra {
    const char *id;
    size_t files;
    uint64_t bytes;
    const char *dataHash;
};
struct Profile {
    const char *id,*version,*release,*author;
    size_t files;
    uint64_t bytes;
    const char *dataHash,*ipsName,*ipsHash;
    bool nroPatch=false;
    const char *ipsName2="";
    const char *label="";
    Extra extras[3]{};
};
inline constexpr char Saints3[]="0100DE600BEEE000";
inline constexpr char Noire[]="0100830004FB6000";
constexpr Profile profiles[]={
    {Saints3,"1.6.1","PL","MasaGratoR",1,56,
     "c0205038e0b45b467c57c0d88bc06b4e2a08cf4ef8cbc75f39ad4ea4773368cc",
     "A8631EDCC001304592B3843F661F9B2D.ips",
     "0d1909511d3276398988e81a68e36885ab42fba5908547d71ca1ea6d3ceba0f7",
     false,"","IPS + config.ini (ES)"},
    {Noire,"1.2","PL","MasaGratoR",7,1071109482,
     "758ae414ca6047d010588e8e890802e5e881de0bb7887e8abb8460dc47dc2d2c",
     "40F973CE3B5EC8D79551BFD61FDD4301.ips",
     "b75bf80cc77231239d409a0e13936b56633a6ecf132c5988e9fe3a8dc2ee19fa",
     false,"","RomFS + IPS + config.ini (FR)"},
    {"0100F2C0115B6000","1.4.3","3.2","pogo",6,12973545,
     "7bbfb944d8c93adda7d815c41ede74a09a93b1ae0f6cf66809c163abf6aa6879","","",
     false,"","ZeldaPL + ExeFS"},
    {"0100F2C0115B6000","1.4.2","3.2","pogo",6,12973389,
     "4489d05245d3579da443f8100cb46f328392635d16608cf11f011331beb02f49","","",
     false,"","ZeldaPL + ExeFS"},
    {"010055D009F78000","1.2.0","0.89","Niux",3820,143144514,
     "2f86f465fabca241929fbfca7f9176cb057b41716d0ea95e7c049c9a90013c34",
     "89048449BA238C8CF565518B83BF02D300000000000000000000000000000000.ips",
     "dc1a5cbb9a97ece13b357522d8eb2be3aab244dcbf3eac587fab4f129cf834d2"},
    {"010069401ADB8000","1.05","1.0.0","pogo",2,521245848,
     "a4492a5cb61a13b50ed6888628e0e88f6d2eddad3c3e44c2eb1ed5ab999dd48d",
     "C841FFE2717FF03A13990480C51DA73F091C04FA000000000000000000000000.ips",
     "7326fdca5f424567e64f90bd9406f46078311e0906b60164cf8ac2111cf2849d"},
    {"010006E0230AC000","2.1.0","v1.2","talesofmaniac",100,68161273,
     "f5dc4182976cb42dceea899a4b453150e071d93b624c5bf03dac2c27da530ec8",
     "A32E6572046D830438F08A5162E04857F6BC10FE.ips",
     "361d23a7cdda31638ca0cdb529c80d4c7478aa1f6fa7954a380d3dce3d024b8e",
     true,"","RomFS + NRO IPS"},
    {"01005E701D168000","1.0.3","v1.4","talesofmaniac",127,79476787,
     "77dd80f1c2d6f6f2984ea9c1a90ab549615a5f45d85fa64c097e7faa382ab512",
     "A76D52439DD341711DE26583824378300AD550CB.ips",
     "ad2b616ee372e4931bcc5ea2e02b31d1c64cd8b0decf800ee15ad96dc2412b75",
     true,"","RomFS + NRO IPS"},
    {"01007A2027548000","1.0.3","v5","pogo",625,78901860,
     "2c4467733f216ed1547e34e8190844b079115138c14a216f23a5c330201fc6f9","","",
     false,"","TrailsPL + ExeFS"},
    {"010067300059A000","1.9.589692","2.1","pogo",3,46451750,
     "450e412b5bc873bf1319ddd62a3fd438fe4ec27b6be72b6c0c3e5dd2b8c9b2e1","","",
     false,"","RomFS + DLC (2 ID)",{
         {"010067300059B003",2,22354647,"b9da5cb7c7aa16b36b3eae98e208413f2207adba43809ec76f491e0fb9483796"}
     }},
    {"0100317013770000","1.6.2225577","PL","pogo",2,13274046,
     "c2b72b6cb3b011b23dbd7b9ce65fb2d09a9fa3ca3353d9a25ed87ca714b80816","","",
     false,"","RomFS + DLC (4 ID)",{
         {"0100317013771005",2,137216941,"55d03bd82a259aa9ee17b95856ec88af9d6b4d1f8585d9431e65839827cf1cab"},
         {"0100317013771006",2,58479152,"61d7c49f93e2b7fb0bcf69de0abb409996231fe8d7475b289b45a48c2a4a27b1"},
         {"0100317013771007",2,87538656,"3ea3dcd63923d43061239ccf8961d8c2e6aecea6a43ba2ba636cb89ef7e8dc08"}
     }},
    {"010049900F546000","1.1.1","v1.1","Gracek",2,12187,
     "9dbea4a263013abfb795e6e52465d3d1554b8b6e9234c8e23893c899c597e6d2","","",
     false,"","RomFS (4 ID)",{
         {"010049900F546001",11,4863948,"6aa612eb3d271c19858263556fd70a992a0423f67b905f5089cf8d886a4d578d"},
         {"010049900F546002",3,675969490,"0da428bb6a24673b5df4f9cf3e1481fc35754b1a3f3c3332c1655bb8dfd26182"},
         {"010049900F546003",9,4333826,"f45814c513fe14b2806e730f72fea22b854ddde74c1e7ed8e3722932e5672f71"}
     }},
    {"0100AC20128AC000","1.0.3","v1.4","talesofmaniac",1,11262273,
     "67ef76a83ccca2e78462cf83909543e7acc68ba0b4d00537def0415a2980b733",
     "7A54FB69872AA45A58E58E80F8672F9A6B6B7A9E.ips",
     "d37156a94ad804973017412921105cb6b1a8476c67062ae38652109957d9bf6f",
     false,"1704F20D3A8CCBD92C2E86D947BE26E768E71D25.ips","RomFS (3 ID) + 2 IPS",{
         {"0100AC20128AC001",103,1184895787,"d908d212c7e6c6d2098f0f9479356eed754a1b8ca5e7561100b882a8becb64ca"},
         {"0100AC20128AC002",4,3881525,"af2c0835f0e4744f521b8d80109ac88340f239a93bde29c5327b3a710a6fd4aa"}
     }},
    {"0100E65002BB8000","1.6.15.13","2.2.9","DNKSH Team / MartinJHN",220,53475406,
     "bfec48d86fc25623c13cf05755d762b2c9f5e50d1a4c2d518eed715ad43907f5","","",
     false,"","RomFS (.xnb, pt-BR)"},
    {"010007B010FCC000","1.0.3","PL","@masagrator",35,15365024,
     "688a1d7788432a0f199edb718fc2c995f1b285e68ab727639ea45262666b47a6",
     "4EEA2970DF38ECE1CB72DF182C8CC4743B2E3060000000000000000000000000.ips","b9e6fd33227a4cba7fdf482c91205d42225f487ec12c77e89e996d1733425906",
     false,"","RomFS + IPS"},
    {"01007BB017812000","1.0.3","PL","@masagrator",14,2472993,
     "18110d5560957b18198569ac3c8ad5c66e65e9aa7d0012ce3d83c4b2b81a86b4",
     "","",
     false,"","RomFS + ExeFS"},
    {"0100ABD01785C000","1.0.3","PL","@masagrator",16,4390426,
     "5d7bcb340ae202136da4e424c5d66c6a9dfc790b24d98b9ca5a1ceac16aad239",
     "","",
     false,"","RomFS + ExeFS"},
    {"010060801843A000","1.6.2.21856","PL","@masagrator",2,24810,
     "3410d57dfe3cc4f0847e8ed5b147dddf0213ee191afd6fba8016787cf977c2c2",
     "","",
     false,"","ExeFS plugin"},
    {"0100207007EB2000","1.2.1","PL","@masagrator",2,24807,
     "900a76bd3c0c88ed7878efbab26ddf2850780bb70a875e4261a06181a6c64a5f",
     "","",
     false,"","ExeFS plugin"},
    {"0100DFC01D57A000","1.0.2","v0.2","TheMasterWojak • port: Tieru",132,7447282,
     "312e1c9dc3265efee5df647c70dfc26429f08191d755c484184f9b61d7de4eed",
     "","",
     false,"","RomFS"},
    {"0100854015868000","1.0.4","v0.1","LEM • port: Tieru",29,15482027,
     "47a2071fe4a355a16a892cb3de1e8cb45bd2b75eab00b280cc25816951129d82",
     "","",
     false,"","RomFS"},
    {"0100B2C016252000","1.0.4","v0.1","KotOR2.pl • port: Tieru",20,64001771,
     "f9f59b8a670af28f8a523762a29df29c61a64166cbd9b72449aa53061f62b80b",
     "","",
     false,"","RomFS"},
    {"0100D680194B2000","1.1.0","v1.0","SianokosyNadBugiem",59,182259931,
     "ffb0b495086c724a2ab84a46fcaf3db6b5367e78c30058e29872b523fe4400fb",
     "","",
     false,"","RomFS"},
    {"0100BA4026E94000","1.1.5","v1.02","Liv (Rogue Translators) • port Switch: Tieru",4,24027110,
     "576405a8bc4b3fb84003279f795bc944c1ee368d2fa37f63fab76271eda474bd",
     "","",
     false,"","RomFS"},
    {"0100633007D48000","1.5.12620","v1.0","Spitfire • port + font PL: Tieru",2,63189208,
     "32a7ccc80d56f35cbdc32d0d7ba7fcd4d3d129ff69b9fb9a988cc7afc3699e4a",
     "","",
     false,"","RomFS + Perpetua-SDF"}
};
// Earlier packs for the same game version. The app replaces them with the profile above.
struct Old {const char *id,*release;size_t files;uint64_t bytes;const char* dataHash;};
constexpr Old replaced[]={
    {"0100DFC01D57A000","v0.1",22,1791274,"044973c33e07806884d44f5abce54b2d886da0c6a860ebe705cf71c1f1fe2328"}
};
inline const Profile* find(const string& id,const string& version=""){
    const Profile* fallback=nullptr;
    for(auto& p:profiles){
        if(id!=p.id)continue;
        if(!fallback)fallback=&p;
        if(!version.empty()&&version==p.version)return &p;
    }
    return fallback;
}
inline size_t extraCount(const Profile& p){
    size_t n=0;
    for(auto& e:p.extras)if(e.id)++n;
    return n;
}
inline uint64_t totalBytes(const Profile& p){
    uint64_t n=p.bytes;
    for(auto& e:p.extras)if(e.id)n+=e.bytes;
    return n;
}
inline bool isLoader(const Profile& p){return !*p.ipsName&&extraCount(p)==0&&std::string_view(p.label).find("ExeFS")!=std::string_view::npos;}
inline uint64_t wifiPackSize(const Profile& p){
    struct Entry { const char *id,*dataHash; uint64_t packBytes; };
    static constexpr Entry uploaded[]={
        {"010007B010FCC000","688a1d7788432a0f199edb718fc2c995f1b285e68ab727639ea45262666b47a6",15366886ULL}, // Sniper Elite 4
        {"01007BB017812000","18110d5560957b18198569ac3c8ad5c66e65e9aa7d0012ce3d83c4b2b81a86b4",2473785ULL},  // Portal
        {"0100ABD01785C000","5d7bcb340ae202136da4e424c5d66c6a9dfc790b24d98b9ca5a1ceac16aad239",4391413ULL},  // Portal 2
        {"010060801843A000","3410d57dfe3cc4f0847e8ed5b147dddf0213ee191afd6fba8016787cf977c2c2",24875ULL},    // Rubber Bandits
        {"0100207007EB2000","900a76bd3c0c88ed7878efbab26ddf2850780bb70a875e4261a06181a6c64a5f",24872ULL},    // Smoke and Sacrifice
        {"0100DE600BEEE000","c0205038e0b45b467c57c0d88bc06b4e2a08cf4ef8cbc75f39ad4ea4773368cc",139ULL},      // Saints Row III
        {"0100E65002BB8000","bfec48d86fc25623c13cf05755d762b2c9f5e50d1a4c2d518eed715ad43907f5",53488058ULL}, // Stardew Valley
        {"0100DFC01D57A000","312e1c9dc3265efee5df647c70dfc26429f08191d755c484184f9b61d7de4eed",7454734ULL}, // Worms Armageddon: Anniversary Edition
        {"0100854015868000","47a2071fe4a355a16a892cb3de1e8cb45bd2b75eab00b280cc25816951129d82",15483480ULL}, // Star Wars: Knights of the Old Republic
        {"0100B2C016252000","f9f59b8a670af28f8a523762a29df29c61a64166cbd9b72449aa53061f62b80b",64002781ULL}, // Star Wars: Knights of the Old Republic II – The Sith Lords
        {"0100D680194B2000","ffb0b495086c724a2ab84a46fcaf3db6b5367e78c30058e29872b523fe4400fb",182263383ULL}, // Pikmin 2
        {"0100BA4026E94000","576405a8bc4b3fb84003279f795bc944c1ee368d2fa37f63fab76271eda474bd",24027380ULL},  // Castlevania: Belmont's Curse 1.1.5
        {"0100633007D48000","32a7ccc80d56f35cbdc32d0d7ba7fcd4d3d129ff69b9fb9a988cc7afc3699e4a",63189303ULL},  // Hollow Knight 1.5.12620
        {"0100F2C0115B6000","4489d05245d3579da443f8100cb46f328392635d16608cf11f011331beb02f49",12973687ULL},  // Zelda: TotK 1.4.2
        {"0100F2C0115B6000","7bbfb944d8c93adda7d815c41ede74a09a93b1ae0f6cf66809c163abf6aa6879",12973843ULL},  // Zelda: TotK 1.4.3
        {"010006E0230AC000","f5dc4182976cb42dceea899a4b453150e071d93b624c5bf03dac2c27da530ec8",68174456ULL},  // Tales of Eternia Remastered 2.1.0
        {"01005E701D168000","77dd80f1c2d6f6f2984ea9c1a90ab549615a5f45d85fa64c097e7faa382ab512",79488164ULL},  // Tales of Graces f Remastered 1.0.3
        {"01007A2027548000","2c4467733f216ed1547e34e8190844b079115138c14a216f23a5c330201fc6f9",78932500ULL},  // Trails in the Sky 2nd Chapter 1.0.3
        {"010055D009F78000","2f86f465fabca241929fbfca7f9176cb057b41716d0ea95e7c049c9a90013c34",143286215ULL}, // Fire Emblem: Three Houses 1.2.0
    };
    for(const auto& e:uploaded)
        if(!strcmp(p.id,e.id)&&!strcmp(p.dataHash,e.dataHash))return e.packBytes;
    return 0;
}
inline bool hasWifi(const Profile& p){return wifiPackSize(p)>0;}
inline string ipsBase(const string& sd,const Profile& p){
    return p.nroPatch?sd+"/atmosphere/nro_patches":wonder::root(sd);
}
using Progress=std::function<bool(uint64_t)>;
struct Paths {
    string sd,box,data,patch,live,ipsRoot,ips;
    Paths(const string& base,const Profile& p):sd(base),box(sd+"/switch/NXTranslate/special/"+p.id),
        data(box+"/data"),patch(box+"/ips"),live(sd+"/atmosphere/contents/"+p.id),
        ipsRoot(ipsBase(sd,p)),ips(ipsRoot+"/NXT-"+p.id){}
    string extraBox(const char* id)const{return box+"/extra-"+id;}
    string extraLive(const char* id)const{return sd+"/atmosphere/contents/"+id;}
    bool safe()const{
        for(auto& path:{sd,sd+"/switch",sd+"/switch/NXTranslate",sd+"/switch/NXTranslate/special",
                        box,sd+"/atmosphere",sd+"/atmosphere/contents",ipsRoot})
            if(!installer::missing(path)&&!installer::directory(path))return false;
        return true;
    }
};
// Packs for different versions of one game share the live and box folders.
// Prefer the pack recorded on SD, so it can still be undone after a game update.
inline const Profile* resolve(const string& sd,const string& id,const string& version){
    auto p=find(id,version);
    if(!p)return nullptr;
    Paths x(sd,*p);
    auto dir=installer::available(x.live)?x.data:x.live;
    for(auto& q:profiles)
        if(id==q.id&&wonder::matches(dir+"/nx-owner.txt",id+" "+q.dataHash+"\n"))return &q;
    return p;
}
// ExeFS code only fits the game version it was made for and may crash another.
// Other packs are outdated once the installed game version has its own pack.
inline bool outdated(const Profile& p,const string& version){
    if(version.empty()||version==p.version)return false;
    return isLoader(p)||version==find(p.id,version)->version;
}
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
    Kind treeSpec(const string& dir,const string& ownerId,size_t expectedFiles,uint64_t expectedBytes,
                  const string& digest,bool ips,bool preview){
        if(!installer::directory(dir)||!installer::initCrypto())return Kind::Bad;
        bool owner=!installer::missing(dir+"/nx-owner.txt");
        if(owner&&!wonder::matches(dir+"/nx-owner.txt",ownerId+" "+digest+"\n"))return Kind::Bad;
        size_t ipsCount=*p.ipsName2?2:(*p.ipsName?1:0);
        uint64_t maxBytes=ips?65536ULL:expectedBytes;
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
                    if(!ips&&((isLoader(p)&&(rel=="ZeldaPL/loader-v3.2.log"||rel.ends_with(".log")))||
                       (!isLoader(p)&&rel=="romfs_metadata.bin")))return true;
                    if(ips&&rel!=p.ipsName&&(!*p.ipsName2||rel!=p.ipsName2))return false;
                    if(uint64_t(st.st_size)>maxBytes-total)return false;
                    total+=st.st_size;
                    files.emplace(rel,st.st_size);
                }
                populated=true;
                return true;
            });
            if(!ok||!populated)return Kind::Bad;
        }
        if(files.size()!=(ips?ipsCount:expectedFiles))return Kind::Bad;
        // Large packs are hashed on confirmation. Preview can never authorize
        // a move, and manual installs always need the full digest.
        if(preview&&owner&&!ips&&expectedBytes>=128ULL*1024*1024){
            if(total!=expectedBytes)return Kind::Bad;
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
    Kind tree(const string& dir,bool ips=false,bool preview=false){
        return treeSpec(dir,p.id,p.files,p.bytes,ips?p.ipsHash:p.dataHash,ips,preview);
    }
    // An intact earlier pack, active or put aside on SD. RomFS-only packs.
    const Old* old(const Paths& x,bool preview=false){
        if(*p.ipsName||extraCount(p))return nullptr;
        auto dir=installer::available(x.live)?x.data:x.live;
        for(auto& o:replaced)
            if(!strcmp(o.id,p.id)&&strcmp(o.dataHash,p.dataHash)&&wonder::matches(dir+"/nx-owner.txt",string(p.id)+" "+o.dataHash+"\n"))
                return treeSpec(dir,p.id,o.files,o.bytes,o.dataHash,false,preview)==Kind::Owned?&o:nullptr;
        return nullptr;
    }
    bool hasIpsFile(const string& dir)const{
        return !installer::missing(dir+"/"+p.ipsName)||(*p.ipsName2&&!installer::missing(dir+"/"+p.ipsName2));
    }
    State inspect(const Paths& x,const string& version,bool installed,bool preview=false){
        if(!x.safe())return State::LocalConflict;
        if(installed&&version==p.version&&old(x,preview))return State::LocalUpdate;
        bool paired=*p.ipsName,loaded=!installer::available(x.live),hasIps=!installer::missing(x.ips);
        size_t extras=extraCount(p);
        bool anyExtraLive=false;
        for(size_t i=0;i<extras;++i)if(!installer::available(x.extraLive(p.extras[i].id)))anyExtraLive=true;
        string other;
        if(paired&&hasIpsFile(x.ipsRoot))return State::LocalConflict;
        if(paired&&!installer::missing(x.ipsRoot)&&!wonder::each(x.ipsRoot,[&](const string& name){
            string dir=x.ipsRoot+"/"+name;
            if(dir==x.ips||!installer::directory(dir))return true;
            if(!hasIpsFile(dir))return true;
            if(!other.empty())return false;
            other=dir;return true;
        }))return State::LocalConflict;
        if(loaded){
            Kind k=tree(x.live,false,preview);
            if(k==Kind::Manual){
                for(size_t i=0;i<extras;++i){
                    auto& e=p.extras[i];
                    if(treeSpec(x.extraLive(e.id),e.id,e.files,e.bytes,e.dataHash,false,preview)!=Kind::Manual)
                        return State::LocalConflict;
                }
                if(paired&&(hasIps||other.empty()||tree(other,true)!=Kind::Manual))return State::LocalConflict;
                return State::LocalManual;
            }
            if(!other.empty()||k!=Kind::Owned||!installer::missing(x.data))return State::LocalConflict;
            bool missingPart=false;
            for(size_t i=0;i<extras;++i){
                auto& e=p.extras[i];
                auto el=x.extraLive(e.id),eb=x.extraBox(e.id);
                bool eLoaded=!installer::available(el),eBoxed=!installer::missing(eb);
                if(eLoaded&&!eBoxed){
                    if(treeSpec(el,e.id,e.files,e.bytes,e.dataHash,false,preview)!=Kind::Owned)return State::LocalConflict;
                }else if(!eLoaded&&eBoxed){
                    if(treeSpec(eb,e.id,e.files,e.bytes,e.dataHash,false,preview)!=Kind::Owned)return State::LocalConflict;
                    missingPart=true;
                }else return State::LocalConflict;
            }
            if(paired){
                if(!hasIps&&tree(x.patch,true)==Kind::Owned)missingPart=true;
                else if(!hasIps||!installer::missing(x.patch)||tree(x.ips,true)!=Kind::Owned)return State::LocalConflict;
            }
            return missingPart||(installed&&outdated(p,version))?State::LocalRecover:State::LocalActive;
        }
        if(hasIps||!other.empty()||anyExtraLive)return State::LocalConflict;
        if(!installed)return State::Absent;
        if(version!=p.version)return State::LocalVersion;
        if(installer::missing(x.data))return State::LocalMissing;
        if(tree(x.data,false,preview)!=Kind::Owned||(paired&&tree(x.patch,true)!=Kind::Owned))return State::LocalConflict;
        for(size_t i=0;i<extras;++i){
            auto& e=p.extras[i];
            if(treeSpec(x.extraBox(e.id),e.id,e.files,e.bytes,e.dataHash,false,preview)!=Kind::Owned)
                return State::LocalConflict;
        }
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
    if(*p.ipsName&&!installer::mkdirSafe(x.ipsRoot))return false;
    auto transfer=[&](const string& a,const string& b){
        return installer::directory(a)&&installer::missing(b)&&move(a.c_str(),b.c_str())==0;
    };
    size_t extras=extraCount(p);
    if(expected==State::LocalRecover){
        bool ok=true;
        if(*p.ipsName&&!installer::available(x.ips))ok=transfer(x.ips,x.patch);
        for(size_t i=extras;i--&&ok;)
            if(!installer::available(x.extraLive(p.extras[i].id)))
                ok=transfer(x.extraLive(p.extras[i].id),x.extraBox(p.extras[i].id));
        return ok&&transfer(x.live,x.data);
    }
    if(install){
        if(!installer::missing(x.live)&&!installer::clearVacant(x.live))return false;
        for(size_t i=0;i<extras;++i){
            auto el=x.extraLive(p.extras[i].id);
            if(!installer::missing(el)&&!installer::clearVacant(el))return false;
        }
        std::vector<std::pair<string,string>> done;
        auto push=[&](const string& a,const string& b){
            if(!transfer(a,b))return false;
            done.emplace_back(a,b);
            return true;
        };
        bool ok=push(x.data,x.live);
        for(size_t i=0;i<extras&&ok;++i)
            ok=push(x.extraBox(p.extras[i].id),x.extraLive(p.extras[i].id));
        if(ok&&*p.ipsName)ok=push(x.patch,x.ips);
        if(!ok)for(auto it=done.rbegin();it!=done.rend();++it)transfer(it->second,it->first);
        return ok;
    }
    // Undo in reverse order: IPS off -> extras off -> primary off.
    std::vector<std::pair<string,string>> done;
    auto push=[&](const string& a,const string& b){
        if(!transfer(a,b))return false;
        done.emplace_back(a,b);
        return true;
    };
    bool ok=true;
    if(*p.ipsName)ok=push(x.ips,x.patch);
    for(size_t i=extras;i--&&ok;)
        ok=push(x.extraLive(p.extras[i].id),x.extraBox(p.extras[i].id));
    if(ok)ok=push(x.live,x.data);
    if(!ok)for(auto it=done.rbegin();it!=done.rend();++it)transfer(it->second,it->first);
    return ok;
}
}
