#pragma once
#include "batch_ui.hpp"
#include "ips_profiles.hpp"
#include "special.hpp"
#include "local_assets.hpp"

// Unified read-only directory of every game supported by NX Translate:
// Wi-Fi catalog + built-in offline IPS + local special SD packages + local offline unlockers.
namespace allgames {
using std::string;
using std::vector;

enum class Kind : uint8_t { Wifi, Ips, Special, Local };
struct Row {
    string id, game, version, author, detail;
    Kind kind = Kind::Wifi;
    bool owned = false;
};

struct Meta { const char *id, *name, *ver, *author; };
inline constexpr Meta extras[] = {
    // Built-in offline IPS (11)
    {"010015100B514000","Super Mario Bros. Wonder","1.1.0, 1.2.0, 1.2.1","@masagrator / GPP"},
    {"0100DBF01000A000","Burnout Paradise Remastered","1.0.0","@masagrator / FLiNSGM"},
    {"0100416004C00000","DOOM (2017)","1.4","@masagrator / FLiNSGM"},
    {"010044500C182000","Sid Meier's Civilization VI","1.2.2","@masagrator"},
    {"010027400CDC6000","Divinity: Original Sin 2","1.0.5","@masagrator"},
    {"0100D0E00E51E000","Hotline Miami Collection","1.0.3","@masagrator"},
    {"0100549008C9C000","Mages of Mystralia","1.0.1","@masagrator"},
    {"0100818008004000","Serial Cleaner","1.0.1","@masagrator"},
    {"0100BB000A3AA000","Sniper Elite V2 Remastered","1.0.5","@masagrator"},
    {"010090400D366000","Torchlight II","1.0.3","@masagrator"},
    {"01009040091E0000","Wolfenstein II: The New Colossus","1.2","@masagrator"},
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
    // Local offline unlockers (verified + experimental)
    {"01005FF002E2A000","Rayman Legends: Definitive Edition","loc8","Ubisoft (ukryty PL)"},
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
    }
    return "-";
}
}
