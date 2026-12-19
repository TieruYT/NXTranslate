#pragma once
#include <algorithm>
#include <cerrno>
#include <cstdio>
#include <cctype>
#include <cstdint>
#include <string>
#include <vector>
#include <dirent.h>
#include <sys/stat.h>

namespace scan {
using std::string;
constexpr size_t MaxFiles=4096, MaxPaths=50000;
constexpr uint64_t MaxFile=16*1024*1024, MaxManifest=64*1024*1024, MaxTotal=128*1024*1024;
struct Item { string path, kind; uint64_t size; bool match; };
struct Results {
    std::vector<Item> items;
    size_t hits=0, skipped=0, errors=0;
    uint64_t bytes=0;
    bool stopped=false;
};

inline string classify(string name) {
    std::transform(name.begin(),name.end(),name.begin(),[](unsigned char c){return std::tolower(c);});
    auto end=[&](const char* s){return name.ends_with(s);};
    auto has=[&](const char* s){return name.find(s)!=string::npos;};
    if(end(".msbt.zs")||end(".msbt.zstd")) return "MSBT.ZS";
    if(end(".msbt")) return "MSBT";
    if(end(".locres")) return "LOCRES";
    if(end(".loc8")||end(".loc")) return "LOC8";
    if(end(".txt") && has("manifest_ufsfiles")) return "MANIFEST";
    if(end(".po")||end(".mo")||end(".translation")||end(".srt")||end(".vtt")) return "I18N";
    if(end(".sarc.zs") && has("/mals/")) return "SARC.ZS";
    if(has("/art/fe/") && has("english.") && (end(".data")||end(".dict"))) return "NLOC";
    bool hint=false;
    for(auto word : {"message","dialog","/text/","/textdata","/texts/","/text.","/lang","localiz","localis","strings","/i18n",
                    "subtitle","/script","/en/","/english","/pl/","/polish","/msg/","/locales/","/mals/","/euen/","/usen/","/en_eu/","/en_us/"})
        if(has(word)) {hint=true;break;}
    if(!hint) return "";
    if(end(".sarc.zs")||end(".pack.zs")||end(".sarc.zstd")) return "SARC?";
    if(end(".pack")||end(".zs")||end(".zstd")) return "DATA";
    if(end(".szs")) return "SZS";
    if(end(".bea")) return "BEA";
    if(end(".dat")) return "DAT";
    if(end(".txt")) return "TXT";
    if(end(".json")) return "JSON";
    if(end(".csv")||end(".tsv")) return "CSV";
    if(end(".xml")||end(".yaml")||end(".yml")||end(".ini")||end(".toml")) return "TEXT";
    if(end(".bin")||end(".arc")||end(".sarc")||end(".pak")||end(".bundle")||end(".bytes")) return "DATA";
    return "";
}
inline bool valid(const string& s) {
    return !s.empty() && s.front()!='.' && s.find_first_of("\\/:\t\n\r")==string::npos;
}
inline void add(Results& r, const string& rel, uint64_t size) {
    auto kind=classify("/"+rel);
    uint64_t cap=kind=="MANIFEST"?MaxManifest:MaxFile;
    bool match=!kind.empty() && size>0 && size<=cap;
    if(!kind.empty() && !match) ++r.skipped;
    if(match){++r.hits;r.bytes+=size;}
    r.items.push_back({rel,kind,size,match});
}
inline void order(Results& r) {
    std::sort(r.items.begin(),r.items.end(),[](auto& a,auto& b){
        return a.match!=b.match?a.match>b.match:a.path<b.path;
    });
}
// Diagnostic inventory only. No asset data or absolute paths are read here.
inline bool inventory(FILE* stream, const Results& r, const string& id, string version, bool mod) {
    for(char& c:version) if(static_cast<unsigned char>(c)<32) c=' ';
    if(fprintf(stream,"NX Translate\t%s\t%s\t%s\nfiles=%zu\tmatches=%zu\tskipped=%zu\terrors=%zu\n"
               "bytes\tcandidate\tkind\tpath\n",id.c_str(),version.c_str(),mod?"SD":"RomFS",
               r.items.size(),r.hits,r.skipped,r.errors)<0) return false;
    for(const auto& item:r.items){
        if(fprintf(stream,"%llu\t%d\t%s\t%s\n",static_cast<unsigned long long>(item.size),
                   int(item.match),item.kind.c_str(),item.path.c_str())<0) return false;
    }
    return !ferror(stream);
}
// Stream Unreal Engine Manifest_UFSFiles_*.txt directly on Switch to check for
// embedded Polish localization files (.locres, /pl/, /pl-PL/, polish) without
// needing to transfer tens of megabytes.
inline bool inspectManifests(FILE* stream, const Results& r, const string& root) {
    char buf[4096];
    for(const auto& item:r.items){
        string lowPath=item.path;
        for(char& c:lowPath)c=std::tolower(static_cast<unsigned char>(c));
        if(lowPath=="uecommandline.txt" && item.size>0 && item.size<=4096){
            FILE* cf=fopen((root+item.path).c_str(),"rb");
            if(cf){
                string c(size_t(item.size),'\0');
                size_t got=fread(c.data(),1,c.size(),cf);
                fclose(cf);
                c.resize(got);
                for(char& ch:c)if(static_cast<unsigned char>(ch)<32)ch=' ';
                fprintf(stream,"\n[UE-CMDLINE]\t%s\n",c.c_str());
            }
        }
        if(item.kind!="MANIFEST" || !item.size || item.size>MaxManifest) continue;
        FILE* in=fopen((root+item.path).c_str(),"rb");
        if(!in) continue;
        size_t lines=0, hits=0, locres=0, shown=0;
        std::vector<string> samples;
        while(fgets(buf,sizeof(buf),in)){
            ++lines;
            string line=buf;
            while(!line.empty()&&(line.back()=='\n'||line.back()=='\r'))line.pop_back();
            string low=line;
            for(char& c:low)c=std::tolower(static_cast<unsigned char>(c));
            bool isLoc=low.find(".locres")!=string::npos;
            if(isLoc) ++locres;
            bool isPl=low.find("/pl/")!=string::npos || low.find("/pl-pl/")!=string::npos ||
                      low.find("/pl_pl/")!=string::npos || low.find("/polish")!=string::npos ||
                      low.find("lang_pl")!=string::npos || low.find("_pl.")!=string::npos ||
                      low.find("_pl/")!=string::npos || low.find("/pol/")!=string::npos ||
                      low.find("polski")!=string::npos;
            if(!isPl && !(isLoc && (low.find("localization")!=string::npos || low.find("localis")!=string::npos))) continue;
            if(isPl){
                ++hits;
                if(shown<300){samples.push_back(line.substr(0,220));++shown;}
            } else if(samples.size()<80){
                samples.push_back(line.substr(0,220));
            }
        }
        fclose(in);
        if(fprintf(stream,"\n[MANIFEST-PL]\t%s\tlines=%zu\tlocres=%zu\tpl_hits=%zu\n",
                   item.path.c_str(),lines,locres,hits)<0) return false;
        for(const auto& s:samples){
            if(fprintf(stream,"  %s\n",s.c_str())<0) return false;
        }
    }
    return !ferror(stream);
}
inline constexpr const char* LuigiFiles[]={
    "romfs/art/fe/english.data","romfs/art/fe/english.dict",
    "romfs/art/fe/ukenglish.data","romfs/art/fe/ukenglish.dict",
    "romfs/art/fe/FEBundleFonts_res.data","romfs/art/fe/FEBundleFonts_res.dict"
};
// Use direct lookups on the six known paths. No directory iterator stays open.
template<class Report>
Results luigi(const string& base,Report progress){
    Results r;
    size_t i=0;
    for(const char* rel:LuigiFiles){
        if(!progress(i,r.hits,rel)){r.stopped=true;return r;}
        struct stat st{};
        if(!stat((base+rel).c_str(),&st) && S_ISREG(st.st_mode) && st.st_size>=0)
            add(r,rel,uint64_t(st.st_size));
        else ++r.errors;
        ++i;
    }
    if(!progress(i,r.hits,""))r.stopped=true;
    order(r);
    return r;
}
// Iterative traversal keeps directory handles and call stack bounded.
struct IgnorePath { void operator()(const string&) const {} };
template<class Report,class Location=IgnorePath>
Results walk(const string& base, std::vector<string> pending, Report progress, Location location={}) {
    Results r;
    size_t seen=0;
    while(!pending.empty()){
        auto dir=pending.back();
        pending.pop_back();
        location(dir);
        if(!progress(seen,r.hits)){r.stopped=true;return r;}
        DIR* d=opendir((base+dir).c_str());
        if(!d){++r.errors;continue;}
        std::vector<string> files;
        while(true){
            errno=0;
            auto* ent=readdir(d);
            if(!ent){if(errno && errno!=ENOENT)++r.errors;break;}
            if(++seen>MaxPaths || !progress(seen,r.hits)){r.stopped=true;break;}
            string leaf=ent->d_name;
            if(!valid(leaf)) continue;
            string rel=dir.empty()?leaf:dir+"/"+leaf;
            if(rel.size()>640 || std::count(rel.begin(),rel.end(),'/')>32){++r.errors;continue;}
            if(ent->d_type==DT_DIR) pending.push_back(rel);
            else files.push_back(rel);
        }
        closedir(d);
        if(r.stopped)return r;
        for(const auto& rel:files) {
            location(rel);
            if(!progress(seen,r.hits)){r.stopped=true;return r;}
            struct stat st{};
            if(stat((base+rel).c_str(),&st)){++r.errors;continue;}
            if(S_ISDIR(st.st_mode)){pending.push_back(rel);continue;}
            if(S_ISREG(st.st_mode) && st.st_size>=0) add(r,rel,uint64_t(st.st_size));
        }
    }
    order(r);
    return r;
}
}
