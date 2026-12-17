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
            if(it!=homeCatalog.end()){
                rows.push_back(batch::inspect("sdmc:",id,g.name,g.version,installed(g.id),&it->second));
                rows.back().selected=false;
            }else{
                Item row;
                row.id=id;row.game=g.name;row.version=g.version;
                row.state=homeCatalog.empty()?State::Unchecked:State::NoCatalog;
                row.state=g.id==0x010015100B514000ULL?official::wonder("sdmc:",row.version):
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
            if(row.state==State::Ready)ready++;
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
