#include "scan.hpp"
#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>

namespace fs=std::filesystem;
static void sample(const fs::path& file,size_t size){
    fs::create_directories(file.parent_path());
    std::ofstream out(file,std::ios::binary);
    out.seekp(size-1);
    out.put('x');
    assert(out.good());
}
int main(int argc,char** argv){
    assert(argc==2);
    const std::string root=std::string(argv[1])+"/";
    size_t sizes[]={634880,177,634880,177,100,100};
    for(size_t i=0;i<6;i++)sample(root+scan::LuigiFiles[i],sizes[i]);
    auto all=[](size_t,size_t){return true;};
    for(int repeat=0;repeat<250;repeat++){
        size_t tick=0;
        auto r=scan::luigi(root,[&](size_t seen,size_t hits,const std::string& path){
            assert(tick++==seen);
            assert(hits<=seen && (seen==6)==path.empty());
            return true;
        });
        assert(tick==7 && r.items.size()==6 && r.hits==4 && !r.errors);
        assert(r.bytes==1270114);
        for(int i=0;i<6;i++)assert(r.items[i].match==(i<4));
        auto normal=scan::walk(root,{"romfs"},all);
        assert(normal.hits==4 && normal.items.size()==6 && normal.bytes==r.bytes);
        for(size_t at=0;at<=6;at++){
            auto cancelled=scan::luigi(root,[at](size_t n,size_t,const std::string&){return n<at;});
            assert(cancelled.stopped);
        }
    }
    assert(scan::classify("/Message/USen.pack.zs")=="SARC?");
    assert(scan::classify("/Mals/EUen.sarc")=="DATA");
    assert(scan::classify("/UI/main.msbt.zs")=="MSBT.ZS");
    assert(scan::classify("/Textures/sky.pack.zs").empty());
    scan::Results emptyHits;
    scan::add(emptyHits,"unknown.data",1245);
    scan::add(emptyHits,"Message/USen.pack.zs",scan::MaxFile+1);
    FILE* report=tmpfile();
    assert(report && scan::inventory(report,emptyHits,"0100D2F00D5C0000","1.5.0",false));
    rewind(report);
    char body[1024]{};
    assert(fread(body,1,sizeof(body)-1,report)>0);
    fclose(report);
    std::string list=body;
    assert(list.find("1.5.0\tRomFS")!=list.npos && list.find("matches=0\tskipped=1")!=list.npos);
    assert(list.find("1245\t0\t\tunknown.data")!=list.npos);
    auto abort=scan::walk(root,{"romfs"},[](size_t seen,size_t){return seen<2;});
    assert(abort.stopped);
    auto missing=scan::luigi(root+"absent/",[](size_t,size_t,const std::string&){return true;});
    assert(missing.errors==6 && !missing.hits);
    for(int i=0;i<1715;i++)sample(root+"romfs/1/TEXT/EN/"+std::to_string(i)+".TXT",10);
    auto large=scan::walk(root,{"romfs"},all);
    assert(large.hits==1719 && large.items.size()==1721);
    std::cout<<"250 quick + 250 full scans, 1750 cancellations, missing paths, 1721 files: OK\n";
}
