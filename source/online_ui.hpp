#pragma once
#include "download.hpp"
#include "covers.hpp"
#include "all_games.hpp"
namespace queueui {
inline uint64_t freeSdBytes(){
    s64 bytes=0;
    auto fs=fsdevGetDeviceFileSystem("sdmc");
    return fs&&R_SUCCEEDED(fsFsGetFreeSpace(fs,"/",&bytes))&&bytes>0?uint64_t(bytes):0;
}
inline string spaceLabel(uint64_t bytes){
    if(bytes>=1024ULL*1024*1024){
        uint64_t tenths=(bytes*10)/(1024ULL*1024*1024);
        return to_string(tenths/10)+"."+to_string(tenths%10)+" GiB";
    }
    return sizeText(bytes);
}
struct Online {
    feed::Config config;
    feed::Catalog catalog,names;
    string title(){return tr("Spolszcz wszystkie   /   Wi-Fi","Install all   /   Wi-Fi");}
    bool contains(const string& id){return catalog.contains(id);}
    const string* data(const string& id){return &catalog.at(id);}
    void more(List& list,const std::set<string>& known){
        List extra;
        for(auto& [id,data]:catalog){
            if(known.contains(id))continue;
            auto row=batch::inspect("sdmc:",id,names.at(id),"",false,&data);
            row.state=State::Outside;row.selected=false;
            extra.push_back(std::move(row));
        }
        std::sort(extra.begin(),extra.end(),[](auto& a,auto& b){return a.game<b.game;});
        list.insert(list.end(),extra.begin(),extra.end());
    }
    string emptyMessage(){return tr("Katalog pobrany. Brak paczek dla Twoich gier.",
                                    "Catalog received. No matching titles.");}
    bool space(const List& list){
        return freeSdBytes()>=feed::required(Home,list);
    }
    template<class Report> State stage(const Item& item,Report report){
        if(!installer::missing(batch::inbox("sdmc:",item.id)))return State::Inbox;
        string live="sdmc:/atmosphere/contents/"+item.id;
        if(item.state==State::Update){
            string prevRaw;installer::Package prev;
            if(!installer::managed("sdmc:",item.id,prevRaw,prev))return State::Occupied;
        }else if(!installer::available(live))return State::Occupied;
        uint64_t started=armGetSystemTick(),first=item.bytes;
        auto state=feed::download("sdmc:",config,item,[&](uint64_t bytes){
            first=std::min(first,bytes);
            uint64_t ms=armTicksToNs(armGetSystemTick()-started)/1000000ULL;
            string phase=tr("Pobieranie","Downloading");
            if(ms>500&&bytes>first){
                auto rate=(bytes-first)*1000/ms;
                if(rate)phase+="    "+to_string(rate/1024)+" KiB/s    ~"+to_string((item.bytes-bytes)/rate)+" s";
            }
            return report(phase,bytes);
        });
        if(state!=State::Ready)return state;
        return feed::unpack("sdmc:",item,catalog.at(item.id),[&](uint64_t bytes){
            return report(tr("Przygotowanie paczki","Preparing package"),bytes);
        });
    }
};
struct ManagedRow {
    string id,game,version,author,release,zip;
    uint64_t bytes=0;
    bool active=false,needsTrial=false;
};
inline bool confirmDeleteInbox(const ManagedRow& row){
    {
        ScreenFrame frame;
        text(64,84,26,amber,tr("Usuń paczkę z Inbox","Delete Inbox package"));
        text(64,175,34,white,row.game,1140);
        text(64,228,22,muted,row.id+"    /    "+row.author+"    /    "+row.release+"    /    "+sizeText(row.bytes));
        text(64,320,23,white,tr("Usunięta zostanie wyłącznie zweryfikowana kopia w switch/NXTranslate/inbox/.",
                                "Only the verified copy inside switch/NXTranslate/inbox/ will be removed."));
        text(64,368,21,muted,tr("Możesz ją później pobrać ponownie przez Wi-Fi.",
                                "You can download it again later via Wi-Fi."));
        text(64,615,23,amber,tr("A   Usuń z Inbox        B   Anuluj","A   Delete from Inbox        B   Cancel"));
    }
    bool released=false;
    while(true){
        if(!proceed())return false;
        if(!(padGetButtons(&pad)&HidNpadButton_A))released=true;
        if(released&&(padGetButtonsDown(&pad)&HidNpadButton_A))return true;
        svcSleepThread(16000000);
    }
}
inline void manageInstalledMenu(){
    string msg;
    int cursor=0;
    while(appletMainLoop()&&!quit){
        vector<ManagedRow> rows;
        for(auto& g:games){
            string id=hexid(g.id);
            installer::Package p;
            string raw;
            if(installer::managed("sdmc:",id,raw,p)){
                fetch(g,false);
                rows.push_back({id,g.name,g.version,p.author,p.release,p.zip,p.bytes,true});
            }
            if(installer::parse(batch::inbox("sdmc:",id),id,p)){
                fetch(g,false);
                rows.push_back({id,g.name,g.version,p.author,p.release,p.zip,p.bytes,false,!installer::supports(p,g.version)});
            }
        }
        if(rows.empty()){
            ScreenFrame frame;
            text(56,64,29,mint,tr("Zarządzaj spolszczeniami","Manage translations"));
            text(56,220,26,white,tr("Brak spolszczeń zarządzanych przez NX Translate ani paczek w Inbox.",
                                    "No NX Translate mods installed or waiting in Inbox."));
            if(!msg.empty())text(56,300,24,mint,msg,1160);
            text(56,640,21,muted,tr("B   Wróć","B   Back"));
            while(appletMainLoop()){
                padUpdate(&pad);
                auto k=padGetButtonsDown(&pad);
                if(k&HidNpadButton_Plus){quit=true;return;}
                if(k&HidNpadButton_B){if(!msg.empty())note=msg;return;}
                svcSleepThread(16000000);
            }
            return;
        }
        cursor=std::clamp(cursor,0,int(rows.size())-1);
        bool dirty=true;
        while(appletMainLoop()&&!quit){
            if(dirty){
                ScreenFrame frame;
                text(48,58,29,mint,tr("Zarządzaj spolszczeniami","Manage translations"));
                text(960,56,22,white,to_string(cursor+1)+" / "+to_string(rows.size()));
                text(48,105,20,muted,tr("Wolne miejsce na SD   ","Free SD space   ")+spaceLabel(freeSdBytes()));
                int first=cursor/7*7;
                for(int i=first;i<int(rows.size())&&i<first+7;++i){
                    const auto& r=rows[i];
                    int y=126+(i-first)*54;
                    box(44,y,1190,50,i==cursor?active:card);
                    text(62,y+33,19,r.active?sky:amber,r.active?"NX":"INBOX");
                    text(150,y+33,21,white,r.game,560);
                    text(730,y+33,18,muted,r.release,150);
                    text(890,y+33,18,muted,sizeText(r.bytes),110);
                    text(1010,y+33,19,r.active?sky:mint,r.active?tr("Aktywne","Active"):tr("W Inbox","In Inbox"),210);
                }
                const auto& sel=rows[cursor];
                text(48,546,20,white,sel.id+"    /    "+sel.author+"    /    "+sel.release,1160);
                text(48,595,19,amber,msg.empty()?tr("Zamknij grę przed cofnięciem lub instalacją spolszczenia.",
                                                    "Close the game before removing or installing a translation."):msg,1160);
                text(48,685,20,mint,sel.active?
                    tr("↑ ↓   Wybierz       A   Wycofaj do Inbox       B   Wróć",
                       "↑ ↓   Select       A   Move to Inbox       B   Back"):
                    tr("↑ ↓   Wybierz       A   Zainstaluj z Inbox       X   Usuń z Inbox       B   Wróć",
                       "↑ ↓   Select       A   Install from Inbox       X   Delete Inbox       B   Back"));
                dirty=false;
            }
            padUpdate(&pad);
            auto key=padGetButtonsDown(&pad);
            if(key&HidNpadButton_Plus){quit=true;return;}
            if(key&HidNpadButton_B)return;
            if(key&HidNpadButton_AnyDown){cursor=std::clamp(cursor+1,0,int(rows.size())-1);dirty=true;}
            if(key&HidNpadButton_AnyUp){cursor=std::clamp(cursor-1,0,int(rows.size())-1);dirty=true;}
            if(key&HidNpadButton_A){
                const auto sel=rows[cursor];
                bool undo=sel.active;
                string trial;
                if(sel.needsTrial&&!reviewInboxTrial(sel.id,sel.game,sel.version,sel.zip,trial,msg)){
                    dirty=true;
                    continue;
                }
                string act=undo?tr("Wycofywanie do Inbox","Moving to Inbox"):tr("Instalacja z Inbox","Installing from Inbox");
                u64 last=0;bool cancelled=false;
                auto rc=installer::movePackage("sdmc:",sel.id,sel.version,undo,sel.zip,[&](uint64_t bytes){
                    if(!proceed()){cancelled=true;return false;}
                    auto now=armGetSystemTick();
                    if(!last||armTicksToNs(now-last)>100000000ULL){
                        int pct=int(std::min<uint64_t>(100,bytes*100/std::max<uint64_t>(1,sel.bytes)));
                        status(act,sel.game,"SHA-256    "+to_string(pct)+" %",pct);
                        last=now;
                    }
                    return true;
                },trial.empty()?nullptr:&trial);
                if(!cancelled&&rc!=installer::Result::Success)
                    reports::error(undo?"inbox.undo":"inbox.install",to_string(int(rc)),sel.id,sel.version);
                if(cancelled)msg=tr("Anulowano.","Cancelled.");
                else if(rc==installer::Result::Success)msg=undo?tr("Wycofano do Inbox: ","Moved to Inbox: ")+sel.game:
                                                                tr("Zainstalowano: ","Installed: ")+sel.game;
                else if(rc==installer::Result::Version)msg=tr("Niezgodna wersja gry.","Game version mismatch.");
                else if(rc==installer::Result::Conflict)msg=tr("Konflikt folderów na SD.","Folder conflict on SD.");
                else msg=tr("Błąd weryfikacji lub karty SD.","Verification or SD error.");
                changedGame(sel.id);
                if(undo&&!cancelled&&rc==installer::Result::Success)offerStoredMod(sel.id,sel.game,msg);
                break;
            }
            if((key&HidNpadButton_X)&&!rows[cursor].active){
                const auto sel=rows[cursor];
                if(confirmDeleteInbox(sel)){
                    status(tr("Usuwanie z Inbox","Deleting from Inbox"),sel.game,
                           tr("Weryfikacja i usuwanie plików…","Verifying and removing files…"));
                    bool removed=installer::deleteInbox("sdmc:",sel.id);
                    if(!removed)reports::error("inbox.delete","",sel.id,sel.version);
                    msg=removed?
                        tr("Usunięto z Inbox: ","Deleted from Inbox: ")+sel.game:
                        tr("Nie udało się usunąć z Inbox.","Could not delete from Inbox.");
                    changedGame(sel.id);
                    break;
                }
                dirty=true;
            }
            svcSleepThread(16000000);
        }
    }
}
inline void recognize(List& full,const feed::Catalog& catalog,std::map<string,bool>& identified,bool& skipScan){
    for(auto& row:full){
        if(row.state!=State::Occupied)continue;
        // Cache successful read-only matches until the next library refresh.
        if(confirmedManual.contains(row.manifest))identified[row.id]=true;
        if(!identified.contains(row.id)&&!skipScan){
            u64 last=0;
            identified[row.id]=installer::externalMatch("sdmc:",row.id,catalog.at(row.id),[&](uint64_t n){
                if(!proceed()){skipScan=true;return false;}
                auto now=armGetSystemTick();
                if(!last||armTicksToNs(now-last)>160000000ULL){
                    int pct=int(n*100/row.bytes);
                    status(tr("Rozpoznawanie spolszczeń na SD","Identifying SD translations"),
                           row.game,"SHA-256    "+to_string(pct)+" %",pct);
                    last=now;
                }
                return true;
            });
            if(quit)return;
        }
        if(identified[row.id]){
            confirmedManual.insert(row.manifest);
            row.state=State::External;
        }
    }
    for(auto& g:games){
        auto match=identified.find(hexid(g.id));
        if(match!=identified.end())g.manual=g.mod&&!g.managed&&match->second;
    }
}
inline void allGamesMenu(const Online& source,const std::set<string>& owned){
    auto all=allgames::collect(source.catalog,source.names,owned);
    auto portStatus=nfsmw::inspect("sdmc:");
    auto fableStatus=fablepl::inspect("sdmc:");
    string portNote;
    int filter=0; // 0=all, 1=Wi-Fi, 2=IPS offline, 3=SD pack, 4=PL offline, 5=Ports
    int cursor=0;
    bool dirty=true;
    while(appletMainLoop()&&!quit){
        vector<size_t> view;
        for(size_t i=0;i<all.size();++i){
            if(filter==0||(filter==1&&all[i].kind==allgames::Kind::Wifi)||
               (filter==2&&all[i].kind==allgames::Kind::Ips)||
               (filter==3&&all[i].kind==allgames::Kind::Special)||
               (filter==4&&all[i].kind==allgames::Kind::Local)||
               (filter==5&&all[i].kind==allgames::Kind::Port))view.push_back(i);
        }
        if(view.empty())cursor=0;
        else cursor=std::clamp(cursor,0,int(view.size())-1);
        auto isFable=[](const allgames::Row& r){return r.id=="FABLE-NX";};
        auto portBadge=[&](const allgames::Row& r){
            if(r.kind!=allgames::Kind::Port)return r.owned?"✓":"";
            if(isFable(r))return fableStatus==fablepl::Status::Enabled?"PL":"";
            return portStatus==nfsmw::Status::Enabled?"PL":"";
        };
        auto portActionable=[&](const allgames::Row& r){
            if(r.kind!=allgames::Kind::Port)return false;
            if(isFable(r))return fableStatus==fablepl::Status::Ready||fableStatus==fablepl::Status::Enabled;
            return portStatus==nfsmw::Status::Ready||portStatus==nfsmw::Status::Enabled;
        };
        auto portEnabled=[&](const allgames::Row& r){
            return isFable(r)?fableStatus==fablepl::Status::Enabled:portStatus==nfsmw::Status::Enabled;
        };
        if(dirty){
            ScreenFrame frame;
            static const char* fltPl[]={"Wszystkie","Wi-Fi","IPS offline","Paczki SD","PL offline","Porty *-nx"};
            static const char* fltEn[]={"All","Wi-Fi","Offline IPS","SD packs","PL offline","*-nx ports"};
            text(48,58,29,mint,tr("Wszystkie obsługiwane gry","All supported games"));
            text(960,56,22,white,view.empty()?"0 / 0":to_string(cursor+1)+" / "+to_string(view.size()));
            text(48,105,20,sky,tr("Filtr: ","Filter: ")+string(tr(fltPl[filter],fltEn[filter]))+
                "     •     "+to_string(all.size())+tr(" gier łącznie"," games total"));
            int first=cursor/7*7;
            for(int i=first;i<int(view.size())&&i<first+7;++i){
                const auto& r=all[view[i]];
                int y=126+(i-first)*54;
                box(44,y,1190,50,i==cursor?active:card);
                text(60,y+33,17,r.owned?mint:muted,r.owned?tr("MASZ","OWN"):tr("BRAK","—"),78);
                text(146,y+33,21,white,r.game,560);
                text(722,y+33,17,muted,r.version=="-"?"?":r.version,175);
                u32 kc=r.kind==allgames::Kind::Wifi?mint:r.kind==allgames::Kind::Ips?sky:r.kind==allgames::Kind::Port?mint:amber;
                text(915,y+33,18,kc,allgames::kindLabel(r.kind),180);
                text(1105,y+33,16,muted,portBadge(r),60);
            }
            if(!view.empty()){
                const auto& sel=all[view[cursor]];
                text(48,546,20,white,sel.id+"    /    "+sel.author+(sel.detail.empty()?"":"    /    "+sel.detail),1160);
                if(sel.kind==allgames::Kind::Port&&isFable(sel)){
                    string st=!portNote.empty()?portNote:
                        fableStatus==fablepl::Status::Enabled?tr("Polski włączony (text.biz + fonts.biz). Naciśnij A, aby cofnąć.",
                                                                 "Polish enabled (text.biz + fonts.biz). Press A to revert."):
                        fableStatus==fablepl::Status::Ready?tr("Wykryto port sdmc:/switch/fable. Naciśnij A, aby pobrać i włączyć PL (2 MiB).",
                                                               "Detected sdmc:/switch/fable. Press A to download and enable Polish (2 MiB)."):
                        fableStatus==fablepl::Status::Missing?tr("Nie wykryto portu w sdmc:/switch/fable.",
                                                                 "Port not found at sdmc:/switch/fable."):
                        tr("Nieobsługiwana struktura plików text.biz / fonts.biz.",
                           "Unsupported text.biz / fonts.biz layout.");
                    text(48,592,19,fableStatus==fablepl::Status::Enabled?mint:amber,st,1160);
                }else if(sel.kind==allgames::Kind::Port){
                    string st=!portNote.empty()?portNote:
                        portStatus==nfsmw::Status::Enabled?tr("Polski włączony (GlobalMemoryFile + ZDIR.BIN). Naciśnij A, aby cofnąć.",
                                                              "Polish enabled (GlobalMemoryFile + ZDIR.BIN). Press A to revert."):
                        portStatus==nfsmw::Status::Ready?tr("Wykryto port sdmc:/switch/nfsmw-nx. Naciśnij A, aby włączyć PL.",
                                                            "Detected sdmc:/switch/nfsmw-nx. Press A to enable Polish."):
                        portStatus==nfsmw::Status::Missing?tr("Nie wykryto portu w sdmc:/switch/nfsmw-nx.",
                                                              "Port not found at sdmc:/switch/nfsmw-nx."):
                        tr("Nieobsługiwana struktura plików ZDIR.BIN / GlobalMemoryFile.",
                           "Unsupported ZDIR.BIN / GlobalMemoryFile layout.");
                    text(48,592,19,portStatus==nfsmw::Status::Enabled?mint:amber,st,1160);
                }else{
                    text(48,592,19,amber,sel.kind==allgames::Kind::Wifi?tr("Pobieranie przez Wi-Fi: Panel Wi-Fi → Y → Y.","Wi-Fi download: Wi-Fi dashboard → Y → Y."):
                        sel.kind==allgames::Kind::Ips?tr("Wbudowana łatka offline: wybierz okładkę gry → A → A.","Built-in offline patch: select game cover → A → A."):
                        sel.kind==allgames::Kind::Special?([&](){auto sp=special::find(sel.id);return sp&&special::hasWifi(*sp)?tr("Pobieranie przez Wi-Fi: wybierz okładkę gry → A → A.","Wi-Fi download: select game cover → A → A."):tr("Lokalna paczka SD: przygotuj przez desktop/special.py.","Local SD pack: prepare with desktop/special.py.");}()):
                        tr("Odblokowanie offline: uruchom tę grę z R → A → A.","Offline unlock: launch this game with R → A → A."),1160);
                }
            }
            bool canAct=!view.empty()&&portActionable(all[view[cursor]]);
            string actHint=canAct?(portEnabled(all[view[cursor]])?tr("   A   Cofnij PL","   A   Revert PL"):tr("   A   Włącz PL","   A   Enable PL")):"";
            text(48,685,20,mint,tr("↑ ↓   Wybierz       ← →   Strona       Y   Zmień filtr","↑ ↓   Select       ← →   Page       Y   Change filter")+actHint+tr("       B   Wróć","       B   Back"));
            dirty=false;
        }
        padUpdate(&pad);
        auto k=padGetButtonsDown(&pad);
        if(k&HidNpadButton_Plus){quit=true;return;}
        if(k&HidNpadButton_B)return;
        if(k&HidNpadButton_AnyDown){cursor++;portNote.clear();}
        if(k&HidNpadButton_AnyUp){cursor--;portNote.clear();}
        if(k&HidNpadButton_AnyRight){cursor+=7;portNote.clear();}
        if(k&HidNpadButton_AnyLeft){cursor-=7;portNote.clear();}
        if(k&HidNpadButton_Y){filter=(filter+1)%6;cursor=0;portNote.clear();}
        if((k&HidNpadButton_A)&&!view.empty()&&portActionable(all[view[cursor]])){
            bool fable=isFable(all[view[cursor]]);
            bool enabling=!portEnabled(all[view[cursor]]);
            {
                ScreenFrame frame;
                if(fable){
                    text(48,140,30,mint,enabling?tr("Pobrać i włączyć polski w Fable-NX?","Download and enable Polish in Fable-NX?"):
                                                 tr("Cofnąć język polski w Fable-NX?","Revert Polish in Fable-NX?"));
                    text(48,220,21,white,enabling?tr("Pobiera text.biz + fonts.biz (2.0 MiB, SHA-256) przez Wi-Fi,",
                                                     "Downloads text.biz + fonts.biz (2.0 MiB, SHA-256) via Wi-Fi,"):
                                                  tr("Przywraca oryginalne text.biz i fonts.biz z kopii .bak",
                                                     "Restores original text.biz and fonts.biz from .bak backups"));
                    text(48,260,21,white,enabling?tr("tworzy kopie .bak i ustawia language = \"english\" w fable-settings.toml.",
                                                     "creates .bak backups and sets language = \"english\" in fable-settings.toml."):
                                                  tr("oraz przywraca fable-settings.toml z kopii zapasowej.",
                                                     "and restores fable-settings.toml from backup."));
                    text(48,340,20,sky,tr("Autorzy: PC PL Microsoft / Lionhead • paczka Kuziem • port Tieru",
                                          "Credits: PC PL Microsoft / Lionhead • pack Kuziem • port Tieru"));
                }else{
                    text(48,140,30,mint,enabling?tr("Włączyć język polski w NFSMW-NX?","Enable Polish in NFSMW-NX?"):
                                                 tr("Cofnąć język polski w NFSMW-NX?","Revert Polish in NFSMW-NX?"));
                    text(48,220,21,white,enabling?tr("Tworzy kopie .bak, podmienia wpis ENGLISH.BIN → POLISH.BIN w ZDIR.BIN",
                                                     "Creates .bak backups, points ENGLISH.BIN → POLISH.BIN in ZDIR.BIN"):
                                                  tr("Przywraca ZDIR.BIN z kopii i cofa wpis języka w nfsmw.toml",
                                                     "Restores ZDIR.BIN from backup, reverts the language entry in nfsmw.toml"));
                    text(48,260,21,white,enabling?tr("oraz zapisuje Global/GlobalMemoryFile.bin (1 bajt; ZZDATA0.BIN bez zmian).",
                                                     "and writes Global/GlobalMemoryFile.bin (1 byte; ZZDATA0.BIN untouched)."):
                                                  tr("oraz usuwa nadpisujący Global/GlobalMemoryFile.bin.",
                                                     "and removes the overriding Global/GlobalMemoryFile.bin."));
                    text(48,340,20,amber,tr("Uwaga: przerywniki filmowe (Movies/*.wmv) pozostają po angielsku.",
                                            "Note: cutscenes (Movies/*.wmv) stay in English."));
                }
                text(48,685,22,mint,tr("A   Potwierdź       B   Anuluj","A   Confirm       B   Cancel"));
            }
            bool confirmed=false;
            while(appletMainLoop()&&!quit){
                padUpdate(&pad);
                auto ck=padGetButtonsDown(&pad);
                if(ck&HidNpadButton_Plus){quit=true;return;}
                if(ck&HidNpadButton_B)break;
                if(ck&HidNpadButton_A){confirmed=true;break;}
                svcSleepThread(16000000);
            }
            if(confirmed){
                string err;
                if(fable){
                    if(enabling){
                        string bundle;
                        bool fetched=false,cancelled=false;
                        if(!network){
                            if(R_FAILED(socketInitializeDefault()))err=tr("Błąd inicjalizacji sieci.","Network init error.");
                            else network=true;
                        }
                        if(err.empty()){
                            struct RomfsGuard{bool mounted=false;~RomfsGuard(){if(mounted)romfsUnmount("romfs");}} assets;
                            assets.mounted=R_SUCCEEDED(romfsMountSelf("romfs"));
                            feed::Config cfg;
                            if(!assets.mounted||!feed::loadConfig("romfs:",cfg))
                                err=tr("Brak konfiguracji Wi-Fi.","Wi-Fi config missing.");
                            else if(curl_global_init(CURL_GLOBAL_DEFAULT)!=CURLE_OK)
                                err=tr("Błąd inicjalizacji pobierania.","Download init error.");
                            else{
                                cfg.base=specialdl::FeedBase;
                                status(tr("Pobieranie Fable PL","Downloading Fable PL"),"fable-nx-pl-v1.nxt","2.0 MiB",0);
                                feed::Transfer tx;
                                tx.body=&bundle;tx.limit=fablepl::kPackBytes;
                                tx.progress=[&](uint64_t n){
                                    int pct=int(n*100/fablepl::kPackBytes);
                                    status(tr("Pobieranie Fable PL","Downloading Fable PL"),
                                           sizeText(n)+" / "+sizeText(fablepl::kPackBytes),to_string(pct)+" %",pct);
                                    if(!proceed()){cancelled=true;return false;}
                                    return true;
                                };
                                fetched=tx.get(cfg,fablepl::kAssetName)==State::Ready;
                                curl_global_cleanup();
                                if(!fetched&&!cancelled)err=tr("Błąd pobierania paczki (sprawdź Wi-Fi).","Download failed (check Wi-Fi).");
                            }
                        }
                        bool ok=fetched&&fablepl::install("sdmc:",bundle,err);
                        if(!ok&&!cancelled){
                            reports::error("fable-install",err,"FABLE-NX","Xbox");
                            portNote=tr("Błąd: ","Error: ")+err;
                        }else if(cancelled)portNote=tr("Anulowano pobieranie.","Download cancelled.");
                        else portNote=tr("Gotowe! Uruchom fable.nro, aby zagrać po polsku.","Done! Launch fable.nro to play in Polish.");
                    }else{
                        bool ok=fablepl::revert("sdmc:",err);
                        if(!ok){
                            reports::error("fable-revert",err,"FABLE-NX","Xbox");
                            portNote=tr("Błąd: ","Error: ")+err;
                        }else portNote=tr("Przywrócono oryginalne pliki Fable.","Original Fable files restored.");
                    }
                    fableStatus=fablepl::inspect("sdmc:");
                    all[view[cursor]].owned=fablepl::detect("sdmc:");
                }else{
                    bool ok=enabling?nfsmw::enable("sdmc:",err):nfsmw::revert("sdmc:",err);
                    if(!ok){
                        reports::error(enabling?"nfsmw-enable":"nfsmw-revert",err,"NFSMW-NX","Xbox 360");
                        portNote=tr("Błąd: ","Error: ")+err;
                    }else{
                        portNote=enabling?tr("Gotowe! Uruchom nfsmw-nx, aby zagrać po polsku.","Done! Launch nfsmw-nx to play in Polish."):
                                          tr("Przywrócono oryginalny język angielski.","Original English language restored.");
                    }
                    portStatus=nfsmw::inspect("sdmc:");
                    all[view[cursor]].owned=nfsmw::detect("sdmc:");
                }
            }
        }
        dirty=k!=0;
        svcSleepThread(16000000);
    }
}
inline void onlineDashboard(Online& source,const string& target=""){
    bool direct=!target.empty();
    std::map<string,bool> identified;
    bool skipScan=false;
    while(appletMainLoop()&&!quit){
        List full;
        std::set<string> visited;
        const string title=tr("Katalog online","Online catalog");
        for(size_t i=0;i<games.size();++i){
            if(!proceed())return;
            if(i%12==0)status(title,tr("Sprawdzam bibliotekę","Checking library"),
                to_string(i+1)+" / "+to_string(games.size()),int(i*100/games.size()));
            auto& game=games[i];
            auto id=hexid(game.id);
            if(!installer::idValid(id)||!visited.insert(id).second||!source.contains(id))continue;
            game.loaded=false;game.version.clear();
            fetch(game,false);
            full.push_back(batch::inspect("sdmc:",id,game.name,game.version,installed(game.id),source.data(id)));
        }
        recognize(full,source.catalog,identified,skipScan);
        if(quit)return;
        orderLibrary(full);
        if(direct){
            direct=false;
            auto chosen=std::find_if(full.begin(),full.end(),[&](const Item& r){return r.id==target;});
            if(chosen!=full.end()&&(chosen->state==State::Ready||chosen->state==State::Update||batch::canTry(*chosen))){
                List one{*chosen};
                one.front().selected=true;
                execute(source,one,1,tr("Potwierdź wybór","Review selection"),"",true);
                return;
            }
            note=tr("Ta gra nie kwalifikuje się do instalacji w bieżącym katalogu.",
                    "This game is not eligible in the current catalog.");
        }
        size_t matches=full.size();
        int ready=0,inst=0,external=0,updates=0,occupied=0,mismatch=0,inboxCnt=0;
        uint64_t readyBytes=0,updateBytes=0;
        for(const auto& r:full){
            if(r.state==State::Ready){ready++;readyBytes+=r.bytes;}
            else if(r.state==State::Installed)inst++;
            else if(r.state==State::External)external++;
            else if(r.state==State::Update){updates++;updateBytes+=r.bytes;}
            else if(r.state==State::Occupied)occupied++;
            else if(r.state==State::Inbox)inboxCnt++;
            else mismatch++;
        }
        int managedTotal=0;
        for(const auto& g:games)if(g.managed||g.ready)managedTotal++;
        int noPatch=std::max(0,int(games.size())-int(matches));
        uint64_t freeBytes=freeSdBytes();
        string freeInfo=tr("Wolne na SD  ","Free on SD  ")+spaceLabel(freeBytes);
        bool dirty=true;
        while(appletMainLoop()&&!quit){
            if(dirty){
                ScreenFrame frame;
                box(48,36,8,34,mint);
                text(70,64,31,white,"NX Translate");
                text(298,62,20,mint,nxver::Current);
                text(755,61,20,mint,(source.config.ca.starts_with("romfs:/")?string("GitHub / NRO"):tr("Własny serwer","Custom server"))+
                    "   •   "+to_string(source.catalog.size())+tr(" gier"," games"));
                box(48,88,1184,2,card);

                text(48,136,24,white,tr("Twoja biblioteka","Your library"));
                text(560,136,24,mint,to_string(games.size())+tr(" gier"," games"));
                text(780,136,21,muted,freeInfo);

                box(48,162,1184,324,card);
                auto rowLine=[&](int y,u32 dot,const string& lbl,int val,const string& sub=""){
                    box(78,y-16,14,14,dot);
                    text(110,y,23,white,lbl);
                    text(660,y,24,val?dot:muted,to_string(val));
                    if(!sub.empty())text(760,y,20,muted,sub);
                };
                rowLine(206,mint,tr("Dostępne spolszczenia (gotowe)","Available translations (ready)"),ready,ready?sizeText(readyBytes):"");
                rowLine(254,sky,tr("Zainstalowane spolszczenia","Installed translations"),inst+external+updates,
                    "NX  "+to_string(inst+updates)+tr("     Ręczne  ","     Manual  ")+to_string(external));
                rowLine(302,amber,tr("Dostępne aktualizacje","Available updates"),updates,updates?sizeText(updateBytes):"");
                rowLine(350,amber,tr("Zajęty folder / inny mod","Occupied folder / other mod"),occupied);
                rowLine(398,muted,tr("Niezgodna lub nieznana wersja","Version mismatch or unknown"),mismatch,
                        inboxCnt?tr("W Inbox: ","In Inbox: ")+to_string(inboxCnt):"");
                rowLine(446,muted,tr("Bez paczki fanowskiej w katalogu","No fan package in catalog"),noPatch);

                if(skipScan)text(48,526,20,amber,tr("Przerwano skan. Pozostałe mody są chronione.","Scan stopped. Other mods are protected."));
                else if(!note.empty())text(48,526,20,amber,note,1180);
                box(48,548,1184,2,card);

                text(48,592,22,ready?mint:muted,tr("[ A ]  Spolszcz wszystkie","[ A ]  Install all")+(ready?" ("+to_string(ready)+")":""));
                text(640,592,22,updates?amber:muted,tr("[ X ]  Aktualizuj wszystkie","[ X ]  Update all")+(updates?" ("+to_string(updates)+")":""));
                text(48,642,22,white,tr("[ Y ]  Przeglądaj katalog","[ Y ]  Browse catalog"));
                text(640,642,22,managedTotal?sky:muted,tr("[ ZR ] Zarządzaj spolszczeniami","[ ZR ] Manage translations")+(managedTotal?" ("+to_string(managedTotal)+")":""));
                text(48,692,20,mint,tr("[ ZL ]  Wszystkie gry / porty        [ B ]  Wróć        [ + ]  Wyjdź",
                                       "[ ZL ]  All games / ports        [ B ]  Back        [ + ]  Exit"));
                dirty=false;
            }
            padUpdate(&pad);
            auto key=padGetButtonsDown(&pad);
            if(key&HidNpadButton_Plus){quit=true;return;}
            if(key&HidNpadButton_B)return;
            if((key&HidNpadButton_A)&&ready>0){
                note.clear();
                List sub;
                for(const auto& r:full)if(r.state==State::Ready){auto c=r;c.selected=true;sub.push_back(std::move(c));}
                execute(source,sub,sub.size(),tr("Spolszcz wszystkie   /   Wi-Fi","Install all   /   Wi-Fi"),freeInfo);
                break;
            }
            if((key&HidNpadButton_X)&&updates>0){
                note.clear();
                List sub;
                for(const auto& r:full)if(r.state==State::Update){auto c=r;c.selected=true;sub.push_back(std::move(c));}
                execute(source,sub,sub.size(),tr("Aktualizuj wszystkie   /   Wi-Fi","Update all   /   Wi-Fi"),freeInfo);
                break;
            }
            if(key&HidNpadButton_Y){
                note.clear();
                List all=full;
                for(auto& r:all)r.selected=false;
                source.more(all,visited);
                if(selectCatalog(all,int(matches))){
                    std::erase_if(all,[](const Item& item){return !item.selected;});
                    execute(source,all,all.size(),tr("Potwierdź wybór","Review selection"),freeInfo,true);
                }
                break;
            }
            if(key&HidNpadButton_ZR){
                note.clear();
                manageInstalledMenu();
                break;
            }
            if(key&HidNpadButton_ZL){
                note.clear();
                std::set<string> ownedIds;
                for(const auto& g:games)ownedIds.insert(hexid(g.id));
                allGamesMenu(source,ownedIds);
                dirty=true;
            }
            svcSleepThread(16000000);
        }
    }
}
}
inline void traceOnline(const string& step){
    if(step.find("error")!=string::npos)reports::error("online.init",step);
    ensure(Home);
    FILE* f=fopen((string(Home)+"/last-online.txt").c_str(),"wb");
    if(!f)return;
    fwrite(step.data(),1,step.size(),f);
    fputc('\n',f);
    fclose(f);
}
// Keep the NRO filesystem mounted for the entire session, including HTTPS
// redirects and package downloads. Game scans use a separate "game:" mount.
struct FeedAssets {
    bool mounted=false;
    ~FeedAssets(){if(mounted)romfsUnmount("romfs");}
};
#include "update_ui.hpp"
inline string snapshotPath(){return string(Home)+"/official-catalog-v5.nxt";}
inline feed::Catalog homeCatalog;
inline void onlineMenu(bool custom,const string& target=""){
    if(!installer::mkdirSafe(Home)){
        reports::error("online.folder");
        note=tr("Nie można utworzyć folderu NXTranslate na SD.","Cannot create NXTranslate folder on SD.");return;
    }
    traceOnline(custom?"start-sd":"start-nro");
    FeedAssets assets;
    queueui::Online source;
    if(!custom){
        Result rc=romfsMountSelf("romfs");
        if(R_FAILED(rc)){
            traceOnline("mount-error "+hexid(rc));
            note=tr("Nie można otworzyć danych NRO. Uruchom plik z karty SD.",
                    "Cannot mount NRO assets. Launch the file from SD.");return;
        }
        assets.mounted=true;
    }
    if(!feed::loadConfig(custom?Home:"romfs:",source.config)){
        traceOnline(custom?"config-error-sd":"config-error-nro");
        note=custom?tr("Sprawdź online.txt na SD. Samo R otwiera domyślny katalog.",
                       "Check online.txt on SD. R alone opens the default feed."):
                    tr("Brak konfiguracji w NRO. Pobierz plik ponownie.","Missing NRO configuration. Download the file again.");
        return;
    }
    traceOnline(custom?"config-ok-sd":"config-ok-nro");
    if(!network){
        if(R_FAILED(socketInitializeDefault())){traceOnline("socket-error");note="Socket init error";return;}
        network=true;
    }
    traceOnline("socket-ok");
    if(curl_global_init(CURL_GLOBAL_DEFAULT)!=CURLE_OK){traceOnline("curl-init-error");note="Network init error";return;}
    updater::message.clear();
    if(!custom&&!updater::checkApplication(assets)){
        curl_global_cleanup();
        traceOnline("app-check-exit");return;
    }
    if(!updater::message.empty())note=updater::message;
    traceOnline("fetch-catalog");
    status(source.title(),tr("Pobieranie podpisanego katalogu…","Downloading signed catalog…"));
    string verified;
    auto state=feed::index(source.config,source.catalog,[](uint64_t){return proceed();},&source.names,custom?nullptr:&verified);
    if(state!=batch::State::Ready&&state!=batch::State::Cancelled)
        reports::error("online.catalog",queueui::label(state));
    traceOnline("index-done state="+to_string(int(state))+" count="+to_string(source.catalog.size()));
    if(state==batch::State::Ready){
        if(!custom){
            if(source.catalog!=homeCatalog&&!feed::saveSnapshot(snapshotPath(),verified))
                {reports::error("online.cache");note=tr("Nie zapisano katalogu offline.","Cannot save offline catalog.");}
            for(auto& [id,data]:source.catalog)
                if(!homeCatalog.contains(id)||homeCatalog.at(id)!=data)queueui::changed.insert(id);
            for(auto& entry:homeCatalog)if(!source.catalog.contains(entry.first))queueui::changed.insert(entry.first);
            homeCatalog=source.catalog;
        }
        queueui::onlineDashboard(source,target);
    }
    else if(state==batch::State::Invalid)
        note=tr("Nieprawidłowy podpis lub format katalogu.","Invalid catalog signature or format.");
    else if(state==batch::State::Cancelled)note=tr("Anulowano.","Cancelled.");
    else note=custom?tr("Sprawdź serwer i konfigurację na SD.","Check the server and SD configuration."):
                     tr("Nie pobrano katalogu. Sprawdź Wi-Fi i datę konsoli.","Catalog unavailable. Check Wi-Fi and the system date.");
    curl_global_cleanup();
    traceOnline(string(custom?"sd":"nro")+" state="+to_string(int(state))+" count="+to_string(source.catalog.size()));
}
