#pragma once
void manageTranslation(){
    auto& game=games[pos];
    if(game.manual){
        note=tr("Spolszczenie wgrano ręcznie. NX Translate nie zmienia jego plików.",
                "Manual translation. NX Translate leaves its files untouched.");
        return;
    }
    const string id=hexid(game.id),inbox=string(Home)+"/inbox/"+id;
    const bool undo=exists(content(game.id)+"nxt.txt");
    const string current="sdmc:/atmosphere/contents/"+id;
    installer::Package pack;
    const bool ready=installer::parse(undo?current:inbox,id,pack);
    bool stored=false;
    if(!undo&&ready&&!installer::available(current)){
        stored=queueui::moveOldMod(id,game.name,false,note);
        if(!stored)return;
    }
    if(!undo&&!installer::available(current)){
        reports::error("installer.occupied","",id,game.version);
        note=tr("Folder gry w contents już istnieje. Pozostawiono go bez zmian.",
                "This game already has a contents folder. No changes made.");return;
    }
    if(undo&&!installer::missing(inbox)){
        reports::error("installer.inbox_occupied","",id,game.version);
        note=tr("Przenieś nową paczkę z inbox na PC, aby zrobić miejsce na poprzednią.",
                "Move the incoming folder to your PC first to make space for the installed package.");return;
    }
    // Not right after storing: the free folder is meant for the translation.
    if(!undo&&!stored&&installer::storedLast("sdmc:",id)&&
       (queueui::offerStoredMod(id,game.name,note)||quit||!ready))return;
    if(!ready){
        reports::error("installer.manifest","",id,game.version);
        note=tr("Brak poprawnej paczki. Skopiuj folder ID do switch/NXTranslate/inbox/.",
                "Missing or invalid package. Copy the ID folder into switch/NXTranslate/inbox/.");return;
    }
    string trial;
    if(!undo&&!installer::supports(pack,game.version)&&
       !queueui::reviewInboxTrial(id,game.name,game.version,pack.zip,trial,note))return;
    auto action=undo?tr("Wycofaj tłumaczenie do inbox","Move translation back to inbox"):
                     tr("Zainstaluj tłumaczenie","Install translation");
    if(trial.empty()){
        ScreenFrame frame;
        text(64,72,29,mint,action);
        text(64,141,33,white,game.name,1140);
        text(64,189,22,muted,id+"     /     v"+game.version);
        text(64,261,23,white,tr("Autor   ","Author   ")+pack.author,1130);
        text(64,309,22,white,tr("Wydanie   ","Release   ")+pack.release+"     /     "+pack.language,1130);
        text(64,357,21,muted,pack.source,1130);
        text(64,411,22,white,to_string(pack.files.size())+tr(" plików     /     "," files     /     ")+
             to_string((pack.bytes+1023)/1024)+" KiB     /     ZIP SHA-256   "+pack.zip.substr(0,12));
        text(64,469,22,pack.versions=="-"?amber:mint,pack.versions=="-"?
            tr("Brak danych o zgodności. Sprawdź wersję u autora.","Compatibility unknown. Check the author's notes."):
            tr("Wersje gry   ","Game versions   ")+pack.versions,1130);
        text(64,550,21,amber,tr("Zamknij grę przed zmianą. Instaluj tylko paczki z zaufanych źródeł.",
                               "Close the game before making changes. Use only trusted packages."));
        text(64,645,23,white,tr("A   Potwierdź i sprawdź pliki       B   Anuluj","A   Confirm and verify files       B   Cancel"));
    }
    if(trial.empty()){
        bool released=false;
        while(true){
            if(!proceed()){note=tr("Anulowano.","Cancelled.");return;}
            if(!(padGetButtons(&pad)&HidNpadButton_A))released=true;
            if(released&&(padGetButtonsDown(&pad)&HidNpadButton_A))break;
            svcSleepThread(16000000);
        }
    }
    bool cancelled=false;
    u64 last=0;
    auto rc=installer::movePackage("sdmc:",id,game.version,undo,pack.zip,[&](uint64_t bytes){
        if(!proceed()){cancelled=true;return false;}
        auto now=armGetSystemTick();
        if(!last||armTicksToNs(now-last)>100000000ULL){
            int pct=int(std::min<uint64_t>(100,bytes*100/pack.bytes));
            status(action,game.name,"SHA-256    "+to_string(pct)+" %",pct);
            last=now;
        }
        return true;
    },trial.empty()?nullptr:&trial);
    if(!cancelled&&rc!=installer::Result::Success)
        reports::error(undo?"installer.undo":"installer.install",to_string(int(rc)),id,game.version);
    if(cancelled)note=tr("Anulowano. Bez zmian.","Cancelled. No changes.");
    else if(rc==installer::Result::Success){
        game.managed=game.mod=!undo;
        game.ready=undo;
        note=undo?tr("Wycofano. Paczka jest ponownie w inbox.","Removed. Package returned to inbox."):
                  tr("Zainstalowano. Uruchom grę ponownie. ZR pozwala wycofać paczkę.",
                     "Installed. Restart the game. ZR lets you remove the translation.");
        if(undo)queueui::offerStoredMod(id,game.name,note);
    }else if(rc==installer::Result::Storage)note=tr("Błąd przenoszenia na SD. Sprawdź foldery i odśwież przez Y.",
                                                   "SD move failed. Check folders and refresh with Y.");
    else note=tr("Wstrzymano. Konflikt, niepełna paczka lub zmienione pliki.","Stopped. Conflict, incomplete package or changed files.");
}
