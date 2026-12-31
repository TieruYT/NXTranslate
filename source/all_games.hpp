#pragma once
#include "batch_ui.hpp"
#include "ips_profiles.hpp"
#include "special.hpp"
#include "local_assets.hpp"
#include "nfsmw_pl.hpp"
#include "fable_pl.hpp"

// Unified read-only directory of every game supported by NX Translate:
// Wi-Fi catalog + built-in offline IPS + local special SD packages + local offline unlockers.
namespace allgames {
using std::string;
using std::vector;

enum class Kind : uint8_t { Wifi, Ips, Special, Local, Port };
struct Row {
    string id, game, version, author, detail;
    Kind kind = Kind::Wifi;
    bool owned = false;
};

struct Meta { const char *id, *name, *ver, *author; };
inline constexpr Meta extras[] = {
    // Built-in offline IPS (52 unique games, 54 profiles + Wonder)
    {"010015100B514000","Super Mario Bros. Wonder","1.1.0, 1.2.0, 1.2.1","@masagrator / GPP"},
    {"0100DBF01000A000","Burnout Paradise Remastered","1.0.0","@masagrator / FLiNSGM"},
    {"0100416004C00000","DOOM (2017)","1.4, 1.4.1","@masagrator / FLiNSGM"},
    {"010044500C182000","Sid Meier's Civilization VI","1.2.2, 1.2.19","@masagrator"},
    {"0100D0E00E51E000","Hotline Miami Collection","1.0.3, 2.0.3","@masagrator"},
    {"0100549008C9C000","Mages of Mystralia","1.0.1","@masagrator"},
    {"0100818008004000","Serial Cleaner","1.0.1","@masagrator"},
    {"0100BB000A3AA000","Sniper Elite V2 Remastered","1.0.5","@masagrator"},
    {"010090400D366000","Torchlight II","1.0.3","@masagrator"},
    {"01009040091E0000","Wolfenstein II: The New Colossus","1.2","@masagrator"},
    {"01000EC013EB0000","Autonauts","1.0.2","@masagrator"},
    {"01007900080B6000","Bomber Crew","1.2.0","@masagrator"},
    {"01004AB00A260000","Dark Souls: Remastered","1.0.3","@masagrator"},
    {"0100B1A00D8CE000","DOOM Eternal","1.15","@masagrator"},
    {"010038900DFE0000","What Remains of Edith Finch","1.0.0","@masagrator"},
    {"010072E01CE0E000","F1 Manager 2024","1.11","@masagrator"},
    {"010022700E7D6000","FAR: Lone Sails","1.3","@masagrator"},
    {"0100EB600E914000","Farming Simulator 20","1.1.12.0","@masagrator"},
    {"0100434003C58000","Firefighters: The Simulation","1.1.1","@masagrator"},
    {"010032600C8CE000","Goat Simulator","1.0.3","@masagrator"},
    {"010031D013A4E000","Happy Game","1.0.1","@masagrator"},
    {"0100A0300D1A0000","HELLMUT: The Badass from Hell","1.0.2","@masagrator"},
    {"0100ED90143F8000","Harmony's Odyssey","1.0.2","@masagrator"},
    {"010022A016250000","Hokko Life","1.0.5","@masagrator"},
    {"010040900F032000","Horse Farm","1.0.1","@masagrator"},
    {"01000CA004DCA000","Human Fall Flat","1.5.7","@masagrator"},
    {"01009C8009026000","LIMBO","1.0.0","@masagrator"},
    {"0100BF5006A7C000","Layers of Fear: Legacy","1.0.0","@masagrator"},
    {"0100ED9018B9E000","My Fantastic Ranch","1.0.0","@masagrator"},
    {"010029B0118E8000","Need for Speed Hot Pursuit Remastered","1.0.3","@masagrator"},
    {"0100D210177C6000","Oddworld: Soulstorm","1.1.3","@masagrator"},
    {"0100E5900F49A000","Othercide","1.3.0.5","@masagrator"},
    {"01008D4007A1E000","Outlast","v65536","@masagrator"},
    {"0100DE70085E8000","Outlast 2","1.0.0","@masagrator"},
    {"0100F28011892000","Overcooked! All You Can Eat","1.0.11, 1.0.12","@masagrator / Tieru"},
    {"010087701B092000","Persona 5 Tactica","1.1.0","@masagrator"},
    {"010002100CDCC000","Peaky Blinders: Mastermind","1.0, 1.1","@masagrator"},
    {"0100437004170000","Portal Knights","1.7.2","@masagrator"},
    {"01002EE00DC02000","Railway Empire","1.14.2","@masagrator"},
    {"0100B770159B8000","Sine","1.0.1","@masagrator"},
    {"010069C01AB82000","Shin Megami Tensei V: Vengeance","1.0.3","@masagrator"},
    {"010075A00BA14000","Sniper Elite 3","1.0.1","@masagrator"},
    {"01008D100D43E000","Saints Row IV","1.8.0","@masagrator"},
    {"0100EF200DA60000","The Survivalists","1.0.7","@masagrator"},
    {"0100605008268000","Titan Quest","1.0.5.2","@masagrator"},
    {"010015F005C8E000","Tricky Towers","1.0.2","@masagrator"},
    {"010095F010568000","The Wanderer: Frankenstein's Creature","1.1.1","@masagrator"},
    {"010099700B01A000","Valiant Hearts: The Great War","1.0.0","@masagrator"},
    {"01009AD00BFD0000","When Ski Lifts Go Wrong","1.1","@masagrator"},
    {"01001AE005166000","Worms W.M.D","1.1.3","@masagrator"},
    {"0100DF100B97C000","X-Morph: Defense","1.0.1","@masagrator"},
    {"0100C7300EEE4000","Zombie Army Trilogy","1.0.2","@masagrator"},
    // Special SD packages (14 releases, 13 unique IDs)
    {"0100DE600BEEE000","Saints Row: The Third","1.6.1","@masagrator"},
    {"0100830004FB6000","L.A. Noire","1.2","@masagrator / PC"},
    {"0100F2C0115B6000","The Legend of Zelda: Tears of the Kingdom","1.4.2 / 1.4.3","pogo"},
    {"010055D009F78000","Fire Emblem: Three Houses","1.2.0","Niux"},
    {"010069401ADB8000","Unicorn Overlord","1.05","pogo"},
    {"010006E0230AC000","Tales of Eternia Remastered","2.1.0","talesofmaniac"},
    {"01005E701D168000","Tales of Graces f Remastered","1.0.3","talesofmaniac"},
    {"01007A2027548000","Trails in the Sky 2nd Chapter","1.0.3","pogo"},
    {"010067300059A000","Mario + Rabbids Kingdom Battle","1.9.589692","pogo"},
    {"0100317013770000","Mario + Rabbids Sparks of Hope","1.6.2225577","pogo"},
    {"010049900F546000","Super Mario 3D All-Stars","1.1.1","Gracek"},
    {"0100AC20128AC000","Chrono Cross: Radical Dreamers Ed.","1.0.3","talesofmaniac"},
    {"0100E65002BB8000","Stardew Valley","1.6.15.13","DNKSH Team / MartinJHN"},
    {"010007B010FCC000","Sniper Elite 4","1.0.3","@masagrator"},
    {"01007BB017812000","Portal","1.0.3","@masagrator"},
    {"0100ABD01785C000","Portal 2","1.0.3","@masagrator"},
    {"0100854015868000","Star Wars: Knights of the Old Republic","1.0.4","LEM • port: Tieru"},
    {"0100B2C016252000","Star Wars: Knights of the Old Republic II – The Sith Lords","1.0.4","KotOR2.pl • port: Tieru"},
    {"0100D680194B2000","Pikmin 2","1.1.0","SianokosyNadBugiem"},
    {"0100DFC01D57A000","Worms Armageddon: Anniversary Edition","1.0.2","TheMasterWojak • port: Tieru"},
    {"010060801843A000","Rubber Bandits","1.6.2.21856","@masagrator"},
    {"0100207007EB2000","Smoke and Sacrifice","1.2.1","@masagrator"},
    {"0100BA4026E94000","Castlevania: Belmont's Curse","1.1.4 / 1.1.5","Liv (Rogue Translators) • port Switch: Tieru"},
    {"0100633007D48000","Hollow Knight","1.5.12620","Spitfire • port + font PL: Tieru"},
    // Local offline unlockers (verified + experimental)
    {"01005FF002E2A000","Rayman Legends: Definitive Edition","loc8","Ubisoft (ukryty PL) / Tieru"},
    {"01006FD0080B2000","Overcooked! 2","1.0.19","@masagrator / FLiNSGM"},
    {"0100E6B00DEA4000","Mutant Year Zero: Road to Eden","4.0.23280","@masagrator / FLiNSGM"},
    {"010002B00C534000","American Fugitive","test","@masagrator / FLiNSGM"},
    {"01000CB00D094000","Bad Dream: Coma","test","@masagrator / FLiNSGM"},
    {"010089D00E236000","Boulder Dash 30th (JP)","test","@masagrator / FLiNSGM"},
    {"0100DB20107BE000","Boulder Dash 30th (EU/US)","test","@masagrator / FLiNSGM"},
    {"0100A42004718000","BRAWL","test","@masagrator / FLiNSGM"},
    {"0100F5500FA0E000","Castle of No Escape 2","test","@masagrator / FLiNSGM"},
    {"01009BC00B872000","City of Brass","test","@masagrator / FLiNSGM"},
    {"0100DCF0093EC000","Everspace - Stellar Edition","test","@masagrator / FLiNSGM"},
    {"01007510040E8000","FIA European Truck Racing","test","@masagrator / FLiNSGM"},
    {"010086B00BB50000","Farm Together","test","@masagrator / FLiNSGM"},
    {"010069400B6BE000","For The King","test","@masagrator / FLiNSGM"},
    {"0100A8200C372000","Headsnatchers","test","@masagrator / FLiNSGM"},
    {"010044500CF8E000","Hellblade: Senua's Sacrifice","test","@masagrator / FLiNSGM"},
    {"01002FC00412C000","Little Nightmares Complete Ed.","test","@masagrator / FLiNSGM"},
    {"010048200B606000","Mars or Die!","test","@masagrator / FLiNSGM"},
    {"01006C100EC08000","Minecraft Dungeons","test","@masagrator / FLiNSGM"},
    {"01005E700ABB8000","Oddworld: New 'n' Tasty","test","@masagrator / FLiNSGM"},
};

inline const Meta* meta(const string& id){
    for(const auto& m:extras)if(id==m.id)return &m;
    return nullptr;
}

inline vector<Row> collect(const std::map<string,string>& catalog,const std::map<string,string>& names,
                           const std::set<string>& owned){
    vector<Row> rows;
    std::set<string> seen;
    for(const auto& [id,raw]:catalog){
        seen.insert(id);
        installer::Package p;
        string author="—",ver="-",rel="";
        if(installer::parseManifest(raw,id,p)){author=p.author;ver=p.versions;rel=p.release;}
        auto nm=names.find(id);
        rows.push_back({id,nm!=names.end()?nm->second:id,ver,author,rel,Kind::Wifi,owned.contains(id)});
    }
    for(const auto& p:language::profiles){
        if(!seen.insert(p.id).second)continue;
        auto m=meta(p.id);
        rows.push_back({p.id,m?m->name:p.id,p.version,m?m->author:"@masagrator","IPS offline",Kind::Ips,owned.contains(p.id)});
    }
    if(seen.insert("010015100B514000").second){
        auto m=meta("010015100B514000");
        rows.push_back({m->id,m->name,m->ver,m->author,"IPS offline",Kind::Ips,owned.contains(m->id)});
    }
    for(const auto& p:special::profiles){
        if(!seen.insert(p.id).second)continue;
        auto m=meta(p.id);
        rows.push_back({p.id,m?m->name:p.id,m?m->ver:p.version,p.author,*p.label?p.label:"SD pack",Kind::Special,owned.contains(p.id)});
    }
    for(const auto& m:extras){
        if(!seen.insert(m.id).second)continue;
        rows.push_back({m.id,m.name,m.ver,m.author,"Offline",Kind::Local,owned.contains(m.id)});
    }
    rows.push_back({"NFSMW-NX","Need for Speed: Most Wanted (2005)","Xbox 360","EA (ukryty PL) / Tieru","nfsmw-nx",Kind::Port,nfsmw::detect("sdmc:")});
    rows.push_back({"FABLE-NX","Fable: The Lost Chapters","Xbox / fable-nx","PC PL: Microsoft / Lionhead • Kuziem • port: Tieru","fable-nx",Kind::Port,fablepl::detect("sdmc:")});
    std::sort(rows.begin(),rows.end(),[](const Row& a,const Row& b){
        if(a.owned!=b.owned)return a.owned>b.owned;
        string la=a.game,lb=b.game;
        for(char& c:la)c=std::tolower(static_cast<unsigned char>(c));
        for(char& c:lb)c=std::tolower(static_cast<unsigned char>(c));
        return la<lb;
    });
    return rows;
}

inline string kindLabel(Kind k){
    switch(k){
    case Kind::Wifi:return "Wi-Fi";
    case Kind::Ips:return "IPS offline";
    case Kind::Special:return tr("Paczka SD","SD pack");
    case Kind::Local:return tr("PL offline","PL offline");
    case Kind::Port:return tr("Port *-nx","*-nx port");
    }
    return "-";
}
}
