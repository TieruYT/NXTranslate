#pragma once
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
inline void tileArt(int x,int y,const Item& row,const vector<u32>& image){
    if(image.size()==128*128){
        for(int j=0;j<128;j++)std::copy_n(image.data()+j*128,128,pixels+(y+j)*stride+x);
        return;
    }
    // A readable title monogram when the console has no icon for the game.
    unsigned seed=0;
    for(unsigned char c:row.id)seed=seed*31+c;
    constexpr int tones[]={RGBA8_MAXALPHA(47,76,122),RGBA8_MAXALPHA(74,61,119),
        RGBA8_MAXALPHA(29,91,103),RGBA8_MAXALPHA(115,59,80)};
    box(x,y,128,128,tones[seed%4]);
    box(x+12,y+12,26,4,mint);
    string initials;
    bool start=true;
    for(unsigned char ch:row.game){
        if(start&&ch<128&&std::isalnum(ch))initials+=char(std::toupper(ch));
        start=(ch==' '||ch=='-'||ch==':');
        if(initials.size()==3)break;
    }
    text(x+11,y+79,30,white,initials.empty()?"NX":initials,113);
    text(x+12,y+113,14,muted,row.id.substr(8),110);
}
inline u32 tone(State state){
    if(state==State::Ready)return mint;
    if(state==State::External||state==State::Installed)return sky;
    if(state==State::Outside||state==State::Absent)return muted;
    return amber;
}
inline void drawCatalog(const List& rows,int cursor,int limit,int own,Art& art,int count,uint64_t total){
    int first=cursor/PageSize*PageSize,end=std::min(first+PageSize,limit);
    if(art.size()+size_t(end-first)>24)art.clear();
    for(int i=first;i<end;i++)if(!art.contains(rows[i].id)){
        art.emplace(rows[i].id,artwork(rows[i]));
    }
    ScreenFrame frame;
    box(42,34,6,30,mint);
    text(64,60,29,white,tr("Katalog spolszczeń","Translation catalog"));
    bool mine=own&&limit==own;
    text(435,58,21,mint,(mine?tr("Moje gry","My games"):tr("Wszystkie","All games"))+
        "   /   "+to_string(limit));
    text(728,58,20,muted,to_string(first/PageSize+1)+"  /  "+to_string((limit+PageSize-1)/PageSize));
    text(879,58,20,mint,tr("Wybrano  ","Selected  ")+to_string(count)+"    •    "+sizeText(total),360);
    for(int i=first;i<end;i++){
        auto& row=rows[i];
        int x=42+(i%Columns)*205,y=94+((i-first)/Columns)*244;
        if(i==cursor)box(x-3,y-3,198,236,mint);
        box(x,y,192,230,i==cursor?active:card);
        tileArt(x+32,y+13,row,art.at(row.id));
        if(row.selected){
            box(x+146,y+9,34,30,mint);
            text(x+154,y+32,22,bg,"+");
        }
        text(x+12,y+174,18,white,row.game,168);
        text(x+12,y+207,15,tone(row.state),label(row.state),170);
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
    text(895,261,19,tone(row.state),label(row.state),322);
    box(895,280,321,1,active);
    text(895,315,16,muted,tr("Autorzy","Authors"));
    text(895,342,19,white,row.author,320);
    text(895,381,16,muted,tr("Wydanie   /   rozmiar","Release   /   size"));
    text(895,408,18,white,row.release+"   /   "+sizeText(row.bytes),320);
    text(895,447,16,muted,tr("Gra   /   wymagana wersja","Game   /   required version"));
    text(895,474,18,white,(row.version.empty()?"—":row.version)+"   /   "+row.versions,320);
    if(row.state==State::External){
        text(895,515,17,sky,tr("Pliki PL zgodne z katalogiem.","PL files match the catalog."),320);
        text(895,541,17,muted,tr("Tylko odczyt. Bez zmian na SD.","Read only. No SD changes."),320);
    }else if(row.state==State::Occupied)
        text(895,525,17,amber,tr("Inny mod. Folder chroniony.","Other mod. Folder protected."),320);
    else if(row.state==State::Update)
        text(895,525,17,amber,tr("Zainstalowano   ","Installed   ")+row.installedRelease,320);
    text(42,617,19,muted,tr("D-pad   Wybierz       L / R   Strona","D-pad   Select       L / R   Page"));
    if(own&&own<int(rows.size()))text(540,617,19,sky,mine?tr("Y   Cały katalog","Y   Full catalog"):tr("Y   Moje gry","Y   My games"));
    box(42,642,1196,1,card);
    text(42,686,21,white,tr("X   Zaznacz / odznacz","X   Toggle"));
    text(431,686,21,mint,count?tr("A   Sprawdź zaznaczone","A   Review selection"):tr("A   Sprawdź wybraną grę","A   Review this game"));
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
        if(k&HidNpadButton_B)return false;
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
        bool eligible=item.state==State::Ready||item.state==State::Update;
        if((k&HidNpadButton_X)&&eligible)item.selected=!item.selected;
        else if((k&HidNpadButton_A)&&(count||eligible)){
            if(!count)item.selected=true;
            return true;
        }
        dirty=k!=0;
        svcSleepThread(16000000);
    }
    quit=true;return false;
}
}
