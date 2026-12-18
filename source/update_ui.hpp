#pragma once
#include "update.hpp"

namespace updater {
inline string launchedPath;
inline string message;
// Only the embedded key and CA are allowed for code updates. Never consult
// the optional SD/LAN feed, even when it contains a valid package signature.
inline bool checkApplication(FeedAssets& assets){
    message.clear();
    status(tr("Sprawdzam aktualizacje programu","Checking for app updates"),"NX Translate   /   "+string(Current));
    Release release;
    auto state=check(release,[](uint64_t){return proceed();});
    if(state==State::Cancelled)return false;
    if(state!=State::Ready){
        reports::error("update.check",std::to_string(int(state)));
        message=state==State::Invalid?tr("Odrzucono podpis lub dane aktualizacji.","App update signature or data invalid."):
            tr("Brak danych o aktualizacji aplikacji.","App update information unavailable.");
        return true;
    }
    if(versionCode(release.version)<=versionCode(Current)){
        message=tr("Aplikacja jest aktualna.","App is up to date.");
        return true;
    }
    message="NX Translate "+release.version+tr(" jest dostępny."," is available.");
    {
        ScreenFrame frame;
        text(64,78,23,mint,tr("Aktualizacja przez Wi-Fi","Wi-Fi update"));
        text(64,178,38,white,"NX Translate     "+string(Current)+"    →    "+release.version);
        text(64,245,23,sky,"GitHub     /     TieruYT     /     "+queueui::sizeText(release.size)+"     /     Ed25519");
        text(64,344,23,white,tr("Zachowam kopię obecnej wersji na SD. Po aktualizacji uruchom program ponownie.",
                                 "Your current version will be backed up on SD. Reopen the app after updating."));
        text(64,411,19,muted,launchedPath,1130);
        text(64,643,24,mint,tr("A   Pobierz i zainstaluj           B   Później","A   Download and install           B   Later"));
    }
    bool confirmed=false;
    while(appletMainLoop()){
        padUpdate(&pad);
        auto k=padGetButtonsDown(&pad);
        if(k&HidNpadButton_Plus){quit=true;return false;}
        if(k&HidNpadButton_B)return true;
        if(k&HidNpadButton_A){confirmed=true;break;}
        svcSleepThread(16000000);
    }
    if(!confirmed){quit=true;return false;}
    if(queueui::freeSdBytes()<release.size+4*1024*1024){
        reports::error("update.space");
        note=tr("Za mało miejsca na SD.","Insufficient SD space.");return false;
    }
    u64 last=0;
    state=download(launchedPath,release,[&](uint64_t bytes){
        if(!proceed())return false;
        auto now=armGetSystemTick();
        if(!last||armTicksToNs(now-last)>120000000ULL){
            int pct=int(bytes*100/release.size);
            status(tr("Pobieranie aktualizacji","Downloading update"),"NX Translate "+release.version,
                   to_string(pct)+" %",pct);
            last=now;
        }
        return true;
    });
    if(state!=State::Ready){
        if(state!=State::Cancelled)reports::error("update.download",std::to_string(int(state)));
        if(state==State::Invalid)note=tr("Sprawdź ścieżkę NRO w /switch/ i istniejące kopie .bak.",
                                        "Check the NRO path under /switch/ and existing .bak files.");
        else if(state==State::Cancelled)note=tr("Anulowano aktualizację.","Update cancelled.");
        else note=tr("Błąd pobierania. Sprawdź Wi-Fi, kartę SD i plik .partial.",
                     "Download failed. Check Wi-Fi, SD and the .partial file.");
        return false;
    }
    // libnx holds a handle on the running NRO until the self mount is closed.
    romfsUnmount("romfs");
    assets.mounted=false;
    {
        ScreenFrame frame;
        text(64,205,29,mint,tr("Weryfikacja SHA-256 i instalacja","Verifying SHA-256 and installing"));
        text(64,290,21,white,tr("Nie wyłączaj konsoli.","Keep the console powered on."));
    }
    appletLockExit();
    auto result=activate(launchedPath,release,::rename);
    appletUnlockExit();
    if(result!=Result::Success)reports::error("update.activate",std::to_string(int(result)));
    if(result!=Result::Success&&result!=Result::Recovery)unlink((launchedPath+".partial").c_str());
    if(result==Result::Success||result==Result::Recovery){
        bool ok=result==Result::Success;
        {
            ScreenFrame frame;
            text(64,150,30,ok?mint:amber,ok?"NX Translate "+release.version:
                 tr("Przywróć kopię ręcznie.","Restore the backup manually."));
            text(64,239,22,white,ok?tr("Zaktualizowano. Otwórz ponownie w hbmenu.","Updated. Reopen from hbmenu."):
                tr("Zmień nazwę kopii na ścieżkę programu.","Rename the backup to the application path."));
            text(64,320,19,muted,backup(launchedPath),1150);
            text(64,375,19,muted,launchedPath,1150);
            text(64,648,22,mint,tr("A   Wyjdź do hbmenu","A   Exit to hbmenu"));
        }
        while(appletMainLoop()){
            padUpdate(&pad);
            if(padGetButtonsDown(&pad)&(HidNpadButton_A|HidNpadButton_Plus|HidNpadButton_B))break;
            svcSleepThread(16000000);
        }
        quit=true;
    }else note=tr("Aktualizacja odrzucona. Zachowano obecną wersję.","Update rejected. Current version kept.");
    return false;
}
}
