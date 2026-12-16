#pragma once
#include "download.hpp"
namespace queueui {
struct Online {
    feed::Config config;
    feed::Catalog catalog,names;
    string title(){return tr("Spolszcz wszystkie   /   Wi-Fi","Install all   /   Wi-Fi");}
    bool contains(const string& id){return catalog.contains(id);}
    const string* data(const string& id){return &catalog.at(id);}
    void more(List& list,const std::set<string>& known){
        List extra;
        for(auto& [id,data]:catalog){
            if(known.contains(id))continue;
            auto row=batch::inspect("sdmc:",id,names.at(id),"",false,&data);
            row.state=State::Outside;row.selected=false;
            extra.push_back(std::move(row));
        }
        std::sort(extra.begin(),extra.end(),[](auto& a,auto& b){return a.game<b.game;});
        list.insert(list.end(),extra.begin(),extra.end());
    }
    string emptyMessage(){return tr("Katalog pobrany. Brak paczek dla Twoich gier.",
                                    "Catalog received. No matching titles.");}
    bool space(const List& list){
        s64 bytes=0;
        auto fs=fsdevGetDeviceFileSystem("sdmc");
        return fs&&R_SUCCEEDED(fsFsGetFreeSpace(fs,"/",&bytes))&&bytes>0&&
               uint64_t(bytes)>=feed::required(Home,list);
    }
    template<class Report> State stage(const Item& item,Report report){
        if(!installer::missing(batch::inbox("sdmc:",item.id)))return State::Inbox;
        if(!installer::available("sdmc:/atmosphere/contents/"+item.id))return State::Occupied;
        uint64_t started=armGetSystemTick(),first=item.bytes;
        auto state=feed::download("sdmc:",config,item,[&](uint64_t bytes){
            first=std::min(first,bytes);
            uint64_t ms=armTicksToNs(armGetSystemTick()-started)/1000000ULL;
            string phase=tr("Pobieranie","Downloading");
            if(ms>500&&bytes>first){
                auto rate=(bytes-first)*1000/ms;
                if(rate)phase+="    "+to_string(rate/1024)+" KiB/s    ~"+to_string((item.bytes-bytes)/rate)+" s";
            }
            return report(phase,bytes);
        });
        if(state!=State::Ready)return state;
        return feed::unpack("sdmc:",item,catalog.at(item.id),[&](uint64_t bytes){
            return report(tr("Przygotowanie paczki","Preparing package"),bytes);
        });
    }
};
}
inline void traceOnline(const string& step){
    ensure(Home);
    FILE* f=fopen((string(Home)+"/last-online.txt").c_str(),"wb");
    if(!f)return;
    fwrite(step.data(),1,step.size(),f);
    fputc('\n',f);
    fclose(f);
}
inline void onlineMenu(){
    traceOnline("start");
    queueui::Online source;
    if(!feed::loadConfig(Home,source.config)){
        traceOnline("config-error");
        note=tr("Sprawdź switch/NXTranslate/online.txt na karcie SD.","Check switch/NXTranslate/online.txt on SD.");return;
    }
    traceOnline("config-ok");
    if(!network){
        if(R_FAILED(socketInitializeDefault())){traceOnline("socket-error");note="Socket init error";return;}
        network=true;
    }
    traceOnline("socket-ok");
    if(curl_global_init(CURL_GLOBAL_DEFAULT)!=CURLE_OK){traceOnline("curl-init-error");note="Network init error";return;}
    traceOnline("fetch-catalog");
    status(source.title(),tr("Pobieranie podpisanego katalogu…","Downloading signed catalog…"));
    auto state=feed::index(source.config,source.catalog,[](uint64_t){return proceed();},&source.names);
    traceOnline("index-done state="+to_string(int(state))+" count="+to_string(source.catalog.size()));
    if(state==batch::State::Ready)queueui::run(source);
    else if(state==batch::State::Invalid)
        note=tr("Nieprawidłowy podpis lub format katalogu.","Invalid catalog signature or format.");
    else if(state==batch::State::Cancelled)note=tr("Anulowano.","Cancelled.");
    else note=tr("Nie pobrano katalogu. Sprawdź Wi-Fi, serwer i online.txt.",
                 "Catalog unavailable. Check Wi-Fi, server and online.txt.");
    curl_global_cleanup();
    traceOnline("exit");
}
