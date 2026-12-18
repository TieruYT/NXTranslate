#pragma once
#include "installer.hpp"
#include <ctime>

// Main/UI thread only. No raw file contents, URLs, credentials or network addresses.
namespace reports {
using std::string;
inline string root,app,session,host,path;
inline size_t saved=0,failed=0;
inline void start(const string& sd,const string& version,const string& tag,const string& running){
    root=sd;app=version;session=tag;host=running;path.clear();saved=failed=0;
}
inline string clean(string s,size_t limit){
    if(s.size()>limit)s.resize(limit);
    for(char& c:s)if(uint8_t(c)<32||c==127)c=' ';
    return s;
}
inline bool append(const string& line){
    const auto home=root+"/switch/NXTranslate",dir=home+"/reports";
    if(!installer::mkdirSafe(root+"/switch")||!installer::mkdirSafe(home)||!installer::mkdirSafe(dir))return false;
    FILE* fp=nullptr;
    if(!path.empty()){
        struct stat st{};
        if(installer::info(path,st)||!S_ISREG(st.st_mode))return false;
        if(st.st_size<256*1024)fp=fopen(path.c_str(),"ab");
        else path.clear();
    }
    if(path.empty()){
        for(unsigned n=0;n<100;n++){
            auto file=dir+"/errors-"+session+(n?"-"+std::to_string(n):"")+".txt";
            if(!installer::missing(file))continue;
            fp=fopen(file.c_str(),"wbx");
            if(fp)path=file;
            break;
        }
    }
    if(!fp)return false;
    bool ok=fwrite(line.data(),1,line.size(),fp)==line.size();
    return !fclose(fp)&&ok;
}
inline bool error(const string& operation,const string& detail="",const string& id="",const string& gameVersion=""){
    if(root.empty())return false;
    int previous=errno;
    std::time_t now=std::time(nullptr);
    std::tm tm{};char date[32]{};
    if(gmtime_r(&now,&tm))std::strftime(date,sizeof(date),"%Y-%m-%dT%H:%M:%SZ",&tm);
    string line=string(date)+" NX="+app+" host="+host+" op="+clean(operation,64);
    if(!id.empty())line+=" title="+clean(id,16);
    if(!gameVersion.empty())line+=" version="+clean(gameVersion,32);
    line+=" "+clean(detail,4096)+"\n";
    bool ok=append(line);
    if(ok)++saved;else ++failed;
    errno=previous;
    return ok;
}
}
