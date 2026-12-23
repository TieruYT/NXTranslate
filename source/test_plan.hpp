#pragma once
#include "batch_ui.hpp"
#include "build_scan.hpp"
#include "special.hpp"
#include "local_pl.hpp"

namespace queueui::plan {
enum class Presence { Unknown, Installed, Missing };
using PresenceMap=std::map<string,Presence>;
inline Presence presence(const PresenceMap& map,const string& id){
    auto it=map.find(id);
    return it==map.end()?Presence::Unknown:it->second;
}
// The local test build groups the current test cases on a single page.
// A filtered view only contains titles actually enumerated by the console.
inline constexpr const char* group[]={
    "0100000000010000", "0100E6B00DEA4000", special::Saints3, special::Noire,
    "0100DBF01000A000", "0100416004C00000", "010007B010FCC000", "01008D100D43E000"
};
inline std::vector<size_t> selection(const List& rows,bool all){
    std::vector<size_t> result;
    if(all){
        for(size_t i=0;i<rows.size();++i)result.push_back(i);
    }else{
        for(auto id:group)for(size_t i=0;i<rows.size();++i)
            if(rows[i].id==id){result.push_back(i);break;}
    }
    return result;
}
inline bool missingEntry(const Item& r){
    return r.state==State::NoCatalog||r.state==State::Unchecked;
}
inline bool ready(const Item& r,Presence p){
    if(p!=Presence::Installed)return false;
    return r.state==State::Ready||r.state==State::Update||batch::canTry(r)||
           r.state==State::ImportReady||r.state==State::WonderPatch||
           r.state==State::ConfigReady||r.state==State::LocalReady;
}
inline string method(const Item& r){
    if(r.id=="010007B010FCC000")return "IPS+PC-assets";
    if(r.id=="010015100B514000"||language::find(r.id))return "built-in-IPS";
    if(gamebuild::target(r.id))return "local-IPS";
    if(special::find(r.id))return "local-package";
    if(auto p=localpl::find(r.id))return p->kind==localpl::Kind::Probe?"Unity/IPS":"local-RomFS";
    if(userips::supported(r.id))return "import-IPS";
    return r.manifest.empty()?"-":"catalog";
}
inline bool automatic(const Item& r){
    return r.state==State::ImportReady&&!gamebuild::get(r.id).patch.empty()&&
        r.zip=="user-"+r.version+"-"+batch::hash(gamebuild::get(r.id).build+".ips:"+batch::hash(gamebuild::get(r.id).patch));
}
inline string nextStep(const Item& r,Presence p){
    if(p==Presence::Missing)return tr("Zainstaluj grę","Install the game");
    if(p==Presence::Unknown)return tr("Sprawdź instalację w HOME","Check installation in HOME");
    if(automatic(r))return tr("A na okładce • test IPS","A on cover • test IPS");
    if(missingEntry(r)){
        if(r.id=="010007B010FCC000")return tr("Brak zasobów PL • IPS nie wystarczy","Missing PL files • IPS alone insufficient");
        if(r.id=="01008D100D43E000")return tr("Potrzebna osobna paczka dla IV","Requires a separate IV pack");
        auto cfg=localpl::find(r.id);
        if(cfg&&cfg->kind==localpl::Kind::Probe)
            return tr("Uruchom z R • próba Unity","Launch with R • Unity test");
        if(gamebuild::target(r.id)&&gamebuild::get(r.id).detail.find("main-")!=string::npos)
            return tr("Sprawdź ExeFS na SD","Check ExeFS on SD");
        if(gamebuild::target(r.id)&&!gamebuild::get(r.id).detail.empty())
            return gamebuild::get(r.id).detail.starts_with("full-mode")?tr("Uruchom aplikację przez R","Launch app with R"):
                tr("Sprawdź raport • Build ID","Review Build ID report");
        if(userips::supported(r.id))return tr("Potrzebny IPS dla tej wersji","Matching IPS required");
    }
    if(batch::canTry(r))return tr("Sprawdź zgodność przed próbą","Review before trying");
    switch(r.state){
    case State::Ready:return tr("Pobierz przez Wi-Fi","Download via Wi-Fi");
    case State::Update:return tr("Sprawdź aktualizację PL","Review translation update");
    case State::Installed:case State::External:case State::LocalManual:case State::LocalActive:
    case State::ConfigActive:case State::WonderManaged:case State::WonderDetected:
    case State::ImportActive:return tr("Uruchom grę bez R","Launch normally without R");
    case State::ConfigReady:return tr("Wybierz A na okładce","Press A on the cover");
    case State::ConfigHost:return tr("Uruchom tę grę z R","Launch this game with R");
    case State::LocalReady:return tr("Zainstaluj z SD","Install from SD");
    case State::ImportReady:return tr("Sprawdź IPS i Build ID","Review IPS and Build ID");
    case State::Official:return tr("Sprawdź język w grze","Check language in game");
    case State::Occupied:return tr("A na okładce • odłóż stary mod","A on cover • set mod aside");
    case State::LocalConflict:case State::ConfigConflict:
        return tr("Sprawdź istniejący mod","Check existing mod");
    default:return label(r.state);
    }
}
inline string shortStatus(const Item& r){
    if(automatic(r))return tr("Test IPS • lokalnie","Local IPS test");
    if(missingEntry(r)){
        if(r.id=="010007B010FCC000")return tr("Brak plików PL","Missing PL files");
        if(r.id=="01008D100D43E000")return tr("Brak paczki IV","IV pack missing");
        if(gamebuild::target(r.id)){
            auto& info=gamebuild::get(r.id);
            if(info.detail.find("main-missing")!=string::npos)return tr("Potrzebny plik main","Need main file");
            if(info.detail.find("main-mismatch")!=string::npos)return tr("Inny plik main","Wrong main file");
            if(!info.detail.empty())return info.build.empty()?tr("Brak Build ID","No Build ID"):
                 info.detail.starts_with("full-mode")?tr("Uruchom z R","Launch with R"):tr("Brak dopasowania","No match");
            return tr("Potrzebny IPS","IPS needed");
        }
    }
    if(r.state==State::ConfigReady&&localpl::verifiedUnity(r.id,r.version))return "PL • offline";
    return label(r.state);
}
inline string render(const List& rows,const PresenceMap& map){
    string out="NX-TEST-2\t"+reports::app+"\t"+reports::host+"\n";
    out+="TitleID\tVersion\tInstalled\tGame\tStatus\tNext\tTarget\tIPS folder\tMethod\tBuildID\tAnalysis\tReady\n";
    for(auto& row:rows){
        auto p=presence(map,row.id);
        string folder;
        if(userips::supported(row.id)&&userips::versionOK(row.version))
            folder=userips::inbox("sdmc:",row.id,row.version);
        out+=row.id+"\t"+reports::clean(row.version,64)+"\t"+
             (p==Presence::Installed?"yes":p==Presence::Missing?"no":"?")+"\t"+
             reports::clean(row.game,512)+"\t"+shortStatus(row)+"\t"+nextStep(row,p)+"\t"+
             reports::clean(row.versions,256)+"\t"+folder+"\t"+method(row)+"\t"+
             gamebuild::get(row.id).build+"\t"+reports::clean(gamebuild::get(row.id).detail,256)+"\t"+
             (ready(row,p)?"yes":"no")+"\n";
    }
    return out;
}
// One local snapshot per distinct state within the session. Do not mix the
// extended format with the optional Studio export or change any mod files.
inline bool save(const List& rows,const PresenceMap& map,string& previous){
    if(rows.empty()||reports::root.empty()||!installer::initCrypto())return false;
    string data=render(rows,map);
    auto hash=batch::hash(data);
    if(hash==previous)return true;
    const auto home=reports::root+"/switch/NXTranslate",dir=home+"/reports";
    if(!installer::mkdirSafe(reports::root+"/switch")||!installer::mkdirSafe(home)||!installer::mkdirSafe(dir))return false;
    for(int i=0;i<100;i++){
        string path=dir+"/tests-"+reports::session+"-"+std::to_string(100+i)+".txt";
        if(!installer::missing(path))continue;
        string temp=path+".partial";
        if(!installer::missing(temp))continue;
        if(!localpl::writeAsset(temp,data))return false;
        if(rename(temp.c_str(),path.c_str())){unlink(temp.c_str());return false;}
        previous=hash;
        return true;
    }
    return false;
}
}
