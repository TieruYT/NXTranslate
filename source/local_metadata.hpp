#pragma once
#include "local_assets.hpp"

namespace localpl {
// Oddworld: New 'n' Tasty. Use the field references in a single Language enum.
// Never replace a shared string or change the length of the metadata file.
inline bool oddworldLanguage(string& data){
    View s=data;
    if(s.size()<168||word(s,0)!=0xfab11baf)return false;
    auto ver=word(s,4);
    if(ver!=24&&ver!=27&&ver!=29)return false;
    auto section=[&](size_t i)->View{
        size_t pos=word(s,i),len=word(s,i+4);
        if(pos<168||pos+len>s.size())return {};
        return s.substr(pos,len);
    };
    View names=section(24),fields=section(96),types=section(160);
    if(names.empty()||fields.empty()||types.empty()||
       names.data()+names.size()>fields.data()||fields.data()+fields.size()>types.data())return false;
    auto named=[&](size_t pos,View name){
        return pos+name.size()<names.size()&&names[pos+name.size()]==0&&names.substr(pos,name.size())==name;
    };
    size_t english=0,polish=0;
    for(size_t stride:{88,92,100,104}){
        if((ver==24)==(stride==88)||types.size()%stride)continue;
        size_t width=stride==104?16:12;
        if(fields.size()%width)continue;
        for(size_t t=0;t<types.size();t+=stride){
            if(!(word(types,t+stride-8)&2)||!named(word(types,t),"Language"))continue;
            size_t first=word(types,t+stride-56),count=word(types,t+stride-20)&65535;
            if(count<5||count>128||first+count>fields.size()/width||
               !named(word(fields,first*width),"value__"))continue;
            size_t en=0,pl=0;
            bool french=false,german=false;
            for(size_t j=first+1;j<first+count;j++){
                size_t at=j*width,n=word(fields,at);
                if(named(n,"English")){if(en)return false;en=at;}
                if(named(n,"Polish")){if(pl)return false;pl=at;}
                french|=named(n,"French");
                german|=named(n,"German");
            }
            if(!en||!pl||!french||!german)continue;
            if(english||word(fields,en+4)!=word(fields,pl+4))return false;
            english=en+word(s,96);polish=pl+word(s,96);
        }
    }
    if(!english)return false;
    std::swap_ranges(data.begin()+english,data.begin()+english+4,data.begin()+polish);
    return true;
}
// An optional fallback for Unity titles. Require an embedded language table
// with an unambiguous English/Polish header and at least two complete rows.
inline bool probeTable(string& s,string* reason=nullptr){
    auto reject=[&](const char* why){if(reason)*reason=why;return false;};
    if(s.size()<32)return reject("unity.header_short");
    auto version=__builtin_bswap32(word(s,8));
    size_t start=__builtin_bswap32(word(s,version==22?36:12));
    if(start<20||start>=s.size())return reject("unity.data_offset");
    size_t at=0,len=0;
    for(auto name:{"Localization","localization","Localization.txt","localization.txt"}){
        auto tag=aligned(name);
        size_t pos=s.find(tag,start);
        if(pos==string::npos)continue;
        if(at||pos%4||s.find(tag,pos+1)!=string::npos)return reject("unity.ambiguous_tag");
        at=pos+tag.size()+4;len=word(s,at-4);
    }
    if(!at)return reject("unity.no_localization_tag");
    if(!len||len>16*1024*1024||at+len>s.size())return reject("unity.table_size");
    string sample=s.substr(at,len);
    if(std::count(sample.begin(),sample.end(),'\n')<2)return reject("unity.too_few_lines");
    string before=sample;
    if(!table(sample,true)||sample==before)return reject("unity.columns_or_rows");
    auto first=sample.find('\n');
    if(first==string::npos||sample.find('\n',first+1)==first+1)return reject("unity.empty_row");
    // Keep language indices and names intact when the game selects column 1.
    return unity(s,Kind::Columns)||reject("unity.unsupported_format");
}
}
