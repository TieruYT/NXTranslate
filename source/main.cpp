#include <switch.h>
#include <ft2build.h>
#include FT_FREETYPE_H
#include <turbojpeg.h>
#include <algorithm>
#include <atomic>
#include <array>
#include <cerrno>
#include <cstdio>
#include <cstring>
#include <string>
#include <sys/stat.h>
#include <vector>
#include "version.hpp"
#include "bridge.hpp"
#include "titles.hpp"
#include "installer.hpp"
#include "reports.hpp"

using std::string;
using std::vector;
using std::to_string;
constexpr u64 Odyssey = 0x0100000000010000ULL, Jamboree = 0x0100965017338000ULL;
constexpr const char* Home = "sdmc:/switch/NXTranslate";
bool polish = true;
string tr(const char* pl, const char* en) { return polish ? pl : en; }
string hexid(u64 id) {
    char out[17];
    snprintf(out, sizeof(out), "%016llX", (unsigned long long)id);
    return out;
}
string content(u64 id){return "sdmc:/atmosphere/contents/"+hexid(id)+"/";}
string profile(u64 id){
    switch(id){
        case 0x0100D2F00D5C0000ULL:return "TEST / AUTO";
        case Odyssey:return "SZS / MSBT";
        case Jamboree:return "BEA / MSBT";
        case 0x010048701995E000ULL:return "NLOC";
        case 0x010003F003A34000ULL:case 0x01001F5010DFA000ULL:return "DAT";
        case 0x010079901C898000ULL:return "TXT";
        case 0x0100F2C0115B6000ULL:return "SARC.ZS";
        default:return "AUTO";
    }
}
struct Game {
    u64 id;
    string name, version;
    bool loaded = false, mod = false, ready = false, managed = false, manual = false;
};
vector<Game> games;
u64 host;
Result nsStatus;
NsApplicationControlData control;
vector<u32> cover;
int pos = 0;
string note;
bool exists(const string& path) {
    struct stat st{};
    return stat(path.c_str(), &st) == 0;
}
vector<u32> decodeCover(const u8* image,unsigned long size) {
    vector<u32> cover;
    auto jpeg = tjInitDecompress();
    if (!jpeg) return {};
    int w,h,sub,space;
    if (!tjDecompressHeader3(jpeg,image,size,&w,&h,&sub,&space) && w==h && (w==128 || w==256 || w==512)) {
        cover.resize(128*128);
        if (tjDecompress2(jpeg,image,size,(u8*)cover.data(),128,0,128,TJPF_RGBA,0))
            cover.clear();
    }
    tjDestroy(jpeg);
    return cover;
}
void fetch(Game& g, bool icon) {
    if (g.loaded && !icon) return;
    if (icon) cover.clear();
    g.loaded = true;
    if (R_FAILED(nsStatus)) return;
    u64 bytes = 0;
    if (R_FAILED(nsGetApplicationControlData(NsApplicationControlSource_Storage, g.id,
            &control, sizeof(control), &bytes)) || bytes < sizeof(control.nacp)) return;
    static_assert(sizeof(NacpLanguageEntry)==titles::Entry);
    static_assert(sizeof(NacpStruct)==0x4000);
    auto name=titles::readName(reinterpret_cast<const u8*>(&control.nacp),sizeof(control.nacp),
        [](const u8* entries)->size_t{
            // Give libnx only the original 16 language slots, never compressed bytes.
            static NacpStruct plain;
            plain=control.nacp;
            memcpy(&plain,entries,titles::Block);
            reinterpret_cast<u8*>(&plain)[titles::Format]=0;
            NacpLanguageEntry* entry=nullptr;
            if(R_SUCCEEDED(nacpGetLanguageEntry(&plain,&entry))&&entry)
                for(size_t i=0;i<16;++i)
                    if(reinterpret_cast<const u8*>(entry)==reinterpret_cast<const u8*>(&plain)+i*titles::Entry)return i;
            return 0;
        });
    if(!name.empty())g.name=std::move(name);
    else if(g.id==0x010015100B514000ULL)g.name="Super Mario Bros. Wonder";
    auto& version = control.nacp.display_version;
    g.version.assign(version, strnlen(version, sizeof(version)));
    if (!icon || bytes <= sizeof(control.nacp) || bytes > sizeof(control)) return;
    cover=decodeCover(control.icon,bytes-sizeof(control.nacp));
}
std::set<string> confirmedManual;
void refresh() {
    confirmedManual.clear();
    games.clear();
    cover.clear();
    pos = 0;
    if (R_SUCCEEDED(nsStatus)) {
        NsApplicationRecord records[32];
        for (int offset=0; offset<8192;) {
            s32 n = 0;
            Result r = nsListApplicationRecord(records,32,offset,&n);
            if (R_FAILED(r)) { reports::error("library.list",hexid(r));note = "NS  0x"+hexid(r).substr(8); break; }
            for (int i=0;i<n;++i) {
                u64 id = records[i].application_id;
                games.push_back({id,hexid(id),""});
            }
            if (n<32) break;
            offset += n;
        }
    }
    if (profile(host)!="AUTO" && std::none_of(games.begin(),games.end(),[](auto& g){return g.id==host;}))
        games.push_back({host,hexid(host),""});
    for(auto& g:games){
        g.mod=exists(content(g.id)+"romfs")||exists(content(g.id)+"ZeldaPL");
        g.managed=g.mod&&exists(content(g.id)+"nxt.txt");
        g.ready=exists(string(Home)+"/inbox/"+hexid(g.id)+"/nxt.txt");
    }
    auto rank=[](const Game& g){return g.id==host?0:g.ready?1:g.managed?2:g.mod?3:4;};
    std::stable_sort(games.begin(),games.end(),[&](auto& a,auto& b){return rank(a)<rank(b);});
    if(R_FAILED(nsStatus))reports::error("library.ns",hexid(nsStatus));
    if (R_FAILED(nsStatus)) note="NS  0x"+hexid(nsStatus).substr(8);
}
bool ensure(const string& path) {
    return mkdir(path.c_str(),0777)==0 || errno==EEXIST;
}
bool copyMessage(const string& from, const string& to, uint64_t expected) {
    static std::array<char,65536> buf;
    FILE* in = fopen(from.c_str(),"rb");
    if (!in) return false;
    size_t n = fread(buf.data(),1,buf.size(),in);
    if (!n) { fclose(in); return false; }
    FILE* out = fopen(to.c_str(),"wb");
    if (!out) { fclose(in); return false; }
    bool ok = true;
    size_t total = 0;
    while (n) {
        total += n;
        if (total>scan::MaxManifest || fwrite(buf.data(),1,n,out)!=n) {ok=false; break;}
        n=fread(buf.data(),1,buf.size(),in);
    }
    if (ferror(in)) ok=false;
    fclose(in);
    return fclose(out)==0 && ok && total==expected;
}
Framebuffer fb;
FT_Library library;
FT_Face face;
u32* pixels;
u32 stride;
constexpr u32 bg=RGBA8_MAXALPHA(14,21,34), card=RGBA8_MAXALPHA(26,37,55),
    active=RGBA8_MAXALPHA(27,65,73), mint=RGBA8_MAXALPHA(93,232,193),
    sky=RGBA8_MAXALPHA(106,188,255),
    white=RGBA8_MAXALPHA(243,248,255), muted=RGBA8_MAXALPHA(166,185,208),
    amber=RGBA8_MAXALPHA(255,201,114);
void box(int x,int y,int w,int h,u32 c) {
    for(int j=y;j<y+h;++j) std::fill_n(pixels+j*stride+x,w,c);
}
void text(int x,int y,int size,u32 color,const string& s,int width=1190) {
    int right=std::min(1278,x+width);
    FT_Set_Pixel_Sizes(face,0,size);
    const u8* p=(const u8*)s.c_str();
    while (*p) {
        uint32_t cp=0;
        auto used=decode_utf8(&cp,p);
        if(used<=0) break;
        p+=used;
        if(FT_Load_Char(face,cp,FT_LOAD_RENDER)) continue;
        auto g=face->glyph;
        auto& m=g->bitmap;
        if(x+int(m.width)+g->bitmap_left>=right) break;
        for(int j=0;j<int(m.rows);++j) for(int i=0;i<int(m.width);++i) {
            int dx=x+i+g->bitmap_left,dy=y+j-g->bitmap_top;
            if(dx<0||dy<0||dy>=720) continue;
            unsigned a=m.buffer[j*m.pitch+i];
            u32& dst=pixels[dy*stride+dx];
            for(int k=0;k<24;k+=8) {
                unsigned v=(((dst>>k)&255)*(255-a)+((color>>k)&255)*a)/255;
                dst=(dst&~(255u<<k))|(v<<k);
            }
        }
        x+=g->advance.x>>6;
    }
}

PadState pad;
bool browsing=false,overlay=false,showAll=false,mounted=false,quit=false,network=false;
scan::Results result;
string base;
int indexRow=0;
void back(){
    if(mounted) romfsUnmount("game");
    mounted=false;
    browsing=false;
    result={};
}
// Each drawing function owns one frame. Even an early return must present it.
struct ScreenFrame {
    ScreenFrame(){
        pixels=(u32*)framebufferBegin(&fb,&stride);
        stride/=4;
        box(0,0,1280,720,bg);
    }
    ~ScreenFrame(){framebufferEnd(&fb);}
    ScreenFrame(const ScreenFrame&)=delete;
    ScreenFrame& operator=(const ScreenFrame&)=delete;
};
void status(const string& label,const string& info,const string& more="",int pct=-1,bool cancellable=true){
    ScreenFrame frame;
    text(70,96,24,mint,string("NX Translate     /     ")+nxver::Current);
    text(70,225,34,white,label);
    text(70,310,26,muted,info);
    text(70,391,29,mint,more);
    if(pct>=0){
        box(70,452,1100,12,card);
        box(70,452,pct*11,12,mint);
    }
    if(cancellable)text(70,613,21,muted,tr("B   Anuluj","B   Cancel"));
}
bool proceed(){
    if(!appletMainLoop()){quit=true;return false;}
    padUpdate(&pad);
    return !(padGetButtonsDown(&pad)&HidNpadButton_B);
}

// Optional, local-only library index for the Studio catalog.
string saveLibrary(){
    const string dir=string(Home)+"/reports";
    const string fail=tr("Nie udało się zapisać biblioteki.","Could not save library.");
    if(games.empty()||!ensure(Home)||!ensure(dir))return fail;
    const string dest=dir+"/library-"+hexid(armGetSystemTick())+".txt";
    const string temp=dest+".partial";
    if(exists(dest)||exists(temp))return fail;
    string data="NXT-LIBRARY-1\n";
    for(size_t i=0;i<games.size();++i){
        if(!proceed())return tr("Anulowano zapis.","Export cancelled.");
        if(i%5==0)status(tr("Biblioteka dla Studio","Library for Studio"),
            to_string(i+1)+" / "+to_string(games.size()),tr("B   Anuluj","B   Cancel"),int(i*100/games.size()));
        auto& g=games[i];
        fetch(g,false);
        string version=g.version;
        for(char& c:version)if(static_cast<unsigned char>(c)<32)c=' ';
        data+=hexid(g.id)+"\t"+version+"\t"+(g.mod?"1":"0")+"\n";
    }
    FILE* file=fopen(temp.c_str(),"wb");
    if(!file)return fail;
    bool ok=fwrite(data.data(),1,data.size(),file)==data.size();
    if(fclose(file)||!ok||rename(temp.c_str(),dest.c_str()))return fail;
    return "OK   "+dest;
}

enum class Phase { Init, Mount, OpenDir, Read, Lookup, Sort };
struct Progress {
    Phase phase=Phase::Init;
    size_t seen=0,hits=0;
    u64 tick=0;
    char path[704]{};
};
struct ScanJob {
    Mutex lock{};
    std::atomic<bool> cancel{false},done{false};
    Progress info{};
    u64 started=0;
    bool quick=false;
    Result error=0;
    string errorText;
    void report(Phase phase,size_t seen,size_t hits,const string& path) {
        mutexLock(&lock);
        info.phase=phase;info.seen=seen;info.hits=hits;
        info.tick=armGetSystemTick();
        snprintf(info.path,sizeof(info.path),"%s",path.c_str());
        mutexUnlock(&lock);
    }
    Progress read(){
        mutexLock(&lock);
        auto copy=info;
        mutexUnlock(&lock);
        return copy;
    }
} job;

// The native SD listing includes file sizes. Read one batch at a time without
// a second file lookup while a directory cursor is open.
scan::Results scanSd(vector<string> pending){
    scan::Results out;
    auto* sd=fsdevGetDeviceFileSystem("sdmc");
    if(!sd){job.errorText="SD / sdmc";return out;}
    vector<FsDirectoryEntry> entries(32);
    size_t seen=0;
    const auto root=base.substr(5);
    while(!pending.empty()&&!job.cancel){
        auto dir=std::move(pending.back());
        pending.pop_back();
        job.report(Phase::OpenDir,seen,out.hits,dir);
        FsDir handle{};
        Result rc=fsFsOpenDirectory(sd,(root+dir).c_str(),FsDirOpenMode_ReadDirs|FsDirOpenMode_ReadFiles,&handle);
        if(R_FAILED(rc)){++out.errors;job.error=rc;continue;}
        while(!job.cancel){
            job.report(Phase::Read,seen,out.hits,dir);
            s64 n=0;
            rc=fsDirRead(&handle,&n,entries.size(),entries.data());
            if(R_FAILED(rc)){++out.errors;job.error=rc;break;}
            if(n<=0) break;
            for(s64 i=0;i<n;++i){
                if(job.cancel||++seen>scan::MaxPaths){out.stopped=true;break;}
                const auto& e=entries[i];
                string leaf(e.name,strnlen(e.name,sizeof(e.name)));
                if(!scan::valid(leaf))continue;
                auto rel=dir+"/"+leaf;
                if(rel.size()>640||std::count(rel.begin(),rel.end(),'/')>32){++out.errors;continue;}
                if(e.type==FsDirEntryType_Dir) pending.push_back(rel);
                else if(e.type==FsDirEntryType_File && e.file_size>=0)scan::add(out,rel,e.file_size);
            }
            if(out.stopped)break;
        }
        fsDirClose(&handle);
        if(out.stopped)return out;
    }
    if(!job.cancel){
        job.report(Phase::Sort,seen,out.hits,"");
        scan::order(out);
    }
    return out;
}
void scanWorker(void*){
    if(job.quick){
        result=scan::luigi(base,[](size_t seen,size_t hits,const string& path){
            job.report(path.empty()?Phase::Sort:Phase::Lookup,seen,hits,path);
            return !job.cancel;
        });
    }else if(overlay){
        vector<string> dirs;
        for(auto d:{"romfs","ZeldaPL"}){
            if(job.cancel)break;
            job.report(Phase::Lookup,0,0,d);
            if(exists(base+d))dirs.emplace_back(d);
        }
        if(dirs.empty())job.errorText=games[pos].id==host?
            tr("Brak moda na SD. Naciśnij A, aby skanować pliki gry.","No SD mod found. Press A to scan game files."):
            tr("Brak moda na SD. Uruchom tę grę z R, otwórz NX Translate i naciśnij A.",
               "No SD mod found. Launch this game holding R, open NX Translate and press A.");
        else result=scanSd(std::move(dirs));
    }else{
        job.report(Phase::Mount,0,0,"RomFS");
        job.error=romfsMountFromCurrentProcess("game");
        if(R_SUCCEEDED(job.error)){
            mounted=true;
            string current;
            result=scan::walk(base,{""},[&](size_t seen,size_t hits){
                job.report(Phase::Read,seen,hits,current);
                return !job.cancel;
            },[&](const string& path){current=path;});
        }
    }
    job.done.store(true,std::memory_order_release);
}
string phaseName(Phase phase){
    switch(phase){
    case Phase::Mount:return tr("Montowanie RomFS","Mounting RomFS");
    case Phase::OpenDir:return tr("Otwieranie katalogu","Opening folder");
    case Phase::Lookup:return tr("Sprawdzanie pliku","Checking path");
    case Phase::Read:return tr("Odczyt","Reading");
    case Phase::Sort:return tr("Sortowanie","Sorting");
    default:return tr("Przygotowanie","Preparing");
    }
}
void renderScan(const string& title,bool timedOut){
    auto info=job.read();
    u64 now=armGetSystemTick();
    auto seconds=armTicksToNs(now-job.started)/1000000000;
    auto idle=armTicksToNs(now-info.tick)/1000000000;
    ScreenFrame frame;
    text(70,84,24,mint,string("NX Translate     /     ")+nxver::Current);
    text(70,169,32,white,title);
    text(70,222,21,muted,games[pos].name,1120);
    text(70,307,25,white,tr("Ścieżki   ","Paths   ")+to_string(info.seen)+(job.quick?" / 6":"")+
         tr("       Trafienia   ","       Matches   ")+to_string(info.hits));
    text(950,307,25,mint,to_string(seconds)+" s");
    box(70,342,1100,10,card);
    if(job.quick) box(70,342,int(1100*info.seen/6),10,mint);
    else box(70+int(armTicksToNs(now-job.started)/3000000%930),342,160,10,mint);
    text(70,421,21,mint,phaseName(info.phase));
    text(70,465,20,white,info.path,1120);
    if(job.cancel){
        text(70,542,20,amber,timedOut?tr("Limit czasu. Oczekiwanie na zakończenie odczytu.","Timeout. Waiting for the current read."):
             tr("Anulowanie po zakończeniu bieżącego odczytu…","Cancelling after the current read…"));
        if(idle>=10)text(70,605,19,white,tr("Jeżeli odczyt nie odpowiada, zamknij aplikację przez HOME.","If the read is stuck, close the app via HOME."));
    }else{
        if(idle>=3)text(70,542,20,amber,tr("Brak postępu od ","No progress for ")+to_string(idle)+" s");
        text(70,605,21,muted,tr("B   Anuluj","B   Cancel"));
    }
}
void startScan(bool fromMod){
    auto id=games[pos].id;
    overlay=fromMod;
    if(!overlay&&id!=host){
        note=tr("Uruchom tę grę z R, aby skanować jej RomFS. X sprawdza mod na SD.",
                "Hold R when launching this game to scan its RomFS. X scans the SD mod.");return;
    }
    result={};
    base=overlay?content(id):"game:/";
    job.quick=overlay && id==0x010048701995E000ULL && games[pos].mod && !(padGetButtons(&pad)&HidNpadButton_R);
    job.cancel=false;job.done=false;job.error=0;job.errorText.clear();
    job.started=armGetSystemTick();
    job.report(Phase::Init,0,0,"");
    auto title=overlay?tr("Skanowanie moda na SD","Scanning SD mod"):tr("Skanowanie RomFS gry startowej","Scanning host RomFS");
    Thread worker{};
    Result rc=threadCreate(&worker,scanWorker,nullptr,nullptr,0x40000,0x2D,-2);
    if(R_SUCCEEDED(rc)){
        rc=threadStart(&worker);
        if(R_FAILED(rc))threadClose(&worker);
    }
    if(R_FAILED(rc)){reports::error("scan.thread",hexid(rc),hexid(games[pos].id),games[pos].version);note="Thread  0x"+hexid(rc).substr(8);return;}
    u64 lastFrame=0;
    bool timedOut=false;
    while(!job.done.load(std::memory_order_acquire)){
        if(!appletMainLoop()){quit=true;job.cancel=true;break;}
        padUpdate(&pad);
        auto keys=padGetButtonsDown(&pad);
        if(keys&HidNpadButton_Plus){quit=true;job.cancel=true;break;}
        if(keys&HidNpadButton_B){job.cancel=true;lastFrame=0;}
        auto now=armGetSystemTick();
        if(!job.cancel&&armTicksToNs(now-job.read().tick)>15000000000ULL){
            job.cancel=true;timedOut=true;lastFrame=0;
        }
        if(!lastFrame||armTicksToNs(now-lastFrame)>=100000000ULL){
            renderScan(title,timedOut);lastFrame=now;
        }
        svcSleepThread(12000000);
    }
    threadWaitForExit(&worker);
    threadClose(&worker);
    if(timedOut||(!job.cancel&&(result.stopped||R_FAILED(job.error)||!job.errorText.empty()||result.errors)))
        reports::error(overlay?"scan.sd":"scan.romfs",
            string(timedOut?"timeout":result.stopped?"limit":"read")+" rc="+hexid(job.error)+
            " errors="+to_string(result.errors)+" "+job.errorText,hexid(games[pos].id),games[pos].version);
    if(job.cancel||result.stopped||!job.errorText.empty()||(R_FAILED(job.error)&&result.items.empty())){
        bool reachedLimit=result.stopped;
        back();
        if(timedOut)note=tr("Przekroczono czas odczytu. ","Read timed out. ")+string(job.read().path);
        else if(job.cancel)note=tr("Anulowano skan.","Scan cancelled.");
        else if(reachedLimit)note=tr("Skan osiągnął limit 50 000 ścieżek. Instalacja z okładki: B, potem A.","Scan reached 50,000 paths. To install, press B then A on the cover.");
        else if(!job.errorText.empty())note=job.errorText;
        else note=(overlay?"SD  0x":"RomFS  0x")+hexid(job.error).substr(8);
        return;
    }
    browsing=true;showAll=!result.hits;indexRow=0;
    if(!overlay && !result.hits)note=tr("Brak trafień. Y zapisze listę plików do analizy na PC.","No matches. Press Y to save the file list for analysis.");
    else if(job.quick && result.hits==0)note=tr("Nie znaleziono plików profilu. Wróć przez B i użyj R + X.","No profile files found. Go back with B and use R + X.");
    else if(job.quick)note=tr("Profil Luigiego   /   X   Kopia na SD     ZR   Wi-Fi     B, potem R + X   Pełny skan",
                          "Luigi profile   /   X   SD copy     ZR   Wi-Fi     B, then R + X   Full scan");
    if(R_FAILED(job.error))note="SD  0x"+hexid(job.error).substr(8);
}
string saveReport(){
    const auto& g=games[pos];
    const string dir=string(Home)+"/reports";
    const string fail=tr("Nie udało się zapisać raportu na SD.","Could not save report to SD.");
    if(!ensure(Home)||!ensure(dir))return fail;
    const string dest=dir+"/"+hexid(g.id)+"-"+hexid(armGetSystemTick())+".txt";
    const string temp=dest+".partial";
    if(exists(dest)||exists(temp))return fail;
    status(tr("Zapis listy plików","Saving file list"),hexid(g.id));
    FILE* file=fopen(temp.c_str(),"wb");
    if(!file)return fail;
    const bool ok=scan::inventory(file,result,hexid(g.id),g.version,overlay) &&
                  scan::inspectManifests(file,result,base);
    if(fclose(file)||!ok||rename(temp.c_str(),dest.c_str()))return fail;
    return "OK   "+dest;
}
string exportFolder(){
    string dir=string(Home)+(overlay?"/mods":"/exports");
    if(!ensure(Home)||!ensure(dir))return "SD error";
    string id=hexid(games[pos].id);
    string dest=dir+"/"+id;
    if(exists(dest)) dest+="-"+hexid(armGetSystemTick());
    string temp=dest+".partial";
    if(mkdir(temp.c_str(),0777))return "SD error";
    bool ok=true;
    for(size_t i=0;i<result.hits && ok;i++){
        const auto& item=result.items[i];
        if(i%20==0)status(tr("Eksport na kartę SD","Export to SD"),to_string(i+1)+" / "+to_string(result.hits),
                          item.path.substr(0,64),int(i*100/result.hits));
        if(i%10==0 && !proceed())return tr("Anulowano. Kopia w .partial.","Cancelled. Partial copy in .partial.");
        string rel=(overlay?"":"romfs/")+item.path;
        for(size_t j=0;j<rel.size();++j)
            if(rel[j]=='/'&&!ensure(temp+"/"+rel.substr(0,j))){ok=false;break;}
        if(ok)ok=copyMessage(base+item.path,temp+"/"+rel,item.size);
    }
    if(!ok||rename(temp.c_str(),dest.c_str()))return tr("Przerwano. Niepełna kopia w .partial.","Stopped. Incomplete copy in .partial.");
    return "OK   "+dest;
}
bool confirmPairing(const string& digits){
    const u64 start=armGetSystemTick();
    int previous=-1;
    // Ignore input carried over from before the comparison screen.
    padUpdate(&pad);
    bool released=false;
    while(proceed()){
        const u64 elapsed=armTicksToNs(armGetSystemTick()-start)/1000000000;
        if(elapsed>=60)return false;
        int left=60-int(elapsed);
        if(previous!=left){
            ScreenFrame frame;
            text(72,85,24,mint,"NX Translate     /     Wi-Fi");
            text(72,190,34,white,tr("Porównaj cyfry z oknem Studio","Compare these digits with Studio"));
            text(72,333,88,mint,digits.substr(0,3)+"  "+digits.substr(3));
            text(1000,308,24,muted,to_string(left)+" s");
            text(72,431,24,white,tr("Tylko jeśli oba ekrany pokazują ten sam kod, naciśnij A.",
                                     "Press A only if both screens show the same code."));
            text(72,480,21,muted,tr("Nie wpisuj kodu. Jeśli cyfry się różnią, anuluj.",
                                     "No typing required. Cancel if the digits differ."));
            text(72,617,23,mint,tr("A   Zatwierdź i wyślij        B   Anuluj","A   Confirm and send        B   Cancel"));
            previous=left;
        }
        if(!(padGetButtons(&pad)&HidNpadButton_A))released=true;
        if(released && (padGetButtonsDown(&pad)&HidNpadButton_A))return true;
        svcSleepThread(16000000);
    }
    return false;
}
string wifi(){
    using namespace bridge;
    if(!network){
        if(R_FAILED(socketInitializeDefault()))return "Socket init error";
        network=true;
    }
    if(R_FAILED(nifmInitialize(NifmServiceType_User)))return "NIFM error";
    u32 ip=0,mask=0,gateway=0,dns1=0,dns2=0;
    Result rc=nifmGetCurrentIpConfigInfo(&ip,&mask,&gateway,&dns1,&dns2);
    nifmExit();
    if(R_FAILED(rc)||!ip||!mask)return tr("Połącz konsolę z Wi-Fi.","Connect to Wi-Fi.");
    unsigned char random[48];
    if(R_FAILED(csrngInitialize()))return "RNG init error";
    rc=csrngGetRandomBytes(random,sizeof(random));csrngExit();
    if(R_FAILED(rc))return "RNG error";
    Socket listener{socket(AF_INET,SOCK_STREAM,0)};
    sockaddr_in server{};
    server.sin_family=AF_INET;
    server.sin_addr.s_addr=ip;
    server.sin_port=htons(46202);
    int reuse=1;
    if(listener.fd<0)return "TCP socket error";
    setsockopt(listener.fd,SOL_SOCKET,SO_REUSEADDR,&reuse,sizeof(reuse));
    if(bind(listener.fd,(sockaddr*)&server,sizeof(server))||listen(listener.fd,1))return "TCP 46202 error";
    char addr[32]={};
    inet_ntop(AF_INET,&server.sin_addr,addr,sizeof(addr));
    status(tr("Studio na PC   /   Odbierz Wi-Fi","PC Studio   /   Receive Wi-Fi"),
           string("IP   ")+addr+"      /      120 s",tr("Studio 0.5.3   •   Wpisz tylko IP","Studio 0.5.3   •   Enter IP only"));
    u64 start=armGetSystemTick();
    while(armTicksToNs(armGetSystemTick()-start)<120000000000ULL){
        if(!proceed())return tr("Anulowano.","Cancelled.");
        pollfd poller{listener.fd,POLLIN,0};
        int ready=poll(&poller,1,100);
        if(ready<0)return "TCP error";
        if(!ready)continue;
        sockaddr_in remote{};socklen_t n=sizeof(remote);
        Socket client{accept(listener.fd,(sockaddr*)&remote,&n)};
        if(client.fd<0||((remote.sin_addr.s_addr&mask)!=(ip&mask))) continue;
        timeval wait{8,0};
        if(setsockopt(client.fd,SOL_SOCKET,SO_SNDTIMEO,&wait,sizeof(wait))||
           setsockopt(client.fd,SOL_SOCKET,SO_RCVTIMEO,&wait,sizeof(wait)))return "TCP timeout setup error";
        bool ok=stream(client.fd,random,hexid(games[pos].id),base,result,overlay,confirmPairing,[](size_t i,size_t total){
            if(i%20==0)status("Wi-Fi   /   Studio",to_string(i+1)+" / "+to_string(total),"",i*100/total);
            return i%10!=0 || proceed();
        });
        sodium_memzero(random,sizeof(random));
        return ok?tr("Wysłano. Sprawdź zapis w Studio.","Sent. Check Studio."):
                  tr("Przerwano. Spróbuj ponownie przez ZR ze Studio 0.5.3.","Stopped. Retry with ZR and Studio 0.5.3.");
    }
    return tr("Czas minął. ZR otwiera nową sesję.","Expired. Use ZR for a new session.");
}
#include "batch_ui.hpp"
#include "installer_ui.hpp"
#include "online_ui.hpp"
string libraryReport(){
    string outcome=saveLibrary();
    if(outcome==tr("Nie udało się zapisać biblioteki.","Could not save library."))reports::error("library.write");
    return outcome;
}

#include "library.hpp"
void drawResults(){
    ScreenFrame frame;
    auto count=showAll?result.items.size():result.hits;
    text(44,59,28,white,games[pos].name,790);
    text(880,57,22,mint,overlay?"SD   /   MOD":"RomFS   /   HOST");
    text(44,108,20,muted,tr("Trafienia   ","Matches   ")+to_string(result.hits)+" / "+to_string(result.items.size())+
        "      "+to_string((result.bytes+1023)/1024)+" KiB     "+tr("Pominięte   ","Skipped   ")+to_string(result.skipped)+
        tr("    Błędy   ","    Errors   ")+to_string(result.errors));
    text(970,108,19,mint,showAll?tr("Wszystkie pliki","All files"):tr("Kandydaci","Candidates"));
    int first=indexRow/9*9;
    for(int i=first;i<first+9 && i<int(count);i++){
        auto& f=result.items[i];
        int top=133+(i-first)*48;
        box(44,top,1192,44,i==indexRow?active:card);
        text(60,top+29,17,f.match?mint:muted,f.kind.empty()?"-":f.kind);
        text(177,top+29,18,white,f.path,886);
        text(1070,top+29,17,muted,to_string((f.size+1023)/1024)+" KiB");
    }
    if(!count)text(44,200,25,white,tr("Brak wyników.","No results."));
    else text(44,598,17,muted,to_string(indexRow+1)+" / "+to_string(count)+"    "+result.items[indexRow].path);
    text(44,641,18,amber,note.empty()?tr("X i ZR obejmują wszystkie trafienia. Lista nie potwierdza języka.","X and ZR cover all matches. File paths alone cannot confirm language."):note);
    text(44,694,19,white,tr("X   Kopia na SD     ZR   Wi-Fi     Y   Raport na SD     ZL   Filtr     ← / →   Strona     B   Wróć",
                             "X   Copy to SD     ZR   Wi-Fi     Y   SD report     ZL   Filter     ← / →   Page     B   Back"));
}
void actions(u64 key){
    if(key&HidNpadButton_B){back();return;}
    if(key&HidNpadButton_Y){
        note=saveReport();
        if(!note.starts_with("OK"))reports::error("inventory.write","",hexid(games[pos].id),games[pos].version);
        return;
    }
    if(key&HidNpadButton_ZL){showAll=!showAll;indexRow=0;}
    int count=int(showAll?result.items.size():result.hits);
    if(key&HidNpadButton_AnyDown) ++indexRow;
    if(key&HidNpadButton_AnyUp) --indexRow;
    if(key&HidNpadButton_AnyRight) indexRow+=9;
    if(key&HidNpadButton_AnyLeft) indexRow-=9;
    indexRow=std::clamp(indexRow,0,std::max(0,count-1));
    if(key&(HidNpadButton_X|HidNpadButton_ZR)){
        if(!result.hits) note=tr("Brak plików do eksportu. Y zapisze raport.","No matches to export. Press Y to save a report.");
        else if(result.bytes>scan::MaxTotal || result.hits>scan::MaxFiles)
            note=tr("Limit 128 MiB lub 4096 plików. Y zapisze raport.","Over 128 MiB or 4096 files. Press Y to save a report.");
        else if(!overlay&&(exists(content(games[pos].id)+"romfs")||exists(content(games[pos].id)+"ZeldaPL")))
            note=tr("Mod na SD. Wróć przez B i wybierz X, aby skopiować mod.","Mod on SD. Go back with B and select X to copy the mod.");
        else if(key&HidNpadButton_X){
            note=exportFolder();
            if(!note.starts_with("OK")&&!note.starts_with("Anulowano")&&!note.starts_with("Cancelled"))
                reports::error("export.sd",note,hexid(games[pos].id),games[pos].version);
        }else{
            note=wifi();
            if(!note.starts_with("Wysłano")&&!note.starts_with("Sent.")&&!note.starts_with("Anulowano")&&!note.starts_with("Cancelled"))
                reports::error("studio.send",note,hexid(games[pos].id),games[pos].version);
        }
    }
}

void draw() {
    if(browsing){drawResults();return;}
    int first=pos/6*6;
    for(int i=first;i<std::min(first+6,int(games.size()));++i)
        fetch(games[i],i==pos);
    ScreenFrame frame;
    box(44,34,8,36,mint);
    text(68,64,32,white,"NX Translate");
    text(298,62,18,mint,string(nxver::Current)+"   /   ALPHA");
    text(917,60,18,muted,tr("SD + Wi-Fi    /    PL","SD + Wi-Fi    /    EN"));
    text(44,121,22,muted,tr("Biblioteka","Library")+"     "+to_string(games.size()));
    if(!games.empty()) {
        text(520,120,18,muted,to_string(pos+1)+"  /  "+to_string(games.size()));
        for(int i=first;i<std::min(first+6,int(games.size()));++i) {
            auto& g=games[i];
            int top=143+78*(i-first);
            box(44,top,568,70,i==pos?active:card);
            if(i==pos) box(44,top,5,70,mint);
            text(66,top+31,22,white,g.name,524);
            text(66,top+56,16,muted,hexid(g.id));
            if(g.managed) text(425,top+56,16,mint,"NX   /   MOD");
            else if(g.manual) text(425,top+56,16,mint,tr("PL   /   Ręczne","PL   /   Manual"));
            else if(g.ready) text(425,top+56,16,amber,"INBOX");
            else if(g.mod) text(425,top+56,16,mint,"SD   /   "+profile(g.id));
        }
        auto& g=games[pos];
        box(636,143,600,460,card);
        box(664,171,128,128,bg);
        if(!cover.empty()) {
            for(int j=0;j<128;++j) std::copy_n(cover.data()+j*128,128,pixels+(171+j)*stride+664);
        } else text(698,249,36,mint,"NX");
        text(816,207,24,white,g.name,390);
        text(816,245,19,muted,hexid(g.id));
        text(816,281,20,mint,g.version.empty()?"-":"v"+g.version);
        text(664,352,20,muted,tr("Format profilu","Profile format"));
        text(932,352,20,white,profile(g.id));
        text(664,401,20,muted,tr("Katalog moda","Mod folder"));
        text(932,401,20,g.mod?mint:muted,g.manual?tr("Ręczne PL","Manual PL"):g.mod?tr("Wykryto na SD","Detected on SD"):tr("Brak","None"));
        text(664,450,20,muted,tr("Gra startowa","Host game"));
        text(932,450,20,white,g.id==host?tr("Tak","Yes"):tr("Nie","No"));
        box(664,483,544,2,active);
        if(g.mod){
            text(664,530,21,mint,tr("X   Przeglądaj i eksportuj mod","X   Browse and export mod"),544);
            text(664,568,18,white,g.id==host?tr("A   Skanuj pliki gry (RomFS)","A   Scan game files (RomFS)"):
                 tr("Uruchom tę grę z R, aby skanować RomFS.","Hold R at game launch to scan RomFS."),544);
        }else{
            text(664,530,21,mint,g.id==host?tr("A   Skanuj pliki gry (RomFS)","A   Scan game files (RomFS)"):
                 tr("Uruchom tę grę, przytrzymując R.","Launch this game while holding R."),544);
            text(664,568,18,white,g.id==host?tr("X sprawdza tylko mody zainstalowane na SD.","X checks installed SD mods only."):
                 tr("W hbmenu otwórz NX Translate i naciśnij A.","Open NX Translate in hbmenu and press A."),544);
        }
    } else text(44,215,24,white,tr("Brak wpisów. Uruchom przez grę z R.","No records. Launch through a game with R."));
    text(44,645,20,amber,note.empty()?tr("R   Pobierz i spolszcz przez Wi-Fi       ZL   Spolszcz wszystkie z SD","R   Download and install via Wi-Fi       ZL   Install all from SD"):note);
    box(44,662,1192,1,card);
    text(44,698,17,white,tr("B Okładki   ↑ ↓ Wybierz   ← → Strona   R Wi-Fi   ZL SD   ZR Jedna   − Lista   Y Odśwież   L English   + Wyjdź",
        "B Covers   ↑ ↓ Select   ← → Page   R Wi-Fi   ZL SD   ZR Single   − List   Y Refresh   L Polski   + Exit"));
}
int main(int argc,char** argv) {
    if(argc>0&&argv&&argv[0])updater::launchedPath=argv[0];
    padConfigureInput(1,HidNpadStyleSet_NpadStandard);
    padInitializeDefault(&pad);
    PlFontData font{};
    if(R_FAILED(plInitialize(PlServiceType_User)) ||
       R_FAILED(plGetSharedFontByType(&font,PlSharedFontType_Standard)) ||
       FT_Init_FreeType(&library) || FT_New_Memory_Face(library,(FT_Byte*)font.address,font.size,0,&face) ||
       R_FAILED(framebufferCreate(&fb,nwindowGetDefault(),1280,720,PIXEL_FORMAT_RGBA_8888,2)) ||
       R_FAILED(framebufferMakeLinear(&fb))) return 1;
    installer::initCrypto();
    svcGetInfo(&host,InfoType_ProgramId,CUR_PROCESS_HANDLE,0);
    reports::start("sdmc:",updater::Current,hexid(armGetSystemTick()),hexid(host));
    nsStatus=nsInitialize();
    refresh();
    queueui::loadHomeCatalog();
    if(R_SUCCEEDED(nsStatus))gamebuild::collect();
    if(quit)games.clear();
    queueui::Library grid;
    grid.rebuild();
    bool dirty=true;
    while(!quit && appletMainLoop()) {
        padUpdate(&pad);
        u64 key=padGetButtonsDown(&pad);
        if(key&HidNpadButton_Plus) break;
        if(key) {
            dirty=true;
            note.clear();
            auto savedBefore=reports::saved,failedBefore=reports::failed;
            if(key&HidNpadButton_L) polish=!polish;
            if(browsing) actions(key);
            else if(grid.visible) grid.input(key);
            else if((key&HidNpadButton_B)&&!games.empty()){
                string id=hexid(games[pos].id);
                grid.rebuild();
                grid.focus(id);
                grid.visible=true;
            }
            else if(key&HidNpadButton_Y){refresh();queueui::rescan=true;}
            else if(key&HidNpadButton_Minus)note=libraryReport();
            else if(key&HidNpadButton_R)onlineMenu((padGetButtons(&pad)&HidNpadButton_B)!=0);
            else if(!games.empty()) {
                if(key&HidNpadButton_AnyDown) ++pos;
                if(key&HidNpadButton_AnyUp) --pos;
                if(key&HidNpadButton_AnyRight) pos+=6;
                if(key&HidNpadButton_AnyLeft) pos-=6;
                pos=std::clamp(pos,0,int(games.size())-1);
                if(key&HidNpadButton_ZL)batchMenu();
                else if(key&HidNpadButton_ZR){manageTranslation();queueui::changed.insert(hexid(games[pos].id));}
                else if(key&HidNpadButton_X)startScan(true);
                else if(key&HidNpadButton_A)startScan(false);
            }
            if(!quit&&reports::failed!=failedBefore)note+=tr(" • Błąd zapisu raportu"," • Report write failed");
            else if(!quit&&reports::saved!=savedBefore)note+=tr(" • Raport na SD"," • Report saved");
        }
        if(dirty && !quit) {
            if(grid.visible)grid.drawGrid();
            else draw();
            dirty=false;
        }
        svcSleepThread(16000000);
    }
    back();
    if(network)socketExit();
    if(R_SUCCEEDED(nsStatus)) nsExit();
    framebufferClose(&fb);
    FT_Done_Face(face);
    FT_Done_FreeType(library);
    plExit();
    return 0;
}
