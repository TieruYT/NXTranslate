#pragma once
#include "batch.hpp"

namespace official {
using batch::State;
struct Listing {
    uint64_t game,pack;
};
// Verified Switch editions, not a title-name guess. See OFFICIAL-PL.md.
constexpr Listing titles[]={
    {0x01001B300B9BE000ULL,0x01001B300B9BF00EULL}, // Diablo III
    {0x0100726014352000ULL,0}, // Diablo II Resurrected
    {0x0100535012974000ULL,0}, // Hades
    {0x01006C5015E84000ULL,0}, // Disco Elysium
};
struct Entry { uint64_t id; bool addon,local; };
template<class Read>
State classify(uint64_t id,State original,Read read){
    // Leave all fan-catalog decisions, including conflicts, to the installer.
    if(original!=State::NoCatalog&&original!=State::Unchecked)return original;
    for(auto& title:titles){
        if(id!=title.game)continue;
        if(!title.pack)return State::Official;
        // A storage record is evidence of local data, never of game settings.
        constexpr int page=16;
        Entry entries[page]{};
        for(int pos=0;pos<4096;){
            int count=read(id,pos,entries,page);
            if(count<0||count>page)return State::PackUnknown;
            for(int i=0;i<count;i++){
                const auto& e=entries[i];
                if(e.id==title.pack&&e.addon&&e.local)return State::PackDetected;
            }
            if(count<page)return State::PackAvailable;
            pos+=count;
        }
        return State::PackUnknown;
    }
    return original;
}
inline bool known(State s){
    return s==State::Official||s==State::PackAvailable||s==State::PackDetected||s==State::PackUnknown;
}
#ifdef __SWITCH__
inline int readMeta(uint64_t id,int pos,Entry* out,int size){
    NsApplicationContentMetaStatus entries[16]{};
    s32 count=0;
    if(size!=16||R_FAILED(nsListApplicationContentMetaStatus(id,pos,entries,size,&count))||
       count<0||count>size)return -1;
    for(int i=0;i<count;i++){
        const auto& e=entries[i];
        out[i]={e.application_id,e.meta_type==NcmContentMetaType_AddOnContent,
            e.storageID==NcmStorageId_BuiltInUser||e.storageID==NcmStorageId_SdCard};
    }
    return count;
}
#endif
}
