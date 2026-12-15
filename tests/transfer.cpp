#include "bridge.hpp"
#include <cassert>
#include <cstdlib>

int main(int argc, char** argv) {
    assert(argc==4);
    std::string base=std::string(argv[2])+"/";
    auto report=[](size_t,size_t){return true;};
    auto items=scan::walk(base,{"romfs"},report);
    assert(items.items.size()==3 && items.hits==2 && !items.stopped);
    assert(scan::classify("/romfs/Archive/message~enUS.nx.bea")=="BEA");
    assert(scan::classify("/romfs/art/fe/english.data")=="NLOC");
    assert(scan::classify("/romfs/1/TEXT/EN/a.TXT")=="TXT");
    assert(scan::classify("/ZeldaPL/Mals/EUen.Product.142.sarc.zs")=="SARC.ZS");
    assert(scan::classify("/romfs/d3gui/strings_en.toml")=="TEXT");
    assert(scan::classify("/romfs/bin/message/English/common/bag.dat")=="DAT");
    assert(scan::classify("/romfs/Archive/font~font.nx.bea").empty());
    unsigned char seed[48]={};
    auto confirm=[&](const std::string& code){
        std::puts(code.c_str());
        std::fflush(stdout);
        return std::string(argv[3])=="yes";
    };
    return bridge::stream(std::atoi(argv[1]),seed,"0100000000010000",base,items,true,confirm,report)?0:1;
}
