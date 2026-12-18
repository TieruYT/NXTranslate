#pragma once
#include "language_ips.hpp"
#include "local_assets.hpp"

namespace userips {
using batch::State;
using std::string;
inline bool supported(const string& id){
    for(auto key:localpl::imports)if(key==id)return true;
    return false;
}
inline bool versionOK(const string& v){
    return v.find_first_of("0123456789")!=string::npos&&v.size()<=32&&v.front()!='.'&&v.back()!='.'&&v.find("..")==string::npos&&
        v.find_first_not_of("0123456789abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ._-")==string::npos;
}
inline bool fileOK(const string& name){
    if(!name.ends_with(".ips")||(name.size()!=36&&name.size()!=44&&name.size()!=68))return false;
    auto stem=name.substr(0,name.size()-4);
    return stem.find_first_not_of("0123456789abcdefABCDEF")==string::npos&&stem.find_first_not_of('0')!=string::npos;
}
// Check the complete record structure. This cannot authenticate the author or purpose.
inline bool format(const string& data){
    bool wide=data.starts_with("IPS32");
    if((!wide&&!data.starts_with("PATCH"))||data.size()>65536)return false;
    size_t i=5,last=0;
    string end=wide?"EEOF":"EOF";
    auto take=[&](size_t n){
        size_t x=0;
        while(n--)x=x*256+uint8_t(data[i++]);
        return x;
    };
    for(unsigned records=0;records<=256;records++){
        if(data.size()-i==end.size())return records&&data.compare(i,end.size(),end)==0;
        if(data.size()-i<end.size()+2||!data.compare(i,end.size(),end))return false;
        size_t start=take(end.size()),len=take(2);
        if(!len||start<0x100||start<last||start+len>0x20000000||len>data.size()-i)return false;
        i+=len;last=start+len;
    }
    return false;
}
inline string inbox(const string& sd,const string& id,const string& v){
    return sd+"/switch/NXTranslate/ips-import/"+id+"/"+v;
}
struct Candidate {
    string id,version,name,data,digest,key;
    State state=State::ImportConflict;
    language::Profile profile()const{
        return {id.c_str(),key.c_str(),{{name.c_str(),unsigned(data.size()),digest.c_str(),nullptr},{}}};
    }
    bool load(const string& sd,const string& title,const string& current){
        *this=Candidate{};
        if(!supported(title))return false;
        id=title;version=current;
        auto dest=wonder::root(sd)+"/NXTranslate-"+id;
        bool active=!installer::missing(dest);
        if(!active&&(!versionOK(version)||installer::missing(inbox(sd,id,version))))return false;
        auto dir=active?dest:inbox(sd,id,version);
        if(!installer::directory(dir)||!wonder::each(dir,[&](const string& n){
            if(active&&n=="owner.nxt")return true;
            if(!name.empty()||!fileOK(n))return false;
            name=n;return true;
        })||name.empty())return true;
        string path=dir+"/"+name;
        struct stat st{};
        if(installer::info(path,st)||!S_ISREG(st.st_mode)||st.st_size<1||st.st_size>65536)return true;
        FILE* fp=fopen(path.c_str(),"rb");
        if(!fp)return true;
        data.resize(st.st_size);
        bool ok=fread(data.data(),1,data.size(),fp)==data.size()&&fgetc(fp)==EOF&&!ferror(fp);
        fclose(fp);
        if(!ok||!format(data)||!installer::initCrypto())return true;
        digest=batch::hash(data);
        string suffix="-"+batch::hash(name+":"+digest);
        if(active){
            string marker=dir+"/owner.nxt";
            if(installer::info(marker,st)||!S_ISREG(st.st_mode)||st.st_size<1||st.st_size>180)return true;
            fp=fopen(marker.c_str(),"rb");
            if(!fp)return true;
            string line(st.st_size,0);
            ok=fread(line.data(),1,line.size(),fp)==line.size();
            fclose(fp);
            string prefix="NX-IPS-1 "+id+" user-";
            if(!ok||!line.starts_with(prefix)||!line.ends_with(suffix+"\n")||
               line.size()<=prefix.size()+suffix.size()+1)return true;
            version=line.substr(prefix.size(),line.size()-prefix.size()-suffix.size()-1);
            if(!versionOK(version))return true;
        }
        key="user-"+version+suffix;
        auto p=profile();
        auto check=language::inspect(sd,p,key);
        if(active&&check==State::WonderManaged)state=version==current?State::ImportActive:State::ImportOld;
        if(!active&&check==State::WonderPatch)state=State::ImportReady;
        return true;
    }
};
inline bool change(const string& sd,const Candidate& shown,const string& current,bool installed){
    Candidate now;
    if(!now.load(sd,shown.id,current)||now.key!=shown.key||now.state!=shown.state)return false;
    bool undo=now.state==State::ImportActive||now.state==State::ImportOld;
    if(!undo&&now.state!=State::ImportReady)return false;
    return language::change(sd,now.profile(),now.key,undo?State::WonderManaged:State::WonderPatch,
        installed,[&](const language::File&,string& data){data=now.data;return true;});
}
}
