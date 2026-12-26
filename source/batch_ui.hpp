#pragma once
#include "batch.hpp"
#include "reports.hpp"
#include "compatibility.hpp"
namespace queueui {
using batch::State;
using batch::Item;
using List=vector<Item>;
inline std::set<string> changed;
inline bool rescan=false;
inline void changedGame(const string& id){
    changed.insert(id);
#ifdef __SWITCH__
    for(auto& g:games)if(hexid(g.id)==id){
        g.mod=exists(content(g.id)+"romfs")||exists(content(g.id)+"ZeldaPL");
        g.managed=g.mod&&exists(content(g.id)+"nxt.txt");
        g.ready=exists(batch::inbox("sdmc:",id)+"/nxt.txt");
        g.manual=false;
        break;
    }
#endif
}
inline string label(State s){
    switch(s){
    case State::Trial:return tr("Próba","Trial");
    case State::Ready:return tr("Gotowe","Ready");
    case State::Update:return tr("Aktualizacja","Update");
    case State::Installed:return tr("Zainstalowano (NX)","Installed (NX)");
    case State::Unknown:return tr("Nieznana wersja","Version unknown");
    case State::Version:return tr("Inna wersja","Version mismatch");
    case State::External:return tr("Wgrano ręcznie","Manual install");
    case State::Occupied:return tr("Zajęty folder gry","Occupied folder");
    case State::Language:return tr("Inny język","Other language");
    case State::Invalid:return tr("Błąd manifestu","Invalid manifest");
    case State::Absent:return tr("Brak instalacji / NS","Not installed / NS");
    case State::WonderManaged:return tr("IPS PL (NX)","PL IPS (NX)");
    case State::WonderOld:return tr("Inna wersja IPS","Old IPS version");
    case State::WonderConflict:return tr("Konflikt IPS","IPS conflict");
    case State::ImportReady:return tr("Własny IPS na SD","Custom IPS on SD");
    case State::ImportActive:return tr("Własny IPS (NX)","Custom IPS (NX)");
    case State::ImportOld:return tr("Stary IPS (NX)","Old IPS (NX)");
    case State::ImportConflict:return tr("Sprawdź własny IPS","Check custom IPS");
    case State::ConfigHost:return tr("PL • uruchom z R","PL • launch with R");
    case State::ConfigReady:return tr("PL • test offline","PL • offline test");
    case State::ConfigActive:return tr("PL • ustawienia NX","PL • NX settings");
    case State::ConfigConflict:return tr("Inny mod / konflikt","Mod conflict");
    case State::LocalReady:return tr("Gotowe na SD","Ready on SD");
    case State::LocalMissing:return tr("Wymaga paczki SD","SD pack needed");
    case State::LocalVersion:return tr("Inna wersja gry","Version mismatch");
    case State::LocalConflict:return tr("Sprawdź pliki SD","Check SD files");
    case State::LocalManual:return tr("Wgrano ręcznie","Manual install");
    case State::LocalActive:return tr("Wgrano z SD (NX)","SD install (NX)");
    case State::LocalRecover:return tr("Cofnij paczkę","Undo this pack");
    case State::LocalUpdate:return tr("Aktualizacja PL","PL pack update");
    case State::LocalSkipped:return tr("Pominięto skan","Scan skipped");
    case State::WonderVersion:return tr("PL • sprawdź wersję","PL • check version");
    case State::WonderPatch:return tr("PL • wymagany IPS","PL • IPS required");
    case State::WonderDetected:return tr("Wykryto IPS PL","PL IPS detected");
    case State::OfficialCheck:return tr("PL do sprawdzenia","Check Polish support");
    case State::Official:return tr("Oficjalne PL","Official PL");
    case State::PackDetected:return tr("Wykryto DLC PL","PL DLC detected");
    case State::PackAvailable:return tr("Dostępne DLC PL","PL DLC available");
    case State::PackUnknown:return tr("DLC PL • sprawdź","Check PL DLC");
    case State::NoCatalog:return tr("PL nieustalone","PL unverified");
    case State::Unchecked:return tr("Brak danych","No data");
    case State::Outside:return tr("Poza biblioteką","Not in library");
    case State::Inbox:return tr("Paczka w Inbox","Already in Inbox");
    case State::Done:return tr("Zainstalowano","Installed");
    case State::Failed:return tr("Błąd plików","File check failed");
    case State::Cancelled:return tr("Przerwano","Cancelled");
    case State::Storage:return tr("Błąd karty SD","SD error");
    case State::Transfer:return tr("Błąd pobierania","Download failed");
    }
    return "-";
}
inline string sizeText(uint64_t bytes){
    return std::to_string((bytes+1048575)/1048576)+" MiB";
}
inline bool installed(u64 id){
    bool present=false;
    return R_SUCCEEDED(nsStatus)&&R_SUCCEEDED(nsIsAnyApplicationEntityInstalled(id,&present))&&present;
}
inline void drawList(const List& list,int cursor,int limit,const string& title,bool done,const string& detail){
    ScreenFrame frame;
    text(48,58,29,mint,title,780);
    text(980,56,22,white,to_string(cursor+1)+" / "+to_string(limit));
    text(48,105,20,muted,detail);
    for(int i=cursor/7*7;i<limit&&i<cursor/7*7+7;i++){
        const auto& row=list[i];
        int y=126+(i%7)*54;
        box(44,y,1190,50,i==cursor?active:card);
        bool eligible=row.state==State::Ready||row.state==State::Update;
        auto good=eligible||row.state==State::Done||row.state==State::Installed;
        text(59,y+33,20,row.state==State::Update?amber:(good?mint:amber),eligible&&!done?(row.selected?"[+]":"[ ]"):"·");
        text(110,y+33,21,white,row.game,525);
        text(644,y+33,18,muted,row.state==State::Outside?"-":row.version.empty()?"?":row.version,137);
        text(788,y+33,18,muted,sizeText(row.bytes),116);
        text(932,y+33,20,row.state==State::Update?amber:(good?mint:amber),done&&eligible?tr("Pominięto","Skipped"):label(row.state),295);
    }
    auto& row=list[cursor];
    string relText=row.state==State::Update&&!row.installedRelease.empty()?
        row.installedRelease+" -> "+row.release:row.release;
    text(48,546,20,white,row.id+"    /    "+row.author+"    /    "+relText,1160);
    text(48,584,19,muted,tr("Wymagana wersja gry   ","Game version required   ")+row.versions,1160);
    text(48,626,19,amber,done?tr("Cofanie z okładki gry: X, potem ZR i A.",
        "To undo, press X on the game cover, then ZR and A."):
        tr("Zamknij gry. Instaluj tylko zaufane paczki. B przerywa kolejne instalacje.",
        "Close games. Install trusted files only. B stops remaining installations."));
    text(48,685,20,mint,done?tr("↑ ↓   Wybierz       B   Wróć","↑ ↓   Select       B   Back"):
        tr("↑ ↓   Wybierz       X   Zmień zaznaczenie       A   Instaluj zaznaczone       B   Wróć",
           "↑ ↓   Select       X   Toggle       A   Install selected       B   Back"));
}
inline bool dialog(List& list,const string& title,const string& summary="",const string& extra=""){
    bool done=!summary.empty(),dirty=true;
    int own=int(std::count_if(list.begin(),list.end(),[](const auto& r){return r.state!=State::Outside;}));
    int limit=own?own:int(list.size());
    int cursor=0,count=0;
    while(appletMainLoop()){
        if(dirty){
            uint64_t bytes=0;
            count=0;
            for(auto& row:list)if(row.selected){count++;bytes+=row.bytes;}
            string tail=own<int(list.size())&&own>0?(limit==own?tr("      Y   Cały katalog","      Y   Full catalog"):
                 tr("      Y   Moje gry","      Y   My games")):
                 (extra.empty()?tr("      •      Tylko zgodne wersje PL","      •      Exact PL matches only"):"      •      "+extra);
            drawList(list,cursor,limit,title,done,done?summary:
                tr("Zaznaczono  ","Selected  ")+to_string(count)+" / "+to_string(limit)+
                "      •      "+sizeText(bytes)+tail);
            dirty=false;
        }
        padUpdate(&pad);
        auto key=padGetButtonsDown(&pad);
        if(key&HidNpadButton_B)return false;
        if(key&HidNpadButton_Plus){quit=true;return false;}
        if(key&HidNpadButton_AnyDown)cursor++;
        if(key&HidNpadButton_AnyUp)cursor--;
        if(key&HidNpadButton_AnyRight)cursor+=7;
        if(key&HidNpadButton_AnyLeft)cursor-=7;
        if((key&HidNpadButton_Y)&&own>0)limit=limit==own?int(list.size()):own;
        cursor=std::clamp(cursor,0,limit-1);
        auto& row=list[cursor];
        if(!done&&(key&HidNpadButton_X)&&(row.state==State::Ready||row.state==State::Update))row.selected=!row.selected;
        else if(!done&&count&&(key&HidNpadButton_A))return true;
        dirty=key!=0;
        svcSleepThread(16000000);
    }
    quit=true;return false;
}
inline string trialAction(const Item& row){
    return row.versions=="-"?tr("A   Instalacja próbna","A   Trial installation"):
        tr("A   Spróbuj mimo wersji","A   Try other version");
}
inline bool confirmTrial(const Item& row,bool local=false){
    if(!batch::canTry(row))return false;
    {
        ScreenFrame frame;
        const bool unknown=row.versions=="-";
        text(56,73,28,amber,unknown?tr("Próba bez potwierdzonej wersji","Trial without a confirmed version"):
                                      tr("Próba na innej wersji gry","Try a different game version"));
        text(56,145,30,white,row.game,1160);
        text(56,192,19,muted,row.id+"    /    "+row.author+"    /    "+row.release,1160);
        text(56,262,24,white,tr("Twoja gra","Your game"));
        text(470,262,24,amber,row.version,680);
        text(56,308,24,white,tr("Wersja podana przez autora","Version listed by author"));
        text(470,308,24,unknown?amber:mint,unknown?tr("Brak dokładnej wersji","Exact version unknown"):row.versions,680);
        if(auto info=compatibility::lookup(row))
            text(56,350,21,amber,tr(info->pl,info->en),1150);
        text(56,389,22,amber,tr("Gra może się nie uruchomić, zamknąć lub wyświetlać błędne teksty.",
                                 "The game may fail to start, crash or display incorrect text."),1150);
        text(56,433,20,white,tr("Zamknij grę przed instalacją. Ta zgoda dotyczy tylko tej próby.",
                                 "Close the game first. This confirmation applies only to this attempt."),1150);
        text(56,494,20,muted,tr("Aby cofnąć, na okładce gry naciśnij X, potem ZR i potwierdź przyciskiem A.",
                                 "To undo, select the cover, press X, then ZR and confirm with A."),1150);
        if(local)text(56,542,19,amber,tr("Lokalny Inbox. Instaluj tylko paczki z zaufanego źródła.",
                                        "Local Inbox. Only install packages from a trusted source."),1150);
        box(56,583,1168,2,card);
        text(56,646,23,white,tr("B   Anuluj","B   Cancel"));
        text(487,646,23,amber,unknown?tr("X   Zainstaluj na próbę","X   Install as a trial"):
                                      tr("X   Zainstaluj mimo różnicy wersji","X   Install despite version mismatch"));
    }
    while(appletMainLoop()&&!quit){
        padUpdate(&pad);
        auto key=padGetButtonsDown(&pad);
        if(key&HidNpadButton_Plus){quit=true;return false;}
        if(key&HidNpadButton_B)return false;
        if(key&HidNpadButton_X)return true;
        svcSleepThread(16000000);
    }
    quit=true;return false;
}
// Asks first, then moves a mod from another source out of the game folder or
// back into it. The whole folder is renamed, so none of its files are changed.
inline bool moveOldMod(const string& id,const string& name,bool back,string& msg){
    const string sd="sdmc:";
    const string folder=back?installer::storedPath(sd,id,installer::storedLast(sd,id)):
        sd+"/atmosphere/contents/"+id;
    {
        ScreenFrame frame;
        text(64,84,26,back?mint:amber,back?tr("Przywrócić odłożony mod?","Restore the stored mod?"):
            tr("Odłożyć stary mod?","Set the old mod aside?"));
        text(64,175,34,white,name,1140);
        text(64,228,22,muted,id);
        text(64,300,22,white,tr("W folderze:   ","In the folder:   ")+installer::listing(folder,8),1140);
        text(64,362,21,white,back?tr("Cały folder wróci do atmosphere/contents i mod znów będzie działać.",
                "The whole folder returns to atmosphere/contents and the mod works again."):
            tr("Cały folder trafi do switch/NXTranslate/stored na karcie SD. Program nic z niego nie usuwa.",
                "The whole folder moves to switch/NXTranslate/stored on the SD card. Nothing in it is deleted."));
        text(64,404,21,white,back?tr("Możesz to zrobić także później: X → ZR na okładce gry.",
                "You can also do this later: X → ZR on the game's cover."):
            tr("Mody i cheaty z tego folderu nie będą działać, dopóki go nie przywrócisz.",
                "Mods and cheats from this folder stay off until you restore it."));
        if(!back)text(64,446,21,muted,tr("Przywracanie: cofnij spolszczenie przez X → ZR, a program zapyta o stary mod.",
            "To restore: undo the translation with X → ZR and the app will offer the old mod."));
        text(64,520,21,amber,tr("Zamknij grę przed zmianą.","Close the game before making changes."));
        text(64,615,23,back?mint:amber,back?tr("A   Przywróć        B   Nie teraz","A   Restore        B   Not now"):
            tr("A   Odłóż na bok        B   Anuluj","A   Set aside        B   Cancel"));
    }
    bool released=false;
    while(true){
        if(!proceed()){if(!back)msg=tr("Anulowano. Bez zmian.","Cancelled. No changes.");return false;}
        if(!(padGetButtons(&pad)&HidNpadButton_A))released=true;
        if(released&&(padGetButtonsDown(&pad)&HidNpadButton_A))break;
        svcSleepThread(16000000);
    }
    auto rc=back?installer::restoreMod(sd,id):installer::storeMod(sd,id);
    if(rc!=installer::Result::Success){
        reports::error(back?"mod.restore":"mod.store",to_string(int(rc)),id);
        msg=back?tr("Nie przywrócono moda. Sprawdź folder gry i kartę SD.","Mod not restored. Check the game folder and SD card."):
            tr("Nie przeniesiono folderu. Paczkę z NX Translate najpierw cofnij, a potem sprawdź kartę SD.",
               "Folder not moved. Undo NX Translate packages first, then check the SD card.");
        return false;
    }
    msg=back?tr("Przywrócono odłożony mod.","Stored mod restored."):
        tr("Odłożono stary mod. Folder gry jest wolny.","Old mod set aside. The game folder is free.");
    changedGame(id);
    return true;
}
inline bool offerStoredMod(const string& id,const string& name,string& msg){
    return installer::storedLast("sdmc:",id)>0&&moveOldMod(id,name,true,msg);
}
// Only return the manifest after an explicit X. movePackage compares it
// again immediately before verification, even when installing offline.
inline bool reviewInboxTrial(const string& id,const string& name,const string& version,
                             const string& zip,string& trial,string& msg){
    trial.clear();
    auto game=std::find_if(games.begin(),games.end(),[&](const Game& g){return hexid(g.id)==id;});
    auto row=batch::inspect("sdmc:",id,name,version,game!=games.end()&&installed(game->id));
    string raw;
    if(!batch::canTry(row)||zip!=row.zip||!installer::readManifest(batch::inbox("sdmc:",id),raw)||
       batch::hash(raw)!=row.manifest){
        msg=tr("Sprawdź instalację, wersję gry i folder moda.","Check installation, game version and mod folder.");
        return false;
    }
    if(!confirmTrial(row,true)){msg=tr("Anulowano.","Cancelled.");return false;}
    trial=std::move(raw);
    return true;
}
// Only explicitly checked catalog items reach this screen. No mutation or
// network transfer until every page has been reviewed and the last confirmed.
inline bool reviewGroup(List& list){
    size_t page=0;
    for(const auto& r:list)
        if(!r.selected||(!batch::canTry(r)&&r.state!=State::Ready&&r.state!=State::Update))return false;
    bool dirty=true;
    while(appletMainLoop()&&!quit){
        bool last=page+6>=list.size();
        if(dirty){
            ScreenFrame frame;
            text(52,70,28,amber,tr("Instalacja próbna • sprawdź wersje","Trial installation • review versions"));
            text(1060,70,20,white,to_string(page/6+1)+" / "+to_string((list.size()+5)/6));
            text(52,119,18,muted,tr("Gra","Game"));
            text(615,119,18,muted,tr("Twoja wersja","Your version"));
            text(840,119,18,muted,tr("Wymagana wersja","Required version"));
            for(size_t i=page;i<std::min(page+6,list.size());++i){
                auto& row=list[i];
                int y=134+int(i-page)*58;
                bool risk=batch::canTry(row);
                box(48,y,1180,54,card);
                text(59,y+34,20,white,row.game,530);
                text(615,y+34,19,white,row.version,205);
                text(840,y+34,19,risk?amber:mint,(risk?"!   ":"")+(
                    row.versions=="-"?tr("Nieznana","Unknown"):row.versions),360);
            }
            text(52,537,21,amber,tr("!   Niezgodna lub nieznana wersja. Gra może się zawiesić lub nie uruchomić.",
                "!   Other or unknown version. The game may crash or fail to launch."));
            text(52,577,19,white,tr("Zamknij gry. Zgoda dotyczy tylko tego wyboru. Cofanie z okładki przez X → ZR → A.",
                "Close games. Approval covers this selection only. Undo from the cover via X → ZR → A."));
            text(52,662,20,white,tr("B   Anuluj     ←   Wstecz","B   Cancel     ←   Back"));
            text(523,662,21,amber,last?tr("X   Akceptuję ryzyko i instaluję","X   Accept risk and install"):
                tr("→   Sprawdź kolejną stronę","→   Review next page"));
            dirty=false;
        }
        padUpdate(&pad);
        auto k=padGetButtonsDown(&pad);
        if(k&HidNpadButton_Plus){quit=true;return false;}
        if(k&HidNpadButton_B)return false;
        if(page&&(k&HidNpadButton_AnyLeft)){page-=6;dirty=true;}
        else if(!last&&(k&HidNpadButton_AnyRight)){page+=6;dirty=true;}
        else if(last&&(k&HidNpadButton_X)){
            for(auto& row:list)if(batch::canTry(row))row.state=State::Trial;
            return true;
        }
        svcSleepThread(16000000);
    }
    quit=true;return false;
}
template<class Source>
bool execute(Source& src,List& list,size_t matches,const string& title,const string& extra="",bool explicitSelection=false){
    if(list.empty()){note=src.emptyMessage();return false;}
    std::stable_partition(list.begin(),list.end(),[](auto& row){return row.selected;});
    for(const auto& row:list)if(row.state==State::Trial)return false;
    if(matches>list.size())return false;
    bool trial=std::any_of(list.begin(),list.end(),[](auto& r){return r.selected&&batch::canTry(r);});
    if(trial&&(!explicitSelection||matches!=list.size()))return false;
    if(trial&&list.size()>1){
        if(!reviewGroup(list))return false;
    }else if(trial){
        if(!confirmTrial(list.front()))return false;
        list.front().state=State::Trial;
    }else if(!dialog(list,title,"",extra))return false;
    list.resize(matches);
    if(!src.space(list)){reports::error("batch.space");note=tr("Za mało miejsca na SD lub błąd karty.","Not enough free space or SD error.");return false;}
    int total=0,current=0,ok=0,failed=0;
    for(auto& row:list)if(row.selected)total++;
    for(auto& row:list){
        if(!row.selected)continue;
        if(!proceed())break;
        current++;
        string heading=to_string(current)+" / "+to_string(total)+"    "+row.game;
        u64 last=0;
        auto report=[&](const string& phase,uint64_t bytes){
            if(!proceed())return false;
            auto now=armGetSystemTick();
            if(!last||armTicksToNs(now-last)>120000000ULL||bytes==row.bytes){
                int pct=int(std::min<uint64_t>(100,100*bytes/row.bytes));
                status(phase,heading,to_string(pct)+" %    /    "+sizeText(row.bytes),pct);
                last=now;
            }
            return true;
        };
        auto state=src.stage(row,report);
        bool staged=state==State::Ready;
        if(state==State::Ready)state=batch::install("sdmc:",row,[&](uint64_t bytes){
            return report(tr("Weryfikacja SHA-256","Checking SHA-256"),bytes);
        });
        changedGame(row.id);
        row.state=state;
        if(state==State::Cancelled)break;
        if(state==State::Done)ok++;else{
            ++failed;
            reports::error(staged?"batch.install":"batch.stage",label(state),row.id,row.version);
        }
        if(state==State::Storage||state==State::Transfer)break;
    }
    if(quit)return true;
    string summary=tr("Zainstalowano  ","Installed  ")+to_string(ok)+tr("     Pominięto  ","     Skipped  ")+
        to_string(list.size()-ok-failed)+tr("     Błędy  ","     Errors  ")+to_string(failed);
    if(trial&&ok&&list.size()==1)summary=tr("Zainstalowano na próbę. Aby cofnąć, na okładce wybierz X, potem ZR i A.",
                           "Trial installed. To undo, press X on the cover, then ZR and A.");
    dialog(list,tr("Podsumowanie","Summary"),summary);
    if(!quit)note=summary;
    return true;
}
template<class Source>
void run(Source& src){
    List list;
    std::set<string> visited;
    const string title=src.title();
    for(size_t i=0;i<games.size();i++){
        if(!proceed())return;
        if(i%12==0)status(title,tr("Sprawdzam bibliotekę","Checking library"),
            to_string(i+1)+" / "+to_string(games.size()),int(i*100/games.size()));
        auto& game=games[i];
        auto id=hexid(game.id);
        if(!installer::idValid(id)||!visited.insert(id).second||!src.contains(id))continue;
        game.loaded=false;game.version.clear();
        fetch(game,false);
        list.push_back(batch::inspect("sdmc:",id,game.name,game.version,installed(game.id),src.data(id)));
    }
    size_t matches=list.size();
    src.more(list,visited);
    execute(src,list,matches,title);
}
struct Local {
    string title(){return tr("Spolszcz wszystkie   /   SD","Install all   /   SD");}
    bool contains(const string& id){return !installer::missing(batch::inbox("sdmc:",id));}
    const string* data(const string&){return nullptr;}
    string emptyMessage(){return tr("Brak paczek dla Twoich gier w switch/NXTranslate/inbox/.",
                                    "No matching packages in switch/NXTranslate/inbox/.");}
    void more(List&,const std::set<string>&){}
    bool space(const List&){return true;}
    template<class Report> State stage(const Item&,Report){return State::Ready;}
};
}
inline void batchMenu(){
    queueui::Local source;
    queueui::run(source);
}
