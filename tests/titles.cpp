#include "titles.hpp"
#include <cassert>
#include <iostream>

int main(){
    using namespace titles;
    std::vector<unsigned char> raw(0x4000),all(32*Entry);
    auto read=[&](size_t slot){
        return readName(raw.data(),raw.size(),[slot](auto){return slot;});
    };
    strcpy(reinterpret_cast<char*>(raw.data())+Entry,"Żółw 🐢");
    assert(read(1)=="Żółw 🐢"&&read(0)=="Żółw 🐢");
    raw[0]=0xff;
    assert(read(0)=="Żółw 🐢");
    auto pack=[&](){
        raw.assign(raw.size(),0);
        z_stream z{};
        assert(deflateInit2(&z,6,Z_DEFLATED,-MAX_WBITS,8,Z_DEFAULT_STRATEGY)==Z_OK);
        z.next_in=all.data(); z.avail_in=all.size();
        z.next_out=raw.data()+2; z.avail_out=Block-2;
        assert(deflate(&z,Z_FINISH)==Z_STREAM_END);
        raw[0]=z.total_out&255; raw[1]=z.total_out>>8;
        deflateEnd(&z);
        raw[Format]=1;
    };
    strcpy(reinterpret_cast<char*>(all.data())+31*Entry,"日本語");
    pack();
    assert(read(0)=="日本語");
    strcpy(reinterpret_cast<char*>(all.data()),"Super Mario Bros. Wonder");
    pack();
    auto before=raw;
    assert(read(0)=="Super Mario Bros. Wonder"&&before==raw);
    assert(read(31)=="日本語");
    --raw[0];
    assert(read(0).empty());
    raw[0]=raw[1]=255;
    assert(read(0).empty());
    raw[Format]=2;
    assert(read(0).empty());
    assert(!valid("\xed\xa0\x80")&&!valid("\xf0\x80\x80\x80")&&!valid(" \t"));
    std::cout<<"NACP plain, raw DEFLATE, 32 slots, Unicode, invalid input and metadata isolation OK\n";
}
