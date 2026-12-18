#pragma once
#include "wonder.hpp"
#include "local_pak.hpp"
#include "local_metadata.hpp"

namespace localpl {
using std::string;
using batch::State;
constexpr size_t Max=512*1024;
constexpr size_t MaxAsset=128*1024*1024;
inline bool binaryRead(const string& path,string& data){
    FILE* fp=fopen(path.c_str(),"rb");
    if(!fp)return false;
    auto size=fseeko(fp,0,SEEK_END)?-1:ftello(fp);
    bool ok=size>0&&uint64_t(size)<=MaxAsset&&!fseeko(fp,0,SEEK_SET);
    if(ok){
        data.resize(size);
        ok=fread(data.data(),1,data.size(),fp)==data.size()&&fgetc(fp)==EOF&&!ferror(fp);
    }
    fclose(fp);
    return ok;
}
inline bool read(const string& path,string& data){
    FILE* fp=fopen(path.c_str(),"rb");
    if(!fp)return false;
    data.resize(Max+1);
    auto n=fread(data.data(),1,data.size(),fp);
    bool ok=n&&n<=Max&&feof(fp)&&!ferror(fp);
    fclose(fp);
    data.resize(n);
    return ok&&data.find('\0')==string::npos;
}
inline string strip(const string& s){
    auto start=s.find_first_not_of(" \t\r\n");
    return start==string::npos?"":s.substr(start,s.find_last_not_of(" \t\r\n")-start+1);
}
// Only accept flat, consistently quoted lists. Preserve the game's own PL token.
inline string polishOnly(const string& list){
    size_t pos=0;
    string result,quote;
    bool english=false;
    for(unsigned i=0;i<64;i++){
        auto end=list.find(',',pos);
        auto token=strip(list.substr(pos,end-pos));
        if(token.empty())return {};
        string q=token.front()=='"'||token.front()=='\''?token.substr(0,1):"";
        if(i==0)quote=q;
        if(q!=quote||token.size()<=2*q.size()||!token.ends_with(q))return {};
        string name=token.substr(q.size(),token.size()-2*q.size());
        for(unsigned char c:name)if(!std::isalpha(c)&&c!='-'&&c!='_')return {};
        for(char& c:name)c=std::tolower(static_cast<unsigned char>(c));
        if(name=="english"||name=="en"||name=="en-us"||name=="en_us")english=true;
        if(name=="polish"||name=="pl"||name=="pl-pl"||name=="pl_pl"){
            if(!result.empty())return {};
            result=token;
        }
        if(end==string::npos)return english?result:"";
        pos=end+1;
    }
    return {};
}
inline bool transform(const Profile& p,const string& input,string& out){
    if(input.empty()||input.size()>Max||input.find('\0')!=string::npos)return false;
    string s=input;
    if(&p==&castle){
        size_t pos=0;
        for(int i=0;i<16;i++){
            pos=s.find('\n',pos);
            if(pos==string::npos)return false;
            pos++;
        }
        if(s.compare(pos,7,"English")||s.find("Polski")==string::npos||
           (pos+7<s.size()&&string("\r\n \t=,;").find(s[pos+7])==string::npos))return false;
        s.replace(pos,7,"Polski");
    }else if(&p==&fia){
        auto pos=s.find("Engine.Locale");
        if(pos==string::npos||s.find("Engine.Locale",pos+1)!=string::npos)return false;
        auto line=s.rfind('\n',pos);
        line=line==string::npos?0:line+1;
        if(!strip(s.substr(line,pos-line)).empty())return false;
        auto next=[&](size_t i){return s.find_first_not_of(" \r\n\t",i);};
        auto eq=next(pos+13);
        if(eq==string::npos||s[eq]!='=')return false;
        pos=next(eq+1);
        if(pos==string::npos||s[pos]!='{')return false;
        unsigned depth=1,count=0;
        for(pos++;pos<s.size()&&depth;pos++){
            if(s[pos]=='"'||s[pos]=='\''){
                auto end=s.find(s[pos],pos+1);
                if(end==string::npos||s[end-1]=='\\')return false;
                pos=end;continue;
            }
            if(s[pos]=='/'||s[pos]=='#')return false;
            if(s[pos]=='{'){depth++;continue;}
            if(s[pos]=='}'){depth--;continue;}
            if(s.compare(pos,9,"Languages"))continue;
            if(string(" \n\r\t{;,").find(s[pos-1])==string::npos)return false;
            eq=next(pos+9);
            if(eq==string::npos||s[eq]!='=')return false;
            auto start=next(eq+1);
            if(start==string::npos||(s[start]!='['&&s[start]!='{'))return false;
            auto end=s.find(s[start]=='['?']':'}',start+1);
            if(end==string::npos||++count>16)return false;
            string token=polishOnly(s.substr(start+1,end-start-1));
            if(token.empty())return false;
            s.replace(start+1,end-start-1,token);
            pos=start+1+token.size();
        }
        if(depth||!count)return false;
    }else return false;
    out=std::move(s);
    return true;
}
inline string live(const string& sd,const Profile& p){return sd+"/atmosphere/contents/"+p.id;}
inline string receipt(const Profile& p,const string& hash){return string("NX-LOCAL-1 ")+p.id+" "+hash+"\n";}
inline bool owned(const string& dir,const Profile& p,string& hash){
    if(!installer::directory(dir)||!wonder::each(dir,[&](const string& n){
        if(n=="romfs_metadata.bin"){
            struct stat st{};
            return !installer::info(dir+"/"+n,st)&&S_ISREG(st.st_mode);
        }
        return n=="romfs"||n=="local-pl.nxt";
    }))return false;
    string path=dir+"/romfs",rest=target(p);
    while(true){
        auto slash=rest.find('/');
        auto leaf=rest.substr(0,slash);
        if(!installer::directory(path)||!wonder::each(path,[&](const string& n){return n==leaf;}))return false;
        path+="/"+leaf;
        if(slash==string::npos)break;
        rest.erase(0,slash+1);
    }
    struct stat st{};
    if(installer::info(path,st)||!S_ISREG(st.st_mode)||st.st_size<=0||uint64_t(st.st_size)>MaxAsset)return false;
    string marker=dir+"/local-pl.nxt",prefix=receipt(p,"");
    prefix.pop_back();
    auto size=uint64_t(st.st_size);
    if(installer::info(marker,st)||!S_ISREG(st.st_mode)||uint64_t(st.st_size)!=prefix.size()+65)return false;
    string data;
    if(!binaryRead(marker,data)||!data.starts_with(prefix)||data.back()!='\n')return false;
    hash=data.substr(prefix.size(),64);
    uint64_t bytes=0;
    std::vector<unsigned char> buffer(65536);
    auto go=[](uint64_t){return true;};
    return installer::hashValid(hash)&&installer::checkFile(path,{hash,size},bytes,buffer,go);
}
inline State inspect(const string& sd,const Profile& p,bool host){
    string dir=live(sd,p),hash;
    if(&p==&oddworld&&installer::directory(dir)&&installer::directory(dir+"/romfs")&&
       installer::directory(dir+"/romfs/Managed"))return inspect(sd,oddworldRoot,host);
    for(auto& d:{sd+"/atmosphere",sd+"/atmosphere/contents"})
        if(!installer::missing(d)&&!installer::directory(d))return State::ConfigConflict;
    if(installer::available(dir))return host?State::ConfigReady:State::ConfigHost;
    return owned(dir,p,hash)?State::ConfigActive:State::ConfigConflict;
}
// The staged tree is verified by owned() before the final rename.
inline bool writeAsset(const string& path,const string& data){
    FILE* f=fopen(path.c_str(),"wbx");
    if(!f)return false;
    bool ok=fwrite(data.data(),1,data.size(),f)==data.size();
    return !fclose(f)&&ok;
}
inline bool change(const string& sd,const Profile& p,State expected,const string& game){
    bool undo=expected==State::ConfigActive;
    if(&p==&oddworld&&((undo&&installer::directory(live(sd,p)+"/romfs/Managed"))||
       (!undo&&!game.empty()&&installer::missing(game+"/"+p.path))))
        return change(sd,oddworldRoot,expected,game);
    if(!installer::initCrypto()||(!undo&&expected!=State::ConfigReady)||
       inspect(sd,p,!game.empty())!=expected)return false;
    auto dest=live(sd,p);
    string hash,data,input;
    if(undo){
        if(!owned(dest,p,hash))return false;
    }else{
        string src=game+"/"+p.path;
        if(p.kind==Kind::Config){
            if(!read(src,input)||!transform(p,input,data))return false;
        }else if(p.kind==Kind::Pak){
            if(!pak::patch(p,src,data))return false;
        }else{
            if(!binaryRead(src,data))return false;
            if(p.kind==Kind::Metadata){if(!metadata(data))return false;}
            else if(p.kind==Kind::Oddworld){if(!oddworldLanguage(data))return false;}
            else if(p.kind==Kind::Probe){if(!probeTable(data))return false;}
            else if(p.kind==Kind::GameMaker){if(!dream(data))return false;}
            else if(!unity(data,p.kind))return false;
        }
        hash=batch::hash(data);
    }
    string root=sd+"/switch/NXTranslate/local-pl";
    for(auto& d:{sd+"/switch",sd+"/switch/NXTranslate",root})
        if(!installer::mkdirSafe(d))return false;
    auto cache=root+"/"+p.id+(&p==&oddworldRoot?"-root-":"-")+hash;
    if(undo)return installer::missing(cache)&&rename(dest.c_str(),cache.c_str())==0;
    if(installer::missing(cache)){
        if(mkdir(cache.c_str(),0777))return false;
        string folder=cache+"/romfs",file=folder+"/"+target(p);
        std::vector<string> created;
        bool ok=true;
        for(size_t end=folder.size();end!=string::npos;end=file.find('/',end+1)){
            auto dir=file.substr(0,end);
            if(mkdir(dir.c_str(),0777)){ok=false;break;}
            created.push_back(dir);
        }
        if(!ok||!writeAsset(file,data)||
           !wonder::writeNew(cache+"/local-pl.nxt",receipt(p,hash))){
            if(ok){
                unlink((cache+"/local-pl.nxt").c_str());
                unlink(file.c_str());
            }
            for(auto i=created.rbegin();i!=created.rend();++i)rmdir(i->c_str());
            rmdir(cache.c_str());
            return false;
        }
    }
    string().swap(data);
    string actual;
    if(!owned(cache,p,actual)||actual!=hash||!installer::mkdirSafe(sd+"/atmosphere")||
       !installer::mkdirSafe(sd+"/atmosphere/contents")||inspect(sd,p,true)!=expected)return false;
    auto meta=cache+"/romfs_metadata.bin";
    if(!installer::missing(meta)&&unlink(meta.c_str()))return false;
    if(!installer::missing(dest)&&(!installer::emptyDir(dest)||rmdir(dest.c_str())))return false;
    return rename(cache.c_str(),dest.c_str())==0;
}
}
