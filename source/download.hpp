#pragma once
#include "feed.hpp"
#include "reports.hpp"
#include <curl/curl.h>
#include <functional>
namespace feed {
struct Transfer {
    CURL* curl=nullptr;
    FILE* file=nullptr;
    string* body=nullptr;
    uint64_t limit=0,bytes=0,start=0;
    bool stopped=false,diskError=false;
    std::function<bool(uint64_t)> progress;
    static size_t receive(char* data,size_t size,size_t count,void* context){
        auto& self=*static_cast<Transfer*>(context);
        long status=0;
        curl_easy_getinfo(self.curl,CURLINFO_RESPONSE_CODE,&status);
        size_t n=size*count;
        if(status>=300&&status<400)return n;
        if(status!=(self.start?206:200)||n>self.limit-self.bytes)return 0;
        if(self.file){
            if(fwrite(data,1,n,self.file)!=n){self.diskError=true;return 0;}
        }else self.body->append(data,n);
        self.bytes+=n;
        if(self.progress&&!self.progress(self.bytes)){self.stopped=true;return 0;}
        return n;
    }
    static int tick(void* context,curl_off_t,curl_off_t,curl_off_t,curl_off_t){
        auto& self=*static_cast<Transfer*>(context);
        if(!self.progress(self.bytes))self.stopped=true;
        return self.stopped?1:0;
    }
    State get(const Config& config,const string& name){
        curl=curl_easy_init();
        if(!curl)return State::Transfer;
        string url=config.base+"/"+name;
        curl_easy_setopt(curl,CURLOPT_URL,url.c_str());
        curl_easy_setopt(curl,CURLOPT_FOLLOWLOCATION,0L);
        curl_easy_setopt(curl,CURLOPT_PROXY,"");
        curl_easy_setopt(curl,CURLOPT_CONNECTTIMEOUT,10L);
        curl_easy_setopt(curl,CURLOPT_TIMEOUT,file?3600L:30L);
        curl_easy_setopt(curl,CURLOPT_LOW_SPEED_LIMIT,64L);
        curl_easy_setopt(curl,CURLOPT_LOW_SPEED_TIME,20L);
        curl_easy_setopt(curl,CURLOPT_NOSIGNAL,1L);
        curl_easy_setopt(curl,CURLOPT_FAILONERROR,1L);
        curl_easy_setopt(curl,CURLOPT_WRITEFUNCTION,receive);
        curl_easy_setopt(curl,CURLOPT_WRITEDATA,this);
        curl_easy_setopt(curl,CURLOPT_NOPROGRESS,0L);
        curl_easy_setopt(curl,CURLOPT_XFERINFOFUNCTION,tick);
        curl_easy_setopt(curl,CURLOPT_XFERINFODATA,this);
        if(config.base.starts_with("https://")){
            curl_easy_setopt(curl,CURLOPT_SSL_VERIFYPEER,1L);
            curl_easy_setopt(curl,CURLOPT_SSL_VERIFYHOST,2L);
            curl_easy_setopt(curl,CURLOPT_CAINFO,config.ca.c_str());
            curl_easy_setopt(curl,CURLOPT_FOLLOWLOCATION,1L);
            curl_easy_setopt(curl,CURLOPT_MAXREDIRS,3L);
#if LIBCURL_VERSION_NUM >= 0x075500
            curl_easy_setopt(curl,CURLOPT_REDIR_PROTOCOLS_STR,"https");
#else
            curl_easy_setopt(curl,CURLOPT_REDIR_PROTOCOLS,CURLPROTO_HTTPS);
#endif
        }
        if(start)curl_easy_setopt(curl,CURLOPT_RESUME_FROM_LARGE,static_cast<curl_off_t>(start));
        auto code=curl_easy_perform(curl);
        if(!stopped&&(code!=CURLE_OK||diskError||(file&&bytes!=limit))){
            long http=0;
            curl_easy_getinfo(curl,CURLINFO_RESPONSE_CODE,&http);
            reports::error("transfer","http="+std::to_string(http)+" curl="+std::to_string(int(code))+
                           " bytes="+std::to_string(bytes)+" disk="+std::to_string(diskError));
        }
        curl_easy_cleanup(curl);
        if(stopped)return State::Cancelled;
        if(diskError)return State::Storage;
        return code==CURLE_OK&&(!file||bytes==limit)?State::Ready:State::Transfer;
    }
};
// Older clients reject the entire index if one file type is unknown.
inline const char* indexName(const Config& cfg){
    return cfg.base=="https://github.com/TieruYT/NXTranslate-feed/releases/download/feed"
        ?"catalog-v4.nxt":"catalog.nxt";
}
template<class Report>
State index(const Config& cfg,Catalog& catalog,Report report,Catalog* names=nullptr,string* verified=nullptr){
    string body;
    Transfer transfer;
    transfer.body=&body;transfer.limit=MaxIndex;transfer.progress=report;
    auto state=transfer.get(cfg,indexName(cfg));
    if(state!=State::Ready)return state;
    if(!decode(cfg,body,catalog,names))return State::Invalid;
    if(verified)*verified=std::move(body);
    return State::Ready;
}
template<class Report>
State download(const string& sd,const Config& cfg,const Item& item,Report report){
    if(!batch::installable(item.state)||!item.selected||!installer::hashValid(item.manifest)||
       !item.bytes||item.bytes>installer::MaxTotal)return State::Invalid;
    string home=sd+"/switch/NXTranslate",cache=cacheFile(home,item);
    if(!installer::mkdirSafe(home+"/downloads"))return State::Storage;
    uint64_t offset=0;
    if(!regularSize(cache,offset)||offset>item.bytes)return State::Storage;
    if(offset==item.bytes)return State::Ready;
    Transfer transfer;
    transfer.start=transfer.bytes=offset;
    transfer.limit=item.bytes;transfer.progress=report;
    transfer.file=fopen(cache.c_str(),"ab");
    if(!transfer.file)return State::Storage;
    auto state=transfer.get(cfg,item.manifest+".nxt");
    if(fclose(transfer.file))return State::Storage;
    return state;
}
}
