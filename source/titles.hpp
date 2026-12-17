#pragma once
#include <zlib.h>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

namespace titles {
// NACP TitlesDataFormat. The old libnx on the build host knows only Format0.
// https://switchbrew.org/wiki/NACP#TitlesDataFormat
constexpr size_t Format=0x3215, Entry=0x300, Name=0x200, Block=16*Entry;

inline bool valid(const std::string& s){
    bool visible=false;
    for(size_t i=0;i<s.size();){
        unsigned c=(unsigned char)s[i++];
        if(c<32||c==127)return false;
        if(c!=' ')visible=true;
        if(c<128)continue;
        if(c<0xc2||c>0xf4)return false;
        int n=c<0xe0?1:c<0xf0?2:3;
        unsigned cp=c&(0x7f>>(n+1));
        for(int j=0;j<n;j++){
            if(i==s.size())return false;
            unsigned b=(unsigned char)s[i++];
            if((b&0xc0)!=0x80)return false;
            cp=(cp<<6)|(b&63);
        }
        if(cp<0xa0||(n==2&&cp<0x800)||(n==3&&cp<0x10000)||
           (cp>=0xd800&&cp<=0xdfff)||cp>0x10ffff||cp==0xfffd)return false;
    }
    return visible;
}

template<class Preferred>
std::string readName(const unsigned char* raw,size_t size,Preferred preferred){
    if(size<=Format||raw[Format]>1)return {};
    std::vector<unsigned char> decoded;
    auto data=raw;
    size_t count=16;
    if(raw[Format]==1){
        unsigned n=raw[0]+256u*raw[1];
        if(!n||n>Block-2)return {};
        decoded.resize(32*Entry);
        z_stream z{};
        z.next_in=const_cast<unsigned char*>(raw+2);
        z.avail_in=n;
        z.next_out=decoded.data();
        z.avail_out=decoded.size();
        if(inflateInit2(&z,-MAX_WBITS)!=Z_OK)return {};
        int rc=inflate(&z,Z_FINISH);
        inflateEnd(&z);
        if(rc!=Z_STREAM_END||z.total_in!=n||z.total_out!=decoded.size())return {};
        data=decoded.data();
        count=32;
    }
    auto name=[&](size_t i)->std::string{
        if(i>=count)return {};
        auto p=reinterpret_cast<const char*>(data+i*Entry);
        size_t len=strnlen(p,Name);
        if(len==Name)return {};
        std::string s(p,len);
        return valid(s)?s:std::string{};
    };
    auto selected=name(preferred(data));
    if(!selected.empty())return selected;
    for(size_t i=0;i<count;i++){
        auto s=name(i);
        if(!s.empty())return s;
    }
    return {};
}
}
