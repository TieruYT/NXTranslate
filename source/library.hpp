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

inline void changeWonder(const Item& row){
    bool undo=row.state==State::WonderManaged||row.state==State::WonderOld;
    auto patch=undo?wonder::active("sdmc:"):wonder::select(row.version);
    if(!patch||wonder::inspect("sdmc:",row.version)!=row.state){
        note=tr("Stan IPS zmienił się. Spróbuj ponownie.","IPS status changed. Try again.");return;
    }
    {
        ScreenFrame frame;
        text(64,84,26,mint,undo?tr("Cofnąć łatkę IPS?","Undo IPS patch?"):tr("Włączyć polski przez IPS?","Enable Polish via IPS?"));
        text(64,175,34,white,row.game,1140);
        text(64,235,22,sky,tr("Gra  ","Game  ")+row.version+"     /     IPS  "+patch->version+"     /     masagrator • Graj Po Polsku");
        text(64,320,22,white,undo?tr("Łatka NX wróci do lokalnego Inbox. Możesz ją włączyć ponownie.",
            "The NX patch returns to the local Inbox. You can enable it again."):
            tr("Łatka wymusi polski język przy kolejnym uruchomieniu gry.",
               "The patch forces Polish on the next game launch."));
        text(64,376,20,muted,"SD  /  atmosphere  /  exefs_patches  /  NXTranslate-WonderPL");
        text(64,640,22,mint,tr("A   Potwierdź        B   Anuluj","A   Confirm        B   Cancel"));
    }
    bool released=false;
    while(true){
        if(!proceed())return;
        if(!(padGetButtons(&pad)&HidNpadButton_A))released=true;
        if(released&&(padGetButtonsDown(&pad)&HidNpadButton_A))break;
        svcSleepThread(16000000);
    }
    if(!wonder::change("sdmc:",row.version,row.state,undo||installed(wonder::Title)))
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
    if(!special::change(x,*p,row.version,installed(strtoull(p->id,nullptr,16)),row.state,progress))
        note=cancelled?tr("Anulowano przed zapisem.","Cancelled before writing."):tr("Przerwano. Sprawdź stan paczki przed grą.","Stopped. Check package status before playing.");
    else note=install?tr("Zainstalowano z SD.","Installed from SD."):tr("Cofnięto do folderu lokalnego.","Returned to local storage.");
    return !cancelled;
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
        if(k&HidNpadButton_Minus){note=saveLibrary();return;}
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
        if((k&HidNpadButton_A)&&special::actionable(state)){
            if(changeSpecial(rows[cursor])&&!quit)rebuild();
            return;
        }
        if((k&HidNpadButton_A)&&id=="010015100B514000"&&
           (state==State::WonderPatch||state==State::WonderManaged||state==State::WonderOld)){
            changeWonder(rows[cursor]);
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
