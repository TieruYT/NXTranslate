#pragma once
#include "special_dl.hpp"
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
    auto profile=language::resolve("sdmc:",row.id,row.version);
    bool undo=row.state==State::WonderManaged||row.state==State::WonderOld;
    auto patch=profile?nullptr:undo?wonder::active("sdmc:"):wonder::select(row.version);
    if(profile?language::inspect("sdmc:",*profile,row.version)!=row.state:
       (!patch||wonder::inspect("sdmc:",row.version)!=row.state)){
        reports::error("ips.changed","",row.id,row.version);
        note=tr("Stan IPS zmienił się. Spróbuj ponownie.","IPS status changed. Try again.");return;
    }
    bool embedded=profile&&language::offline(*profile);
    bool verified=row.id=="0100DBF01000A000"||row.id=="0100416004C00000";
    {
        ScreenFrame frame;
        text(64,84,26,mint,undo?tr("Cofnąć łatkę IPS?","Undo IPS patch?"):tr("Włączyć polski przez IPS?","Enable Polish via IPS?"));
        text(64,175,34,white,row.game,1140);
        text(64,235,22,sky,tr("Gra  ","Game  ")+row.version+"     /     IPS  "+(profile?profile->version:patch->version)+
            (verified?"     /     masagrator • FLiNSGM":profile?"     /     masagrator • PLSwitchPatches":"     /     masagrator • Graj Po Polsku"));
        text(64,320,22,white,undo?tr("Łatka NX wróci do lokalnego Inbox. Możesz ją włączyć ponownie.",
            "The NX patch returns to the local Inbox. You can enable it again."):
            (profile&&!embedded)?tr("Pierwsze pobranie z GitHub wymaga Wi-Fi. Po instalacji uruchom grę ponownie.",
                       "First download from GitHub needs Wi-Fi. Restart the game after installing."):
            tr("Łatka wymusi polski język przy kolejnym uruchomieniu gry (offline).",
               "The patch forces Polish on the next game launch (offline)."));
        text(64,376,20,muted,string("SD  /  atmosphere  /  exefs_patches  /  NXTranslate-")+(profile?profile->id:"WonderPL"));
        if(!undo&&row.id=="010044500C182000")
            text(64,434,20,amber,tr("Civilization VI może wymagać dodatkowego pliku XML dla części tekstów.",
                "Civilization VI may need an additional XML file for some strings."));
        else if(!undo&&row.id=="0100416004C00000")
            text(64,434,20,amber,tr("Jeśli gra zatrzyma się na magazynie tytułu, uruchom ją w trybie samolotowym.",
                "If DOOM hangs on Title Storage with DNS blocking, launch in Airplane Mode."));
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
        if(file.embedded){
            data.assign(reinterpret_cast<const char*>(file.embedded),file.size);
            failed=!language::valid(file,data);
            return !failed;
        }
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
    auto p=special::resolve("sdmc:",row.id,row.version);
    if(!p)return false;
    bool install=row.state==State::LocalReady;
    {
        ScreenFrame frame;
        text(64,84,26,mint,install?tr("Zainstalować paczkę z SD?","Install local package?"):
                                     tr("Cofnąć do folderu lokalnego?","Return to local storage?"));
        text(64,175,34,white,row.game,1140);
        text(64,235,22,sky,row.version+"     /     "+p->author+"     /     "+p->release);
        text(64,320,22,amber,!install?tr("Pliki wrócą do switch/NXTranslate/special/.","Files return to switch/NXTranslate/special/."):
            p->nroPatch?tr("Łatka NRO IPS zmienia kod modułu podczas uruchamiania.","This NRO IPS changes module code at launch."):
            *p->ipsName?tr("Łatka IPS zmienia kod gry podczas uruchamiania.","This IPS changes game code at launch."):
            special::isLoader(*p)?tr("Gra uruchomi dodatkowy kod loadera ExeFS.","The game will run an extra ExeFS loader."):
            tr("Zostaną przeniesione wszystkie foldery RomFS tej gry.","All RomFS folders for this game will be activated."));
        text(64,385,20,white,tr("Przed zmianą zamknij tę grę.","Close this game before making changes."));
        if(install&&row.id==special::Noire)
            text(64,440,19,sky,tr("Profil FR. Część menu pozostaje po angielsku, niektóre zdania po francusku.",
                "FR profile. Some menus stay in English and a few lines may be in French."));
        else if(install&&row.id=="0100E65002BB8000")
            text(64,440,19,sky,tr("Podmienia profil pt-BR. W grze wybierz przycisk Polski / Português.",
                "Replaces the pt-BR slot. Select the Polish / Português button in game."));
        else if(install&&row.id=="0100854015868000"){
            text(64,440,19,sky,tr("Podmienia język angielski. W konsoli lub w grze wybierz English.",
                "Replaces the English slot. Set the console or the game to English."));
            text(64,480,19,amber,tr("Gra zamyka się po starcie? Do SaltySD/exceptions.txt dopisz X0100854015868000",
                "Game closes at launch? Add X0100854015868000 to SaltySD/exceptions.txt"));
        }
        else if(install&&row.id=="0100B2C016252000"){
            text(64,440,19,sky,tr("Podmienia język angielski (wybierz English). Wymaga Atmosphère 1.9.3 lub nowszej.",
                "Replaces the English slot (choose English). Needs Atmosphère 1.9.3 or newer."));
            text(64,480,19,amber,tr("Gra zamyka się po starcie? Do SaltySD/exceptions.txt dopisz X0100B2C016252000",
                "Game closes at launch? Add X0100B2C016252000 to SaltySD/exceptions.txt"));
        }
        else if(install&&(row.id=="0100DFC01D57A000"||row.id=="0100D680194B2000"))
            text(64,440,19,sky,tr("Podmienia język angielski. W konsoli lub w grze wybierz English.",
                "Replaces the English slot. Set the console or the game to English."));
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

inline bool downloadAndInstallSpecial(const Item& row){
    auto p=special::find(row.id,row.version);
    if(!p||!special::hasWifi(*p))return false;
    {
        ScreenFrame frame;
        text(64,84,26,mint,row.state==State::LocalUpdate?tr("Zaktualizować spolszczenie przez Wi-Fi?","Update the translation via Wi-Fi?"):
            tr("Pobrać i zainstalować przez Wi-Fi?","Download and install via Wi-Fi?"));
        text(64,175,34,white,row.game,1140);
        text(64,235,22,sky,row.version+"     /     "+p->author+"     /     "+sizeText(p->bytes));
        text(64,320,22,amber,*p->ipsName?tr("Paczka zawiera RomFS + łatkę IPS. Weryfikacja SHA-256 po pobraniu.",
                                            "Bundle contains RomFS + IPS patch. SHA-256 verified after download."):
            special::isLoader(*p)?tr("Paczka zawiera plugin ExeFS. Weryfikacja SHA-256 po pobraniu.",
                                    "Bundle contains an ExeFS plugin. SHA-256 verified after download."):
            tr("Paczka zawiera pliki RomFS. Weryfikacja SHA-256 po pobraniu.",
               "Bundle contains RomFS files. SHA-256 verified after download."));
        text(64,385,20,white,tr("Przed instalacją zamknij tę grę. Po pobraniu działa też offline.",
                                "Close this game first. Works offline after downloading."));
        if(row.id=="0100E65002BB8000")
            text(64,440,19,sky,tr("Podmienia profil pt-BR. W grze wybierz przycisk Polski / Português.",
                "Replaces the pt-BR slot. Select the Polish / Português button in game."));
        else if(row.id=="0100854015868000"){
            text(64,440,19,sky,tr("Podmienia język angielski. W konsoli lub w grze wybierz English.",
                "Replaces the English slot. Set the console or the game to English."));
            text(64,480,19,amber,tr("Gra zamyka się po starcie? Do SaltySD/exceptions.txt dopisz X0100854015868000",
                "Game closes at launch? Add X0100854015868000 to SaltySD/exceptions.txt"));
        }
        else if(row.id=="0100B2C016252000"){
            text(64,440,19,sky,tr("Podmienia język angielski (wybierz English). Wymaga Atmosphère 1.9.3 lub nowszej.",
                "Replaces the English slot (choose English). Needs Atmosphère 1.9.3 or newer."));
            text(64,480,19,amber,tr("Gra zamyka się po starcie? Do SaltySD/exceptions.txt dopisz X0100B2C016252000",
                "Game closes at launch? Add X0100B2C016252000 to SaltySD/exceptions.txt"));
        }
        else if(row.id=="0100DFC01D57A000"||row.id=="0100D680194B2000"){
            text(64,440,19,sky,tr("Podmienia język angielski. W konsoli lub w grze wybierz English.",
                "Replaces the English slot. Set the console or the game to English."));
            if(row.id=="0100DFC01D57A000")
                text(64,480,19,sky,tr("Zestaw głosów English mówi po polsku. Inne głosy wybierzesz w edytorze drużyn.",
                    "The English voice set speaks Polish. Pick other voices in the team editor."));
        }
        else if(row.id=="0100BA4026E94000")
            text(64,440,19,sky,tr("Wersja 1.1.5 (dla 1.1.4 użyj katalogu Wi-Fi). W grze wybierz język Polski.",
                "Version 1.1.5 (for 1.1.4 use the Wi-Fi catalog). Select Polish in game."));
        else if(row.id=="010060801843A000")
            text(64,440,19,amber,tr("Uwaga: zalecane 90DNS / Incognito (plugin ExeFS).",
                "Note: 90DNS / Incognito recommended (ExeFS plugin)."));
        text(64,640,22,mint,tr("A   Pobierz i zainstaluj        B   Anuluj","A   Download and install        B   Cancel"));
    }
    bool released=false;
    while(true){
        if(!proceed())return false;
        if(!(padGetButtons(&pad)&HidNpadButton_A))released=true;
        if(released&&(padGetButtonsDown(&pad)&HidNpadButton_A))break;
        svcSleepThread(16000000);
    }
    if(!network){
        if(R_FAILED(socketInitializeDefault())){
            reports::error("special.dl.socket","",row.id,row.version);
            note=tr("Błąd inicjalizacji sieci.","Network socket init error.");
            return false;
        }
        network=true;
    }
    FeedAssets assets;
    assets.mounted=R_SUCCEEDED(romfsMountSelf("romfs"));
    feed::Config cfg;
    if(!assets.mounted||!feed::loadConfig("romfs:",cfg)){
        reports::error("special.dl.cfg","",row.id,row.version);
        note=tr("Brak konfiguracji Wi-Fi.","Wi-Fi configuration missing.");
        return false;
    }
    if(curl_global_init(CURL_GLOBAL_DEFAULT)!=CURLE_OK){
        reports::error("special.dl.curl","",row.id,row.version);
        note=tr("Błąd inicjalizacji pobierania.","Download init error.");
        return false;
    }
    special::Paths x("sdmc:",*p);
    bool cancelled=false;
    uint64_t total=special::wifiPackSize(*p);
    specialdl::Phase phase=specialdl::Phase::Download;
    uint64_t started=armGetSystemTick(),last=0;
    bool firstFrame=true;
    auto drawBar=[&](uint64_t done){
        uint64_t denom=phase==specialdl::Phase::Download?total:p->bytes;
        uint64_t clamped=std::min(done,denom);
        unsigned pct=denom?unsigned((clamped*100)/denom):0;
        string heading=phase==specialdl::Phase::Download?tr("Pobieranie","Downloading"):
                       phase==specialdl::Phase::Unpack?tr("Rozpakowywanie na SD","Extracting to SD"):
                       tr("Weryfikacja SHA-256","Verifying SHA-256");
        if(phase==specialdl::Phase::Download){
            uint64_t ms=armTicksToNs(armGetSystemTick()-started)/1000000ULL;
            if(ms>500&&clamped>0){
                uint64_t rate=clamped*1000/ms;
                if(rate)heading+="    "+to_string(rate/1024)+" KiB/s    ~"+to_string((denom-clamped)/rate)+" s";
            }
        }
        ScreenFrame frame;
        text(64,175,26,mint,heading);
        text(64,250,30,white,row.game,1140);
        text(64,325,22,sky,to_string(pct)+"%     /     "+sizeText(clamped)+" / "+sizeText(denom));
        box(64,385,1152,22,card);
        if(pct>0)box(64,385,int(1152ULL*pct/100),22,mint);
        text(64,640,20,amber,tr("B   Anuluj","B   Cancel"));
    };
    auto onPhase=[&](specialdl::Phase next){
        phase=next;
        started=armGetSystemTick();
        last=0;
        firstFrame=true;
        drawBar(0);
    };
    auto dlProg=[&](uint64_t done)->bool{
        if(firstFrame||done-last>=131072||done>=total){
            firstFrame=false;
            last=done;
            drawBar(done);
        }
        padUpdate(&pad);
        if(padGetButtonsDown(&pad)&HidNpadButton_B){cancelled=true;return false;}
        if(padGetButtonsDown(&pad)&HidNpadButton_Plus){quit=true;cancelled=true;return false;}
        return true;
    };
    string err;
    if(row.state==State::LocalUpdate){
        bool ok=specialdl::replace(x,*p,row.version,installed(strtoull(p->id,nullptr,16)),localProgress(row),
            [&]{return specialdl::fetch(x,*p,cfg,dlProg,err,onPhase);},err);
        curl_global_cleanup();
        if(!ok&&!cancelled)reports::error("special.update",err,row.id,row.version);
        note=ok?tr("Zaktualizowano spolszczenie przez Wi-Fi.","Translation updated via Wi-Fi."):
            cancelled?tr("Anulowano pobieranie.","Download cancelled."):err;
        return ok;
    }
    bool fetched=specialdl::fetch(x,*p,cfg,dlProg,err,onPhase);
    curl_global_cleanup();
    if(!fetched){
        if(!cancelled)reports::error("special.dl",err,row.id,row.version);
        note=cancelled?tr("Anulowano pobieranie.","Download cancelled."):err;
        return false;
    }
    auto instProg=localProgress(row);
    if(!special::change(x,*p,row.version,installed(strtoull(p->id,nullptr,16)),State::LocalReady,instProg)){
        reports::error("special.install.after_dl","",row.id,row.version);
        note=tr("Pobrano, ale instalacja została przerwana.","Downloaded, but install was interrupted.");
        return false;
    }
    note=tr("Pobrano i zainstalowano przez Wi-Fi.","Downloaded and installed via Wi-Fi.");
    return true;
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
    if(!gamebuild::prepare("sdmc:",row.id,row.version,file)||file.state!=row.state||file.key!=row.zip){
        reports::error("import.changed","",row.id,row.version);
        note=tr("Plik zmienił się. Sprawdź go ponownie.","File changed. Review it again.");return;
    }
    bool undo=file.state!=State::ImportReady;
    bool generated=!undo&&gamebuild::generated(file);
    {
        ScreenFrame frame;
        text(64,78,26,mint,generated?tr("Test lokalnego IPS • MasaGratoR / FLiNSGM","Local IPS test • MasaGratoR / FLiNSGM"):undo?tr("Cofnąć IPS?","Undo IPS?"):tr("Własny IPS z karty SD","Custom IPS from SD"));
        text(64,151,30,white,row.game,1140);
        text(64,209,21,sky,row.id+"   /   "+file.version);
        text(64,270,19,white,file.name,1140);
        text(64,319,17,muted,"SHA-256   "+file.digest,1140);
        text(64,408,21,amber,generated?tr("Eksperymentalna łatka. Gra może się nie uruchomić.","Experimental patch. The game may fail to start."):
             undo?tr("Aplikacja wyłączy tylko własną łatkę.","Only the managed patch will be disabled.") :
             tr("Ten plik zmienia kod gry. NX nie sprawdza jego autora ani działania.",
                "This file changes game code. NX cannot verify its author or purpose."));
        if(generated)text(64,456,20,white,tr("Ustaw English. Aby cofnąć, na okładce naciśnij A i potwierdź A.",
            "Set English. To undo, press A on the cover and confirm with A."));
        else if(!undo)text(64,456,20,white,tr("Potwierdź tylko dla zaufanego pliku i zgodnego Build ID.",
            "Confirm only if you trust the file and have checked its Build ID."));
        text(64,640,22,mint,undo?tr("A   Cofnij        B   Anuluj","A   Undo        B   Cancel"):
            generated?tr("X   Włącz polski na próbę        B   Anuluj","X   Test Polish        B   Cancel"):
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
    const auto tid=strtoull(row.id.c_str(),nullptr,16);
    bool ok=false;
    if(generated){
        status(tr("Sprawdzam ponownie Build ID","Rechecking Build ID"),row.game,"",0);
        bool cancelled=false;
        gamebuild::Loader loader;
        auto fresh=loader.scan(tid,row.id,row.version,gamebuild::fullMode(),cancelled);
        if(cancelled)return;
        ok=gamebuild::apply("sdmc:",file,fresh,installed(tid));
        if(!ok)reports::error("local-ips.check",fresh.detail,row.id,row.version);
    }else ok=userips::change("sdmc:",file,row.version,undo||installed(tid));
    if(!ok){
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
    plan::PresenceMap presence;
    std::vector<size_t> testRows;
    string lastReport;
    int testCursor=0;
    bool testing=false,allTests=false,reportSaved=false,readyOnly=false;

    void openTests(bool all){
        readyOnly=false;
        testRows=plan::selection(rows,all);
        if(testRows.empty()){all=true;testRows=plan::selection(rows,true);}
        allTests=all;
        testCursor=0;
        testing=!testRows.empty();
    }

    int limit()const{return filtered?matches:int(rows.size());}
    string selected()const{return rows.empty()?string():rows[cursor].id;}
    void locate(const string& id){
        auto it=std::find_if(rows.begin(),rows.end(),[&](const Item& row){return row.id==id;});
        cursor=it==rows.end()?0:int(it-rows.begin());
    }
    // Takes a copy: callers pass the id of a row that sorting may move.
    void focus(const string id){
        locate(id);
        if(cursor<limit())return;
        filtered=false;
        orderLibrary(rows);
        locate(id);
    }
    void rebuild(){
        auto previous=selected();
        testing=false;
        testRows.clear();
        bool full=rows.empty()||rows.size()!=games.size()||rescan;
        if(!full&&changed.empty())return;
        std::map<string,Item> cache;
        if(full){presence.clear();art.clear();}
        else for(auto& row:rows)if(!changed.contains(row.id))cache.emplace(row.id,std::move(row));
        rows.clear();
        rescan=false;
        changed.clear();
        bool skip=false;
        std::map<string,bool> identified;
        for(size_t i=0;i<games.size();++i){
            auto& g=games[i];
            auto cached=cache.find(hexid(g.id));
            if(cached!=cache.end()){
                if(cached->second.state==State::Occupied)identified[cached->first]=false;
                rows.push_back(std::move(cached->second));
                continue;
            }
            if(!g.loaded&&i%12==0){
                if(!appletMainLoop()){quit=true;return;}
                status(tr("Wczytywanie biblioteki","Loading library"),
                       to_string(i+1)+" / "+to_string(games.size()),"",int(i*100/games.size()),false);
            }
            fetch(g,false);
            string id=hexid(g.id);
            bool present=false;
            bool known=R_SUCCEEDED(nsStatus)&&R_SUCCEEDED(nsIsAnyApplicationEntityInstalled(g.id,&present));
            presence[id]=!known?plan::Presence::Unknown:present?plan::Presence::Installed:plan::Presence::Missing;
            auto it=homeCatalog.find(id);
            bool preferCatalog=false;
            if(auto sp=special::resolve("sdmc:",id,g.version);sp&&it!=homeCatalog.end()&&g.version!=sp->version){
                installer::Package cp;
                if(installer::parseManifest(it->second,id,cp)&&installer::supports(cp,g.version)){
                    special::Paths sx("sdmc:",*sp);
                    auto sdir=installer::available(sx.live)?sx.data:sx.live;
                    if(!wonder::matches(sdir+"/nx-owner.txt",id+" "+sp->dataHash+"\n"))
                        preferCatalog=true;
                }
            }
            if(auto p=preferCatalog?nullptr:special::resolve("sdmc:",id,g.version)){
                Item row;
                row.id=id;row.game=g.name;row.version=g.version;
                row.author=p->author;row.release=p->release;row.versions=p->version;row.bytes=special::totalBytes(*p);
                special::Paths x("sdmc:",*p);
                special::Check check{*p,localProgress(row)};
                row.state=skip?State::LocalSkipped:check.inspect(x,row.version,known&&present,true);
                if(quit)return;
                if(check.stopped){skip=true;row.state=State::LocalSkipped;}
                if(row.state==State::LocalManual)identified[id]=true;
                g.managed=row.state==State::LocalActive||row.state==State::LocalRecover||row.state==State::LocalUpdate;
                g.mod=g.managed||row.state==State::LocalManual||exists(content(g.id)+"romfs")||exists(content(g.id)+"ZeldaPL");
                rows.push_back(std::move(row));
            }else if(it!=homeCatalog.end()){
                rows.push_back(batch::inspect("sdmc:",id,g.name,g.version,known&&present,&it->second));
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
                if(row.state!=State::ConfigActive&&gamebuild::prepare("sdmc:",id,row.version,file)){
                    row.state=file.state;
                    row.zip=file.key;
                }
                if(auto profile=language::resolve("sdmc:",id,row.version);profile&&row.state!=State::ImportActive&&row.state!=State::ImportOld){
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
        if(skip)rescan=true;
        if(skip)note=tr("Przerwano rozpoznawanie modów. R ponawia skan.","Mod check stopped. R retries.");
        orderLibrary(rows);
        reportSaved=!skip&&!quit&&R_SUCCEEDED(nsStatus)&&plan::save(rows,presence,lastReport);
        if(!reportSaved&&!skip&&!quit&&!rows.empty()){
            reports::error("tests.write");
            note=tr("Nie zapisano raportu testów.","Could not save test report.");
        }
        ready=matches=0;
        for(auto& row:rows){
            if(priority(row.state)<5)matches++;
            if(row.state==State::Ready||row.state==State::LocalReady)ready++;
        }
        if(!matches||matches==int(rows.size()))filtered=false;
        if(filtered)orderLibrary(rows,false);
        focus(previous);
        if(rows.empty())visible=false;
    }
    void drawGrid(){
        if(rows.empty())return;
        if(testing)drawTests(rows,presence,testRows,testCursor,allTests,reportSaved,readyOnly);
        else drawCatalog(rows,cursor,limit(),matches,art,ready,0,true);
    }
    void input(u64 k){
        if(rows.empty())return;
        if(testing&&!(k&HidNpadButton_R)){
            if(k&HidNpadButton_B){testing=false;return;}
            if(k&HidNpadButton_X){
                if(readyOnly){openTests(false);return;}
                auto items=plan::selection(rows,true);
                std::erase_if(items,[&](size_t i){return !plan::ready(rows[i],plan::presence(presence,rows[i].id));});
                testRows=std::move(items);readyOnly=true;testCursor=0;
                return;
            }
            if(k&HidNpadButton_Y){openTests(!allTests);return;}
            if(testRows.empty())return;
            if(k&HidNpadButton_AnyDown)++testCursor;
            if(k&HidNpadButton_AnyUp)--testCursor;
            if(k&HidNpadButton_ZR)testCursor+=PageSize;
            if(k&HidNpadButton_ZL)testCursor-=PageSize;
            testCursor=std::clamp(testCursor,0,int(testRows.size())-1);
            if(k&HidNpadButton_A){
                focus(rows[testRows[testCursor]].id);
                testing=false;
            }
            return;
        }
        if(k&HidNpadButton_R){
            onlineMenu((padGetButtons(&pad)&HidNpadButton_B)!=0);
            if(!quit)rebuild();
            return;
        }
        if(k&HidNpadButton_B){openTests(false);return;}
        if(k&HidNpadButton_Minus){note=libraryReport();return;}
        if(k&HidNpadButton_AnyDown)cursor+=Columns;
        if(k&HidNpadButton_AnyUp)cursor-=Columns;
        if(k&HidNpadButton_AnyRight)cursor++;
        if(k&HidNpadButton_AnyLeft)cursor--;
        if(k&HidNpadButton_ZR)cursor+=PageSize;
        if(k&HidNpadButton_ZL)cursor-=PageSize;
        if((k&HidNpadButton_Y)&&matches&&matches<int(rows.size())){
            const auto id=selected();
            filtered=!filtered;
            orderLibrary(rows,!filtered);
            locate(id);
            if(cursor>=limit())cursor=0;
        }
        cursor=std::clamp(cursor,0,limit()-1);
        if(!(k&(HidNpadButton_A|HidNpadButton_X)))return;
        auto id=selected();
        auto state=rows[cursor].state;
        if((k&HidNpadButton_A)&&(state==State::ImportReady||state==State::ImportActive||state==State::ImportOld)){
            importAction(rows[cursor]);
            changed.insert(id);
            if(!quit)rebuild();
            return;
        }
        if(auto cfg=localpl::find(id);cfg&&(k&HidNpadButton_A)&&
           (state==State::ConfigReady||state==State::ConfigActive)){
            configAction(rows[cursor],*cfg);
            changed.insert(id);
            if(!quit)rebuild();
            return;
        }
        if(auto p=special::find(id,rows[cursor].version);(k&HidNpadButton_A)&&p&&(state==State::LocalMissing||state==State::LocalUpdate)&&special::hasWifi(*p)){
            downloadAndInstallSpecial(rows[cursor]);
            changed.insert(id);
            if(!quit)rebuild();
            return;
        }
        if((k&HidNpadButton_A)&&special::actionable(state)){
            changeSpecial(rows[cursor]);
            changed.insert(id);
            if(!quit)rebuild();
            return;
        }
        if((k&HidNpadButton_A)&&(id=="010015100B514000"||language::find(id))&&
           (state==State::WonderPatch||state==State::WonderManaged||state==State::WonderOld)){
            changeLanguage(rows[cursor]);
            changed.insert(id);
            if(!quit)rebuild();
            return;
        }
        if((k&HidNpadButton_A)&&state==State::Occupied){
            const string name=rows[cursor].game;
            if(moveOldMod(id,name,false,note)&&!quit)rebuild();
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
