#pragma once
#include "installer.hpp"
namespace batch {
using std::string;
enum class State { Ready, Trial, Update, Installed, Unknown, Version, External, Occupied, Language, Invalid, Absent,
                   Official, OfficialCheck, ImportReady, ImportActive, ImportOld, ImportConflict, ConfigReady, ConfigActive, ConfigHost, ConfigConflict, WonderManaged, WonderOld, WonderConflict, WonderVersion, LocalReady, LocalMissing, LocalVersion, LocalManual, LocalConflict, LocalActive, LocalRecover, LocalUpdate, LocalSkipped, WonderPatch, WonderDetected, PackAvailable, PackDetected, PackUnknown, NoCatalog, Unchecked, Outside, Inbox, Done, Failed, Cancelled, Storage, Transfer };
struct Item {
    string id, game, version, author, release, installedRelease, versions, zip, manifest;
    uint64_t bytes=0;
    State state=State::Invalid;
    bool selected=false;
    string blocking; // what occupies the game folder, for display only
};
// A trial is scoped to one explicitly confirmed item, never a global setting.
inline bool canTry(const Item& item){
    bool missingTarget=item.state==State::Unknown&&item.versions=="-";
    bool mismatch=item.state==State::Version&&!item.versions.empty()&&item.versions!="-";
    return (missingTarget||mismatch)&&item.installedRelease.empty()&&
        !item.version.empty()&&item.version!="-"&&item.version.find(',')==string::npos&&
        installer::idValid(item.id)&&installer::hashValid(item.manifest);
}
inline bool installable(State state){
    return state==State::Ready||state==State::Update||state==State::Trial;
}
inline string hash(const string& data){
    unsigned char sha[32];char hex[65];
    crypto_hash_sha256(sha,reinterpret_cast<const unsigned char*>(data.data()),data.size());
    return sodium_bin2hex(hex,sizeof(hex),sha,sizeof(sha));
}
inline string inbox(const string& sd,const string& id){
    return sd+"/switch/NXTranslate/inbox/"+id;
}
inline State eligibility(const string& sd,const Item& item,const installer::Package& p,
                         bool installed,bool remote){
    if(!installed)return State::Absent;
    bool isUpdate=false;
    if(!installer::available(sd+"/atmosphere/contents/"+item.id)){
        string prevRaw;
        installer::Package prev;
        if(!installer::managed(sd,item.id,prevRaw,prev))return State::Occupied;
        if(hash(prevRaw)==item.manifest)return State::Installed;
        isUpdate=true;
    }
    if(remote&&!installer::missing(inbox(sd,item.id)))return State::Inbox;
    if(p.language!="pl")return State::Language;
    if(item.version.empty()||item.version=="-"||item.version.find(',')!=string::npos)return State::Unknown;
    if(item.state==State::Trial){
        if(isUpdate)return State::Occupied;
        if(!item.selected||p.title!=item.id||p.versions!=item.versions||p.zip!=item.zip||
           installer::supports(p,item.version))return State::Invalid;
        return State::Trial;
    }
    if(p.versions=="-")return State::Unknown;
    if(!installer::supports(p,item.version))return State::Version;
    return isUpdate?State::Update:State::Ready;
}
inline Item inspect(const string& sd,const string& id,const string& game,const string& version,
                    bool installed,const string* remote=nullptr){
    Item item;
    item.id=id;item.game=game;item.version=version;
    installer::Package p;
    string data;
    if(!installer::idValid(id))return item;
    if(remote)data=*remote;
    else if(!installer::readManifest(inbox(sd,id),data))return item;
    if(!installer::parseManifest(data,id,p))return item;
    item.bytes=p.bytes;item.author=p.author;item.release=p.release;
    item.versions=p.versions;item.zip=p.zip;item.manifest=hash(data);
    string prevRaw;
    installer::Package prev;
    if(installer::managed(sd,id,prevRaw,prev))item.installedRelease=prev.release;
    item.state=eligibility(sd,item,p,installed,remote!=nullptr);
    item.selected=item.state==State::Ready;
    if(item.state==State::Occupied)item.blocking=installer::listing(sd+"/atmosphere/contents/"+id,3);
    return item;
}
template<class Report>
State install(const string& sd,const Item& item,Report progress){
    if(!item.selected||!installable(item.state)||!installer::idValid(item.id))
        return State::Invalid;
    string data;
    installer::Package p;
    if(!installer::readManifest(inbox(sd,item.id),data)||hash(data)!=item.manifest||
       !installer::parseManifest(data,item.id,p))return State::Invalid;
    auto state=eligibility(sd,item,p,true,false);
    if(!installable(state))return state;
    bool stop=false;
    auto tick=[&](uint64_t bytes){
        stop=!progress(bytes);
        return !stop;
    };
    auto result=state==State::Update?
        installer::updatePackage(sd,item.id,item.version,item.zip,tick):
        installer::movePackage(sd,item.id,item.version,false,item.zip,tick,state==State::Trial?&data:nullptr);
    if(stop)return State::Cancelled;
    switch(result){
        case installer::Result::Success:return State::Done;
        case installer::Result::Conflict:return State::Occupied;
        case installer::Result::Storage:return State::Storage;
        case installer::Result::Version:return State::Version;
        default:return State::Failed;
    }
}
}
