#pragma once
namespace queueui {
inline void loadHomeCatalog(){
    FeedAssets assets;
    assets.mounted=R_SUCCEEDED(romfsMountSelf("romfs"));
    feed::Config config;
    if(!assets.mounted||!feed::loadConfig("romfs:",config))return;
    if(!feed::loadSnapshot(config,snapshotPath(),homeCatalog))
        feed::loadSnapshot(config,"romfs:/catalog.nxt",homeCatalog);
}

inline void changeLanguage(const Item& row){
    auto profile=language::find(row.id);
    bool undo=row.state==State::WonderManaged||row.state==State::WonderOld;
    auto patch=profile?nullptr:undo?wonder::active("sdmc:"):wonder::select(row.version);
    if(profile?language::inspect("sdmc:",*profile,row.version)!=row.state:
       (!patch||wonder::inspect("sdmc:",row.version)!=row.state)){
        reports::error("ips.changed","",row.id,row.version);
        note=tr("Stan IPS zmienił się. Spróbuj ponownie.","IPS status changed. Try again.");return;
    }
    {
        ScreenFrame frame;
        text(64,84,26,mint,undo?tr("Cofnąć łatkę IPS?","Undo IPS patch?"):tr("Włączyć polski przez IPS?","Enable Polish via IPS?"));
        text(64,175,34,white,row.game,1140);
        text(64,235,22,sky,tr("Gra  ","Game  ")+row.version+"     /     IPS  "+(profile?profile->version:patch->version)+
            (profile?"     /     masagrator • GitHub":"     /     masagrator • Graj Po Polsku"));
        text(64,320,22,white,undo?tr("Łatka NX wróci do lokalnego Inbox. Możesz ją włączyć ponownie.",
            "The NX patch returns to the local Inbox. You can enable it again."):
            profile?tr("Pierwsze pobranie z GitHub wymaga Wi-Fi. Po instalacji uruchom grę ponownie.",
                       "First download from GitHub needs Wi-Fi. Restart the game after installing."):
            tr("Łatka wymusi polski język przy kolejnym uruchomieniu gry.",
               "The patch forces Polish on the next game launch."));
        text(64,376,20,muted,string("SD  /  atmosphere  /  exefs_patches  /  NXTranslate-")+(profile?profile->id:"WonderPL"));
        if(!undo&&row.id=="010044500C182000")
            text(64,434,20,amber,tr("Civilization VI może wymagać dodatkowego pliku XML dla części tekstów.",
                "Civilization VI may need an additional XML file for some strings."));
        text(64,640,22,mint,tr("A   Potwierdź        B   Anuluj","A   Confirm        B   Cancel"));
    }
    bool released=false;
    while(true){
        if(!proceed())return;
        if(!(padGetButtons(&pad)&HidNpadButton_A))released=true;
        if(released&&(padGetButtonsDown(&pad)&HidNpadButton_A))break;
        svcSleepThread(16000000);
    }
    FeedAssets assets;
    bool started=false,failed=false,cancelled=false;
    auto fetchPatch=[&](const language::File& file,string& data){
        failed=true;
        status(tr("Pobieranie IPS","Downloading IPS"),row.game,"GitHub / masagrator");
        if(!started){
            if(!network){
                if(R_FAILED(socketInitializeDefault()))return false;
                network=true;
            }
            assets.mounted=R_SUCCEEDED(romfsMountSelf("romfs"));
            if(!assets.mounted||curl_global_init(CURL_GLOBAL_DEFAULT)!=CURLE_OK)return false;
            started=true;
        }
        feed::Config cfg;
        cfg.ca="romfs:/cacert.pem";cfg.base=language::Base;
        feed::Transfer transfer;
        transfer.body=&data;transfer.limit=file.size;
        transfer.progress=[&](uint64_t){if(!proceed())cancelled=true;return !cancelled;};
        failed=transfer.get(cfg,file.path)!=State::Ready||!language::valid(file,data);
        return !failed&&!cancelled;
    };
    bool ok=profile?language::change("sdmc:",*profile,row.version,row.state,
                        undo||installed(strtoull(profile->id,nullptr,16)),fetchPatch):
                    wonder::change("sdmc:",row.version,row.state,undo||installed(wonder::Title));
    if(started)curl_global_cleanup();
    if(!ok&&!cancelled)reports::error(failed?"ips.download":undo?"ips.undo":"ips.install","",row.id,row.version);
    if(cancelled)note=tr("Anulowano. IPS bez zmian.","Cancelled. IPS unchanged.");
    else if(failed)note=tr("Błąd pobierania lub weryfikacji IPS. Sprawdź Wi-Fi.","IPS download or verification failed. Check Wi-Fi.");
    else if(!ok)
        note=tr("Nie zmieniono IPS. Sprawdź instalację gry, pliki i miejsce na SD.",
                "IPS unchanged. Check the game installation, files and SD space.");
    else note=undo?tr("Cofnięto IPS. Uruchom grę ponownie.","IPS disabled. Restart the game."):
                   tr("Włączono IPS PL. Uruchom grę ponownie.","Polish IPS enabled. Restart the game.");
}

inline special::Progress localProgress(const Item& row){
    return [last=u64(0),name=row.game,total=row.bytes](uint64_t n) mutable {
        auto now=armGetSystemTick();
        if(last&&armTicksToNs(now-last)<150000000)return true;
        last=now;
        if(!proceed())return false;
        int pct=int(n*100/total);
        status(tr("Sprawdzanie paczki lokalnej","Checking local package"),name,"SHA-256    "+to_string(pct)+" %",pct);
        return true;
    };
}

inline bool changeSpecial(const Item& row){
    auto p=special::find(row.id);
    if(!p)return false;
    bool install=row.state==State::LocalReady;
    {
        ScreenFrame frame;
        text(64,84,26,mint,install?tr("Zainstalować paczkę z SD?","Install local package?"):
                                     tr("Cofnąć do folderu lokalnego?","Return to local storage?"));
        text(64,175,34,white,row.game,1140);
        text(64,235,22,sky,row.version+"     /     "+p->author+"     /     "+p->release);
        text(64,320,22,amber,!install?tr("Pliki wrócą do switch/NXTranslate/special/.","Files return to switch/NXTranslate/special/."):
            *p->ipsName?tr("Łatka IPS zmienia kod gry podczas uruchamiania.","This IPS changes game code at launch."):
            tr("Gra uruchomi dodatkowy kod loadera ZeldaPL.","The game will run the ZeldaPL loader."));
        text(64,385,20,white,tr("Przed zmianą zamknij tę grę.","Close this game before making changes."));
        text(64,640,22,mint,tr("A   Potwierdź        B   Anuluj","A   Confirm        B   Cancel"));
    }
    bool released=false;
    while(true){
        if(!proceed())return false;
        if(!(padGetButtons(&pad)&HidNpadButton_A))released=true;
        if(released&&(padGetButtonsDown(&pad)&HidNpadButton_A))break;
        svcSleepThread(16000000);
    }
    special::Paths x("sdmc:",*p);
    bool cancelled=false;
    auto report=localProgress(row);
    auto progress=[&](uint64_t n){
        if(!report(n))cancelled=true;
        return !cancelled;
    };
    if(!special::change(x,*p,row.version,installed(strtoull(p->id,nullptr,16)),row.state,progress)){
        if(!cancelled)reports::error(install?"special.install":"special.undo","",row.id,row.version);
        note=cancelled?tr("Anulowano przed zapisem.","Cancelled before writing."):tr("Przerwano. Sprawdź stan paczki przed grą.","Stopped. Check package status before playing.");
    }else note=install?tr("Zainstalowano z SD.","Installed from SD."):tr("Cofnięto do folderu lokalnego.","Returned to local storage.");
    return !cancelled;
}

inline void configAction(const Item& row,const localpl::Profile& p){
    bool undo=row.state==State::ConfigActive;
    if(!undo&&row.state!=State::ConfigReady)return;
    {
        ScreenFrame frame;
        text(64,84,26,mint,undo?tr("Cofnąć ustawienia PL?","Undo PL settings?"):
            localpl::verifiedUnity(row.id,row.version)?tr("Włączyć polski?","Enable Polish?"):tr("Test lokalnego języka PL","Local Polish language test"));
        text(64,175,34,white,row.game,1140);
        text(64,239,20,sky,localpl::unityProfile(p)?"Data/sharedassets0.assets / Data/resources.assets":p.kind==localpl::Kind::Oddworld?"global-metadata.dat":p.path);
        text(64,318,21,white,undo?tr("Ustawienia NX wrócą do katalogu local-pl na SD.",
            "NX settings will move back to local-pl on SD."):
            tr("Program sprawdzi format i zapisze zmienioną kopię na SD. Możliwe błędy czcionki.",
               "Checks the format and writes a modified copy to SD. Some glyphs may be missing."));
        text(64,640,22,mint,tr("A   Potwierdź        B   Anuluj","A   Confirm        B   Cancel"));
    }
    bool released=false;
    while(true){
        if(!proceed())return;
        if(!(padGetButtons(&pad)&HidNpadButton_A))released=true;
        if(released&&(padGetButtonsDown(&pad)&HidNpadButton_A))break;
        svcSleepThread(16000000);
    }
    Result mountResult=0;
    if(!undo&&(hexid(host)!=row.id||mounted||R_FAILED(mountResult=romfsMountFromCurrentProcess("game")))){
        reports::error("local.mount","rc="+hexid(mountResult)+" busy="+to_string(mounted),row.id,row.version);
        note=tr("Uruchom tę grę z R i otwórz NX Translate.","Hold R launching this game, then open NX Translate.");return;
    }
    status(undo?tr("Cofanie zmian","Undoing changes"):tr("Sprawdzanie plików gry i tworzenie kopii","Checking game files and creating overlay"),
           row.game,localpl::unityProfile(p)?"Unity":p.path,-1,false);
    string trace;
    bool ok=localpl::change("sdmc:",p,row.state,undo?"":"game:",&trace);
    if(!ok){
        string extra;
        if(!undo&&localpl::unityProfile(p)&&!trace.starts_with("sd."))extra=localpl::layout("game:");
        reports::error(undo?"local.undo":"local.install",trace+(trace.find("file=")==string::npos?string(" file=")+p.path:"")+extra,row.id,row.version);
    }
    if(!undo)romfsUnmount("game");
    if(!ok&&p.kind==localpl::Kind::Probe&&!undo){
        if(trace.starts_with("sd."))note=tr("Nie udało się zapisać moda na SD.","Cannot save mod to SD.");
        else if(trace.starts_with("local.over_limit"))note=tr("Plik Unity przekracza 128 MiB.","Unity file exceeds 128 MiB.");
        else if(trace.starts_with("sheets.header_languages"))note=tr("Nie rozpoznano kolumn językowych.","Language columns not recognized.");
        else if(trace.starts_with("sheets.rows"))note=tr("Nie rozpoznano układu wierszy.","Unrecognized row format.");
        else if(trace.starts_with("sheets.no_changes"))note=tr("Nie znaleziono tabel EN/PL do zmiany.","No EN/PL tables to change.");
        else if(trace.starts_with("local.source_unavailable"))note=tr("Nie znaleziono Data/resources.assets.","Data/resources.assets unavailable.");
        else if(trace.starts_with("unity.no_localization_tag"))note=tr("Brak rozpoznanej tabeli Localization.","No recognized Localization table.");
        else note=tr("Test EN/PL przerwany. ","EN/PL test stopped. ")+trace.substr(0,trace.find(' '));
    }
    else if(!ok)note=tr("Nie zmieniono gry. Sprawdź format pliku i folder moda na SD.",
        "Game unchanged. Check the file format and SD mod folder.");
    else note=undo?tr("Cofnięto ustawienia PL.","Polish settings disabled."):
        tr("Zapisano ustawienia. Uruchom grę bez R.","Settings saved. Launch the game without R.");
}

inline void importAction(const Item& row){
    userips::Candidate file;
    if(!file.load("sdmc:",row.id,row.version)||file.state!=row.state||file.key!=row.zip){
        reports::error("import.changed","",row.id,row.version);
        note=tr("Plik zmienił się. Sprawdź go ponownie.","File changed. Review it again.");return;
    }
    bool undo=file.state!=State::ImportReady;
    {
        ScreenFrame frame;
        text(64,78,26,mint,undo?tr("Cofnąć własny IPS?","Undo custom IPS?"):tr("Własny IPS z karty SD","Custom IPS from SD"));
        text(64,151,30,white,row.game,1140);
        text(64,209,21,sky,row.id+"   /   "+file.version);
        text(64,270,19,white,file.name,1140);
        text(64,319,17,muted,"SHA-256   "+file.digest,1140);
        text(64,408,21,amber,undo?tr("Oryginalny plik w ips-import pozostanie bez zmian.","Original file in ips-import is preserved."):
             tr("Ten plik zmienia kod gry. NX nie sprawdza jego autora ani działania.",
                "This file changes game code. NX cannot verify its author or purpose."));
        if(!undo)text(64,456,20,white,tr("Potwierdź tylko dla zaufanego pliku i zgodnego Build ID.",
            "Confirm only if you trust the file and have checked its Build ID."));
        text(64,640,22,mint,undo?tr("A   Cofnij        B   Anuluj","A   Undo        B   Cancel"):
            tr("X   Ufam źródłu i sprawdziłem Build ID        B   Anuluj","X   I trust the source and checked the Build ID        B   Cancel"));
    }
    auto button=undo?HidNpadButton_A:HidNpadButton_X;
    bool released=false;
    while(true){
        if(!proceed())return;
        if(!(padGetButtons(&pad)&button))released=true;
        if(released&&(padGetButtonsDown(&pad)&button))break;
        svcSleepThread(16000000);
    }
    if(!userips::change("sdmc:",file,row.version,undo||installed(strtoull(row.id.c_str(),nullptr,16)))){
        reports::error(undo?"import.undo":"import.install","",row.id,row.version);
        note=tr("Nie zmieniono IPS. Sprawdź plik i instalację gry.","IPS unchanged. Check file and game installation.");
    }else note=undo?tr("Cofnięto własny IPS.","Custom IPS disabled."):
        tr("Skopiowano IPS. Sprawdź język w grze.","IPS copied. Check the in-game language.");
}

struct Library {
    List rows;
    Art art;
    int cursor=0,matches=0,ready=0;
    bool filtered=false,visible=true;

    int limit()const{return filtered?matches:int(rows.size());}
    string selected()const{return rows.empty()?string():rows[cursor].id;}
    void focus(const string& id){
        auto it=std::find_if(rows.begin(),rows.end(),[&](const Item& row){return row.id==id;});
        cursor=it==rows.end()?0:int(it-rows.begin());
        if(cursor>=limit())filtered=false;
    }
    void rebuild(){
        auto previous=selected();
        rows.clear();
        art.clear();
        bool skip=false;
        std::map<string,bool> identified;
        for(size_t i=0;i<games.size();++i){
            auto& g=games[i];
            if(!g.loaded&&i%12==0){
                if(!appletMainLoop()){quit=true;return;}
                status(tr("Wczytywanie biblioteki","Loading library"),
                       to_string(i+1)+" / "+to_string(games.size()),"",int(i*100/games.size()),false);
            }
            fetch(g,false);
            string id=hexid(g.id);
            auto it=homeCatalog.find(id);
            if(auto p=special::find(id)){
                Item row;
                row.id=id;row.game=g.name;row.version=g.version;
                row.author=p->author;row.release=p->release;row.versions=p->version;row.bytes=p->bytes;
                special::Paths x("sdmc:",*p);
                special::Check check{*p,localProgress(row)};
                row.state=skip?State::LocalSkipped:check.inspect(x,row.version,installed(g.id));
                if(quit)return;
                if(check.stopped){skip=true;row.state=State::LocalSkipped;}
                if(row.state==State::LocalManual)identified[id]=true;
                g.mod=exists(content(g.id)+"romfs")||exists(content(g.id)+"ZeldaPL");
                g.managed=g.mod&&exists(content(g.id)+"nxt.txt");
                rows.push_back(std::move(row));
            }else if(it!=homeCatalog.end()){
                rows.push_back(batch::inspect("sdmc:",id,g.name,g.version,installed(g.id),&it->second));
                rows.back().selected=false;
            }else{
                Item row;
                row.id=id;row.game=g.name;row.version=g.version;
                row.state=homeCatalog.empty()?State::Unchecked:State::NoCatalog;
                row.state=g.id==wonder::Title?official::wonder("sdmc:",row.version):
                    official::classify(g.id,row.state,official::readMeta);
                auto cfg=localpl::find(id);
                if(cfg){
                    auto state=localpl::inspect("sdmc:",*cfg,g.id==host);
                    // Speculative Unity tables must not inflate PL availability.
                    if(cfg->kind!=localpl::Kind::Probe||localpl::verifiedUnity(id,row.version)||state==State::ConfigActive||
                       (state==State::ConfigReady&&g.id==host))row.state=state;
                }
                userips::Candidate file;
                if(row.state!=State::ConfigActive&&file.load("sdmc:",id,row.version)){
                    row.state=file.state;
                    row.zip=file.key;
                }
                if(auto profile=language::find(id)){
                    auto ips=language::inspect("sdmc:",*profile,row.version);
                    if((row.state!=State::PackDetected&&ips!=State::WonderVersion)||
                       row.state==State::NoCatalog||row.state==State::Unchecked||
                       ips==State::WonderManaged||ips==State::WonderOld||ips==State::WonderConflict)
                        row.state=ips;
                }
                rows.push_back(std::move(row));
            }
        }
        recognize(rows,homeCatalog,identified,skip);
        if(skip)note=tr("Przerwano rozpoznawanie modów. R ponawia skan.","Mod check stopped. R retries.");
        orderLibrary(rows);
        ready=matches=0;
        for(auto& row:rows){
            if(priority(row.state)<5)matches++;
            if(row.state==State::Ready||row.state==State::LocalReady)ready++;
        }
        if(!matches||matches==int(rows.size()))filtered=false;
        focus(previous);
        if(rows.empty())visible=false;
    }
    void drawGrid(){
        if(rows.empty())return;
        drawCatalog(rows,cursor,limit(),matches,art,ready,0,true);
    }
    void input(u64 k){
        if(rows.empty())return;
        if(k&HidNpadButton_R){
            onlineMenu((padGetButtons(&pad)&HidNpadButton_B)!=0);
            if(!quit)rebuild();
            return;
        }
        if(k&HidNpadButton_Minus){note=libraryReport();return;}
        if(k&HidNpadButton_AnyDown)cursor+=Columns;
        if(k&HidNpadButton_AnyUp)cursor-=Columns;
        if(k&HidNpadButton_AnyRight)cursor++;
        if(k&HidNpadButton_AnyLeft)cursor--;
        if(k&HidNpadButton_ZR)cursor+=PageSize;
        if(k&HidNpadButton_ZL)cursor-=PageSize;
        if((k&HidNpadButton_Y)&&matches&&matches<int(rows.size())){
            filtered=!filtered;
            if(cursor>=limit())cursor=0;
        }
        cursor=std::clamp(cursor,0,limit()-1);
        if(!(k&(HidNpadButton_A|HidNpadButton_X)))return;
        auto id=selected();
        auto state=rows[cursor].state;
        if((k&HidNpadButton_A)&&(state==State::ImportReady||state==State::ImportActive||state==State::ImportOld)){
            importAction(rows[cursor]);
            if(!quit)rebuild();
            return;
        }
        if(auto cfg=localpl::find(id);cfg&&(k&HidNpadButton_A)&&
           (state==State::ConfigReady||state==State::ConfigActive)){
            configAction(rows[cursor],*cfg);
            if(!quit)rebuild();
            return;
        }
        if((k&HidNpadButton_A)&&special::actionable(state)){
            if(changeSpecial(rows[cursor])&&!quit)rebuild();
            return;
        }
        if((k&HidNpadButton_A)&&(id=="010015100B514000"||language::find(id))&&
           (state==State::WonderPatch||state==State::WonderManaged||state==State::WonderOld)){
            changeLanguage(rows[cursor]);
            if(!quit)rebuild();
            return;
        }
        if((k&HidNpadButton_A)&&(state==State::Ready||state==State::Update||batch::canTry(rows[cursor]))){
            onlineMenu(false,id);
            if(!quit)rebuild();
            return;
        }
        auto it=std::find_if(games.begin(),games.end(),[&](const Game& g){return hexid(g.id)==id;});
        if(it!=games.end()){
            pos=int(it-games.begin());
            visible=false;
        }
    }
};
}
