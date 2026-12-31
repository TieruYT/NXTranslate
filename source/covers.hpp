#pragma once
#include "official.hpp"
#include "language_ips.hpp"
#include "ips_import.hpp"
#include "local_pl.hpp"
#include "special.hpp"
#include "test_plan.hpp"
namespace queueui {
constexpr int Columns=4,PageSize=Columns*2;
using Art=std::map<string,vector<u32>>;

inline vector<u32> artwork(const Item& row){
    // Use console metadata first. A local JPEG also works for titles outside
    // this library, without sending the user's library to an image service.
    auto game=std::find_if(games.begin(),games.end(),[&](const auto& g){return hexid(g.id)==row.id;});
    if(game!=games.end()){
        fetch(*game,true);
        if(!cover.empty())return cover;
    }
    if(!installer::idValid(row.id))return {};
    string path=string(Home)+"/covers/"+row.id+".jpg";
    struct stat st{};
    if(installer::info(path,st)||!S_ISREG(st.st_mode)||st.st_size<=0||st.st_size>512*1024)return {};
    FILE* f=fopen(path.c_str(),"rb");
    if(!f)return {};
    vector<u8> bytes(st.st_size);
    bool ok=fread(bytes.data(),1,bytes.size(),f)==bytes.size();
    fclose(f);
    if(!ok)return {};
    return decodeCover(bytes.data(),bytes.size());
}
inline int priority(State state){
    switch(state){
    case State::Ready:return 0;
    case State::Update:return 1;
    case State::ImportReady:case State::ConfigReady:case State::LocalReady:case State::LocalRecover:case State::LocalUpdate:case State::Inbox:return 2;
    case State::ImportActive:case State::ConfigActive:case State::LocalActive:case State::LocalManual:
    case State::WonderManaged:case State::WonderDetected:case State::Official:case State::PackDetected:
    case State::Installed:case State::External:return 3;
    case State::NoCatalog:case State::Unchecked:return 5;
    default:return 4;
    }
}
// Position on the list: translations that can be enabled now come first and
// official Polish comes last. With all=false the titles without a PL entry go
// to the very end instead, because the PL view shows only the rows before them.
inline int order(const Item& row,bool all=true){
    switch(row.state){
    case State::Ready:case State::LocalReady:case State::ImportReady:case State::ConfigReady:
    case State::WonderPatch:return 0;
    case State::LocalMissing:{
        auto p=special::find(row.id,row.version);
        return p&&special::hasWifi(*p)?0:2;
    }
    case State::Update:case State::LocalUpdate:case State::LocalRecover:case State::WonderOld:case State::ImportOld:case State::Inbox:return 1;
    case State::Absent:case State::OfficialCheck:return 4;
    case State::Official:return all?7:5;
    default:break;
    }
    int group=priority(row.state);
    return group==5?6:group==3?3:2;
}
inline void orderLibrary(List& rows,bool all=true){
    std::stable_sort(rows.begin(),rows.end(),[all](const auto& a,const auto& b){
        int pa=order(a,all),pb=order(b,all);
        if(pa!=pb)return pa<pb;
        return std::lexicographical_compare(a.game.begin(),a.game.end(),b.game.begin(),b.game.end(),
            [](unsigned char l,unsigned char r){return std::tolower(l)<std::tolower(r);});
    });
}
inline u32 grey(u32 color){
    unsigned y=((color&255)*54+((color>>8)&255)*183+((color>>16)&255)*19)>>8;
    return (color&0xff000000u)|(y*0x010101u);
}
inline void tileArt(int x,int y,const Item& row,const vector<u32>& image){
    bool dim=row.state==State::NoCatalog;
    if(image.size()==128*128){
        for(int j=0;j<128;j++){
            auto from=image.data()+j*128;
            auto to=pixels+(y+j)*stride+x;
            if(dim)std::transform(from,from+128,to,grey);
            else std::copy_n(from,128,to);
        }
        return;
    }
    // A readable title monogram when the console has no icon for the game.
    unsigned seed=0;
    for(unsigned char c:row.id)seed=seed*31+c;
    constexpr int tones[]={RGBA8_MAXALPHA(47,76,122),RGBA8_MAXALPHA(74,61,119),
        RGBA8_MAXALPHA(29,91,103),RGBA8_MAXALPHA(115,59,80)};
    box(x,y,128,128,dim?grey(tones[seed%4]):u32(tones[seed%4]));
    box(x+12,y+12,26,4,dim?grey(muted):mint);
    string initials;
    bool start=true;
    for(unsigned char ch:row.game){
        if(start&&ch<128&&std::isalnum(ch))initials+=char(std::toupper(ch));
        start=(ch==' '||ch=='-'||ch==':');
        if(initials.size()==3)break;
    }
    text(x+11,y+79,30,white,initials.empty()?"NX":initials,113);
    text(x+12,y+113,14,dim?grey(muted):muted,row.id.substr(8),110);
}
inline u32 tone(State state){
    if(state==State::LocalReady)return mint;
    if(state==State::LocalActive||state==State::LocalManual)return sky;
    if(state==State::WonderManaged||state==State::WonderDetected||state==State::Official||state==State::PackDetected)return sky;
    if(state==State::Ready)return mint;
    if(state==State::External||state==State::Installed)return sky;
    if(state==State::Outside||state==State::Absent||priority(state)==5)return muted;
    return amber;
}
inline void drawTests(const List& rows,const plan::PresenceMap& map,const std::vector<size_t>& indices,
                      int cursor,bool all,bool saved,bool readyOnly=false){
    ScreenFrame frame;
    int first=cursor/PageSize*PageSize;
    text(44,59,28,mint,tr("Testy spolszczeń","Translation tests"));
    text(475,57,20,white,(readyOnly?tr("Gotowe do testów","Ready to test"):all?tr("Biblioteka","Library"):tr("Wybrane gry","Test group"))+"   /   "+to_string(indices.size()));
    if(indices.empty()){
        text(59,206,23,white,tr("Brak gier gotowych do testów.","No games ready to test."));
        text(59,686,20,mint,tr("X   Wybrane gry      B   Wróć","X   Test group      B   Back"));
        return;
    }
    text(1080,57,18,muted,to_string(cursor+1)+" / "+to_string(indices.size()));
    text(59,104,17,muted,tr("Gra","Game"));
    text(465,104,17,muted,tr("Wersja","Version"));
    text(615,104,17,muted,tr("Stan","Status"));
    text(875,104,17,muted,tr("Następny krok","Next step"));
    for(int i=first;i<std::min(first+PageSize,int(indices.size()));i++){
        const auto& r=rows[indices[i]];
        auto presence=plan::presence(map,r.id);
        int y=119+(i-first)*54;
        box(43,y,1194,50,i==cursor?active:card);
        text(59,y+32,19,white,r.game,390);
        text(465,y+32,18,white,r.version.empty()?"?":r.version,135);
        text(615,y+32,17,tone(r.state),plan::shortStatus(r),250);
        text(875,y+32,16,presence==plan::Presence::Installed?sky:amber,plan::nextStep(r,presence),350);
    }
    const auto& r=rows[indices[cursor]];
    const auto& build=gamebuild::get(r.id);
    text(45,582,17,white,r.id+"   /   "+(build.build.empty()?build.detail:"Build ID  "+build.build),1160);
    text(45,622,17,saved?mint:amber,saved?tr("Raport na SD • switch/NXTranslate/reports/tests-*.txt","Report on SD • switch/NXTranslate/reports/tests-*.txt"):
        tr("Nie zapisano pełnego raportu.","Full report not saved."),1160);
    box(42,642,1196,1,card);
    text(42,686,19,mint,tr("A   Pokaż okładkę","A   Show cover"));
    text(320,686,19,white,all?tr("Y   Wybrane gry","Y   Test group"):tr("Y   Biblioteka","Y   Library"));
    text(535,686,18,sky,readyOnly?tr("X   Wybrane gry","X   Test group"):tr("X   Gotowe do testów","X   Ready to test"));
    text(805,686,17,white,tr("ZL / ZR   Strona","ZL / ZR   Page"));
    text(1010,686,19,white,tr("B   Wróć","B   Back"));
}
inline void drawCatalog(const List& rows,int cursor,int limit,int own,Art& art,int count,uint64_t total,bool home=false){
    int first=cursor/PageSize*PageSize,end=std::min(first+PageSize,limit);
    if(art.size()+size_t(end-first)>24)art.clear();
    for(int i=first;i<end;i++)if(!art.contains(rows[i].id)){
        art.emplace(rows[i].id,artwork(rows[i]));
    }
    ScreenFrame frame;
    box(42,34,6,30,mint);
    bool mine=own&&limit==own;
    if(home){
        text(64,60,29,white,"NX Translate");
        text(282,58,18,mint,nxver::Current);
        text(414,58,21,white,(mine?tr("Gry z wpisem PL","PL listings"):tr("Moje gry","My games"))+"   /   "+to_string(limit));
        text(879,58,19,mint,tr("Gotowe  ","Ready  ")+to_string(count)+
             tr("     •     Wpisy PL  ","     •     PL entries  ")+to_string(own),360);
    }else{
        text(64,60,29,white,tr("Katalog spolszczeń","Translation catalog"));
        text(435,58,21,mint,(mine?tr("Moje gry","My games"):tr("Wszystkie","All games"))+"   /   "+to_string(limit));
        text(879,58,20,mint,tr("Wybrano  ","Selected  ")+to_string(count)+"    •    "+sizeText(total),360);
    }
    text(711,58,20,muted,to_string(first/PageSize+1)+"  /  "+to_string((limit+PageSize-1)/PageSize));
    for(int i=first;i<end;i++){
        auto& row=rows[i];
        int x=42+(i%Columns)*205,y=94+((i-first)/Columns)*244;
        if(i==cursor)box(x-3,y-3,198,236,mint);
        box(x,y,192,230,i==cursor?active:card);
        tileArt(x+32,y+13,row,art.at(row.id));
        if(!home&&row.selected){
            box(x+146,y+9,34,30,mint);
            text(x+154,y+32,22,bg,"+");
        }
        text(x+12,y+174,18,row.state==State::NoCatalog?muted:white,row.game,168);
        text(x+12,y+207,15,tone(row.state),plan::shortStatus(row),170);
    }
    const auto& row=rows[cursor];
    box(875,94,363,474,card);
    text(895,130,16,muted,row.id);
    // Wrap at word boundaries without splitting UTF-8 bytes.
    string rest=row.game;
    for(int line=0;line<3&&!rest.empty();line++){
        auto split=rest.size()>23&&line<2?rest.rfind(' ',23):string::npos;
        if(split==string::npos&&rest.size()>23&&line<2){
            split=23;
            while(split>0&&(static_cast<unsigned char>(rest[split])&0xc0)==0x80)--split;
        }
        text(895,169+line*28,22,white,rest.substr(0,split),322);
        if(split==string::npos)break;
        rest.erase(0,split+(rest[split]==' '));
    }
    text(895,261,19,tone(row.state),plan::shortStatus(row),322);
    box(895,280,321,1,active);
    if(home&&plan::automatic(row)){
        text(895,312,17,mint,"MasaGratoR / FLiNSGM",320);
        text(895,353,18,white,row.version+"   /   English",320);
        text(895,397,17,sky,"Build ID   "+gamebuild::get(row.id).build.substr(0,16),320);
        text(895,442,16,amber,tr("Eksperymentalna łatka IPS","Experimental IPS patch"),320);
        text(895,482,16,white,tr("A   Sprawdź i włącz polski","A   Review and enable PL"),320);
    }else if(home&&(row.state==State::ImportReady||row.state==State::ImportConflict||
              row.state==State::ImportActive||row.state==State::ImportOld)){
        text(895,312,17,amber,tr("Łatka IPS na SD","IPS patch on SD"),320);
        text(895,353,18,white,row.version,320);
        text(895,397,17,sky,row.id,320);
        text(895,442,16,white,row.state==State::ImportConflict?tr("Sprawdź pliki i konflikty.","Check files and conflicts."):
            row.state==State::ImportReady?tr("Zweryfikuj źródło i Build ID.","Verify origin and Build ID."):tr("A   Wyłącz łatkę","A   Disable patch"),320);
        text(895,482,16,muted,gamebuild::get(row.id).build.substr(0,20),320);
    }else if(auto cfg=localpl::find(row.id);home&&cfg&&row.manifest.empty()&&
              row.state!=State::WonderVersion&&row.state!=State::WonderPatch&&
              row.state!=State::WonderDetected&&row.state!=State::WonderManaged&&
              row.state!=State::WonderOld&&row.state!=State::WonderConflict){
        bool verified=localpl::verifiedUnity(row.id,row.version);
        text(895,312,17,verified?mint:amber,verified?tr("Przetestowano na Switchu","Tested on Switch"):
            tr("Eksperymentalne • offline","Experimental • offline"),320);
        text(895,350,18,white,row.version+(row.id=="01002FC00412C000"||row.id=="01006C100EC08000"?
            tr(" • sprawdź też PL w grze"," • check in-game PL"):""),320);
        text(895,387,16,sky,cfg->kind==localpl::Kind::Probe?"Data/*.assets (Unity)":cfg->kind==localpl::Kind::Oddworld?"global-metadata.dat":cfg->path,320);
        bool hostNeeded=row.state==State::ConfigHost,activeConfig=row.state==State::ConfigActive;
        text(895,428,17,white,hostNeeded?tr("Uruchom tę grę z R,","Hold R launching this game,"):
            activeConfig?tr("Ustawienia NX aktywne.","NX settings enabled."):
            row.state==State::ConfigReady?tr("A sprawdzi plik gry.","A checks the game file."):
            tr("Folder gry jest chroniony.","Game folder protected."),320);
        text(895,459,17,white,hostNeeded?tr("potem otwórz NX Translate.","then open NX Translate."):
            tr("Oryginał pozostaje bez zmian.","Original stays unchanged."),320);
        text(895,505,16,muted,verified?"Unity • EN / PL • offline":cfg->kind==localpl::Kind::Loc8?
            "UbiArt • EN / PL • offline":cfg->kind==localpl::Kind::Probe?
            tr("Test tabeli EN / PL • Unity","EN / PL table probe • Unity"):"@masagrator / FLiNSGM",320);
    }else if(auto p=special::find(row.id,row.version);home&&p&&row.manifest.empty()){
        text(895,312,17,muted,tr("Gra   /   wymagana wersja","Game   /   required version"),320);
        text(895,342,20,white,(row.version.empty()?"—":row.version)+"   /   "+(row.versions.empty()?string(p->version):row.versions),320);
        text(895,387,18,sky,string(p->author)+"   /   "+p->release,320);
        text(895,418,17,white,*p->label?string(p->label):*p->ipsName?"RomFS + IPS":"ZeldaPL + ExeFS",320);
        string hint=row.state==State::LocalManual?tr("Ręczna instalacja. Tylko odczyt.","Manual install. Read only."):
            row.state==State::LocalConflict?tr("Konflikt lub niepełne pliki.","Conflicting or incomplete files."):
            row.state==State::LocalVersion?tr("Wymagana dokładna wersja.","Exact version required."):
            row.state==State::LocalRecover&&!row.version.empty()&&!row.versions.empty()&&row.version!=row.versions?
                tr("Inna wersja gry. Cofnij paczkę.","Game version changed. Undo pack."):
            row.state==State::LocalRecover?tr("Cofnij przed startem gry.","Roll back before playing."):
            row.state==State::LocalActive?tr("Cofanie zachowa paczkę na SD.","Undo keeps the package on SD."):
            row.state==State::LocalUpdate?tr("A   Aktualizuj PL (Wi-Fi)","A   Update PL (Wi-Fi)"):
            row.state==State::LocalReady&&row.id==special::Noire?tr("A   Sprawdź i zainstaluj","A   Verify and install"):
            row.state==State::LocalReady?tr("Zweryfikowano pliki na SD.","SD files verified."):
            row.state==State::LocalSkipped?tr("Odśwież bibliotekę.","Refresh the library."):
            row.state==State::LocalMissing&&special::hasWifi(*p)?tr("A   Pobierz i włącz PL (Wi-Fi)","A   Download & install (Wi-Fi)"):
            tr("Lokalna paczka z PC","Local package from PC");
        bool wifi=row.state==State::LocalMissing||row.state==State::LocalUpdate;
        text(895,472,16,wifi&&special::hasWifi(*p)?mint:white,hint,320);
        text(895,507,16,muted,wifi&&special::hasWifi(*p)?"Wi-Fi • "+sizeText(p->bytes):"switch/NXTranslate/special/",320);
    }else if(official::known(row.state)){
        text(895,315,16,muted,tr("Wersja gry","Game version"));
        text(895,344,20,white,row.version.empty()?"—":row.version,320);
        auto profile=language::find(row.id,row.version);
        if(row.id=="010015100B514000"||(profile&&row.state!=State::PackDetected&&
            row.state!=State::PackUnknown&&row.state!=State::PackAvailable)){
            bool verified=row.id=="0100DBF01000A000"||row.id=="0100416004C00000"||
                (row.id=="0100F28011892000"&&row.version=="1.0.12");
            bool embedded=profile&&language::offline(*profile);
            bool tested=verified||row.id=="010029B0118E8000";
            text(895,390,17,tested?mint:sky,tested?tr("Przetestowano na Switchu • offline","Verified on Switch • offline"):
                 tr("Polski w grze • IPS @masagrator","Built-in PL • IPS by @masagrator"),320);
            text(895,424,17,white,profile?tr("Gra ","Game ")+profile->version:tr("Gra 1.1.0, 1.2.0 lub 1.2.1","Game 1.1.0, 1.2.0 or 1.2.1"),320);
            string hint=row.state==State::WonderVersion?tr("Brak łatki dla tej wersji.","No patch for this version."):
                row.state==State::WonderDetected?tr("Wgrano ręcznie. Bez zmian.","Manual install. Read only."):
                row.state==State::WonderManaged?tr("Łatka aktywna na SD.","Patch active on SD."):
                row.state==State::WonderOld?tr("Najpierw cofnij starą łatkę.","Undo the old patch first."):
                row.state==State::WonderConflict?tr("Sprawdź pliki IPS na SD.","Check IPS files on SD."):
                (profile&&!embedded)?tr("Pierwsze pobranie przez Wi-Fi.","First download via Wi-Fi."):
                tr("Dostępna w aplikacji offline.","Included in the app offline.");
            text(895,458,17,white,hint,320);
            text(895,492,16,muted,verified?"masagrator / FLiNSGM":profile?"masagrator / PLSwitchPatches":"Graj Po Polsku",320);
            if(row.id=="0100416004C00000")
                text(895,524,16,amber,tr("Z DNS-MITM uruchom w trybie samolotowym.","With DNS-MITM launch in Airplane Mode."),320);
        }else if(row.state==State::OfficialCheck){
            text(895,394,18,amber,tr("Sprawdź wersję na Switchu 1","Check Switch 1 support"),320);
            text(895,433,17,white,tr("Dane o wydaniu są niepewne.","Edition details are uncertain."),320);
            text(895,469,16,muted,tr("Sprawdź język w opcjach gry.","Check in-game settings."),320);
        }else if(row.state==State::Official){
            if(row.id=="01006E001823C000"){
                text(895,394,18,mint,tr("Oficjalny PL • w grze","Official PL • in-game"),320);
                text(895,433,16,white,tr("Extras -> Options ->","Extras -> Options ->"),320);
                text(895,465,16,white,tr("Language Settings -> Polski","Language Settings -> Polish"),320);
                text(895,503,15,muted,tr("Najpierw uruchom po angielsku.","Start in English first."),320);
            }else{
                text(895,394,18,sky,tr("Polski od wydawcy","Publisher supports Polish"),320);
                text(895,433,17,white,tr("Sprawdź język w opcjach gry.","Check in-game settings."),320);
                text(895,469,16,muted,tr("Może wymagać aktualizacji.","A game update may be needed."),320);
            }
        }else{
            text(895,394,18,sky,tr("Oficjalny pakiet polski","Official Polish pack"),320);
            text(895,433,17,white,row.state==State::PackDetected?
                tr("Dane dodatku są na konsoli.","Add-on data found locally."):
                row.state==State::PackUnknown?tr("Nie można odczytać listy DLC.","Could not read the DLC list."):
                tr("Nie wykryto pakietu PL.","Polish pack not detected."),320);
            text(895,469,16,muted,tr("Sprawdź język w opcjach gry.","Check in-game settings."),320);
            text(895,516,16,muted,tr("Pakiet spoza NX Translate.","Not managed by NX Translate."),320);
        }
    }else if(home&&priority(row.state)==5&&(row.id=="0100DBF01000A000"||row.id=="0100416004C00000"||
            row.id=="010007B010FCC000"||row.id=="01008D100D43E000")){
        text(895,315,16,muted,tr("Wersja gry","Game version"),320);
        text(895,344,20,white,row.version,320);
        if(row.id=="010007B010FCC000"){
            text(895,402,17,amber,tr("Brakuje plików PL w grze.","Polish files missing in game."),320);
            text(895,440,16,white,tr("Sama łatka IPS nie wystarczy.","An IPS alone is insufficient."),320);
        }else if(row.id=="01008D100D43E000"){
            text(895,402,17,amber,tr("Potrzebna paczka dla IV.","Requires a pack for IV."),320);
            text(895,440,16,white,tr("Łatka z III nie pasuje.","The patch for III is incompatible."),320);
        }else{
            const auto& scan=gamebuild::get(row.id);
            if(scan.detail.find("main-")!=string::npos){
                text(895,381,16,amber,tr("Potrzebny własny ExeFS/main","Your ExeFS/main is needed"),320);
                text(895,416,16,white,"switch/NXTranslate/exefs/",320);
                text(895,446,16,white,row.id+"/"+row.version+"/main",320);
                text(895,491,16,muted,tr("Oczekiwany początek Build ID","Expected Build ID prefix"),320);
                text(895,522,16,sky,gamebuild::expected(row.id,row.version),320);
            }else{
                text(895,378,16,amber,scan.build.empty()?tr("Nie odczytano Build ID","Build ID unavailable"):
                    "Build ID  "+scan.build.substr(0,16),320);
                text(895,408,16,white,scan.detail.starts_with("full-mode")?tr("Uruchom aplikację z R","Launch with R"):
                    tr("Brak dopasowania • zobacz raport","No match • see report"),320);
                text(895,440,16,white,"switch/NXTranslate/ips-import/",320);
                text(895,472,16,white,row.id+"/"+row.version+"/",320);
                text(895,505,16,amber,tr("Sprawdź Build ID łatki.","Check the patch Build ID."),320);
            }
        }
    }else if(priority(row.state)==5){
        text(895,315,16,muted,tr("Wersja gry","Game version"));
        text(895,344,20,white,row.version.empty()?"—":row.version,320);
        text(895,402,18,muted,row.state==State::NoCatalog?
             tr("Brak potwierdzenia języka PL.","Polish support unconfirmed."):
             tr("Katalog niedostępny.","Catalog unavailable."),320);
        text(895,442,18,sky,tr("R   Odśwież przez Wi-Fi","R   Refresh over Wi-Fi"),320);
    }else{
        text(895,315,16,muted,tr("Autorzy","Authors"));
        text(895,342,19,white,row.author,320);
        text(895,381,16,muted,tr("Wydanie   /   rozmiar","Release   /   size"));
        text(895,408,18,white,row.release+"   /   "+sizeText(row.bytes),320);
        text(895,447,16,muted,tr("Gra   /   wymagana wersja","Game   /   required version"));
        auto target=row.versions=="-"?tr("nieustalona","unknown"):row.versions;
        text(895,474,18,white,(row.version.empty()?"—":row.version)+"   /   "+target,320);
        const auto info=compatibility::lookup(row);
        const bool match=!row.version.empty()&&row.versions!="-"&&
            (","+row.versions+",").find(","+row.version+",")!=string::npos;
        bool test=batch::canTry(row);
        if(test||row.state==State::Installed||row.state==State::Ready||row.state==State::Outside){
            string detail=match?tr("Zgodna wg katalogu","Catalog version matches"):
                tr("Zgodność niepotwierdzona","Compatibility unconfirmed");
            u32 color=match?mint:amber;
            if(info){
                detail=tr(info->pl,info->en);
                if(info->kind==compatibility::Kind::Issue)color=RGBA8_MAXALPHA(255,132,126);
            }
            text(895,516,17,color,detail,320);
            if(row.id=="010079901C898000")text(895,541,16,amber,tr("Konsola i napisy • English","System and subtitles • English"),320);
            else if(test)text(895,541,16,muted,tr("R → Y • zaznacz przez X","R → Y • select with X"),320);
            else if(row.state==State::Installed)
                text(895,541,16,muted,tr("Cofnij przez X → ZR → A","Undo with X → ZR → A"),320);
            else if(row.state==State::Ready&&info)
                text(895,541,16,muted,tr("Zgodna wg katalogu","Catalog version matches"),320);
        }else if(row.state==State::Unknown&&row.installedRelease.empty()){
            text(895,516,17,amber,tr("Nie odczytano wersji gry.","Game version unavailable."),320);
        }else if(row.state==State::External){
            text(895,515,17,sky,tr("Pliki PL zgodne z katalogiem.","PL files match the catalog."),320);
            text(895,541,17,muted,tr("Tylko odczyt. Bez zmian na SD.","Read only. No SD changes."),320);
        }else if(row.state==State::Occupied){
            // Name both obstacles: a game update alone does not free the folder.
            if(!match&&row.versions!="-")
                text(895,500,16,amber,tr("Potrzebna gra w wersji ","Requires game version ")+row.versions,320);
            text(895,526,15,amber,tr("W folderze: ","In the folder: ")+row.blocking,320);
            text(895,551,16,white,home?tr("A odłoży te pliki na bok.","A sets these files aside."):
                tr("Odłóż je na okładce gry (A).","Set aside from the cover (A)."),320);
        }else if(row.state==State::Update)
            text(895,525,17,amber,tr("Zainstalowano   ","Installed   ")+row.installedRelease,320);
    }
    if(home){
        if(!note.empty())text(42,617,19,amber,note,1190);
        else{
            text(42,617,18,muted,tr("D-pad   Wybierz      ZL / ZR   Strona","D-pad   Select      ZL / ZR   Page"));
            if(own&&own<int(rows.size()))text(462,617,18,sky,mine?tr("Y   Wszystkie gry","Y   All games"):tr("Y   Tylko z wpisem PL","Y   PL entries only"));
            text(824,617,18,muted,tr("B   Testy      L   English      +   Wyjdź","B   Tests      L   Polski      +   Exit"));
        }
        box(42,642,1196,1,card);
        text(42,686,20,batch::canTry(row)?amber:mint,batch::canTry(row)?trialAction(row):
              plan::automatic(row)?tr("A   Testuj polski","A   Test Polish"):
              row.state==State::ImportReady?tr("A   Sprawdź własny IPS","A   Review custom IPS"):
              (row.state==State::ImportActive||row.state==State::ImportOld)?tr("A   Cofnij IPS","A   Undo IPS"):
              row.state==State::ConfigReady?(localpl::verifiedUnity(row.id,row.version)?tr("A   Włącz polski","A   Enable Polish"):
                  tr("A   Spróbuj włączyć PL","A   Try enabling PL")):
              row.state==State::ConfigActive?tr("A   Cofnij ustawienia","A   Undo settings"):
              row.state==State::LocalReady?tr("A   Zainstaluj z SD","A   Install from SD"):
              (row.state==State::LocalActive||row.state==State::LocalRecover)?tr("A   Cofnij do SD","A   Undo to SD"):
              row.state==State::WonderPatch?tr("A   Włącz polski","A   Enable Polish"):
              (row.state==State::WonderManaged||row.state==State::WonderOld)?tr("A   Cofnij IPS","A   Undo IPS"):
              row.state==State::Ready?tr("A   Spolszcz grę","A   Install translation"):
              row.state==State::Occupied?tr("A   Odłóż stary mod","A   Set old mod aside"):
              (row.state==State::Update||row.state==State::LocalUpdate)?tr("A   Aktualizuj","A   Update"):tr("A   Szczegóły gry","A   Game details"),350);
        text(461,686,20,white,tr("X   Lista i narzędzia","X   List and tools"));
        text(883,686,20,white,tr("R   Panel Wi-Fi","R   Wi-Fi dashboard"));
        return;
    }
    text(42,617,19,muted,tr("D-pad   Wybierz       L / R   Strona","D-pad   Select       L / R   Page"));
    if(own&&own<int(rows.size()))text(540,617,19,sky,mine?tr("Y   Cały katalog","Y   Full catalog"):tr("Y   Moje gry","Y   My games"));
    box(42,642,1196,1,card);
    text(42,686,21,white,tr("X   Zaznacz / odznacz","X   Toggle"));
    text(431,686,21,!count&&batch::canTry(row)?amber:mint,!count&&batch::canTry(row)?
        trialAction(row):count?tr("A   Sprawdź zaznaczone","A   Review selection"):tr("A   Sprawdź wybraną grę","A   Review this game"));
    text(1080,686,21,white,tr("B   Wróć","B   Back"));
}
inline bool selectCatalog(List& rows,int own){
    if(rows.empty())return false;
    int cursor=0,limit=own?own:int(rows.size()),count=0;
    bool dirty=true;
    Art art;
    while(appletMainLoop()&&!quit){
        if(dirty){
            uint64_t bytes=0;
            count=0;
            for(auto& row:rows)if(row.selected){count++;bytes+=row.bytes;}
            drawCatalog(rows,cursor,limit,own,art,count,bytes);
            dirty=false;
        }
        padUpdate(&pad);
        auto k=padGetButtonsDown(&pad);
        if(k&HidNpadButton_B){for(auto& r:rows)r.selected=false;return false;}
        if(k&HidNpadButton_Plus){quit=true;return false;}
        if(k&HidNpadButton_AnyDown)cursor+=Columns;
        if(k&HidNpadButton_AnyUp)cursor-=Columns;
        if(k&HidNpadButton_AnyRight)cursor++;
        if(k&HidNpadButton_AnyLeft)cursor--;
        if(k&HidNpadButton_L)cursor-=PageSize;
        if(k&HidNpadButton_R)cursor+=PageSize;
        if((k&HidNpadButton_Y)&&own)limit=limit==own?int(rows.size()):own;
        cursor=std::clamp(cursor,0,limit-1);
        auto& item=rows[cursor];
        bool eligible=item.state==State::Ready||item.state==State::Update||batch::canTry(item);
        if((k&HidNpadButton_X)&&eligible)item.selected=!item.selected;
        else if((k&HidNpadButton_A)&&!count&&batch::canTry(item)){
            item.selected=true;
            return true;
        }else if((k&HidNpadButton_A)&&(count||eligible)){
            if(!count)item.selected=true;
            return true;
        }
        dirty=k!=0;
        svcSleepThread(16000000);
    }
    quit=true;return false;
}
}
