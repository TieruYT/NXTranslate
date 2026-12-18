#pragma once
#include "local_assets.hpp"

namespace localpl::unitytsv {
// Keep offsets in bytes. Decode only the delimiters and language identifiers,
// leaving all text (including surrogate pairs, quotes and newlines) intact.
struct Tsv {
    View s;
    size_t stride=1,bom=0;
    bool big=false;
    size_t en=0,pl=0,width=0,row=0,fields=0,changes=0;
    bool ambiguous=false;
    explicit Tsv(View bytes):s(bytes){
        if(s.starts_with("\xef\xbb\xbf"))bom=3;
        else if(s.starts_with("\xff\xfe")||s.starts_with("\xfe\xff")){
            stride=bom=2;big=s[0]=='\xfe';
        }else{
            View sample=s.substr(0,512);
            auto little=sample.find(View("\t\0",2)),be=sample.find(View("\0\t",2));
            if(little!=View::npos&&little%2==0)stride=2;
            else if(be!=View::npos&&be%2==0){stride=2;big=true;}
        }
    }
    unsigned unit(size_t i)const{
        auto a=static_cast<unsigned char>(s[i]);
        if(stride==1)return a;
        auto b=static_cast<unsigned char>(s[i+1]);
        return big?a*256u+b:b*256u+a;
    }
    string token(size_t start,size_t end)const{
        if(end-start>64*stride)return {};
        string out;
        for(size_t i=start;i<end;i+=stride){
            auto c=unit(i);
            if(c>127||!c)return {};
            if(c>='A'&&c<='Z')c+='a'-'A';
            out+=char(c=='_'?'-':c);
        }
        auto first=out.find_first_not_of(' ');
        if(first==string::npos)return {};
        out=out.substr(first,out.find_last_not_of(' ')-first+1);
        if(out.size()>=2&&out.front()=='"'&&out.back()=='"')out=out.substr(1,out.size()-2);
        return out;
    }
    void language(size_t start,size_t end){
        auto label=token(start,end);
        if(label=="english"||label=="en"||label=="eng"||label=="en-us"||label=="en-gb"||
           label=="english (en)"){
            if(en)ambiguous=true;
            en=fields;
        }else if(label=="polish"||label=="polski"||label=="pl"||label=="pol"||
                 label=="pl-pl"||label=="polish (pl)"){
            if(pl)ambiguous=true;
            pl=fields;
        }
    }
    struct Cell {size_t a=0,b=0;};
    bool blank(Cell c)const{
        for(auto i=c.a;i<c.b;i+=stride){
            auto ch=unit(i);
            if(ch!=' '&&ch!='"'&&ch!='\n'&&ch!='\r')return false;
        }
        return true;
    }
    // Parse a single row at a time. Some exported sheets have 16,382
    // columns, trailing empty cells, a short END row and quoted line breaks.
    bool patch(string& out){
        if(s.size()%stride||s.size()>16*1024*1024)return false;
        size_t start=bom;
        bool quoted=false,empty=true,stop=false,key=false;
        Cell english,polish;
        for(size_t i=bom;i<=s.size();i+=stride){
            unsigned c=i==s.size()?'\n':unit(i);
            if(!c)return false;
            if(c=='"'&&(quoted||i==start)){
                if(quoted&&i+stride<s.size()&&unit(i+stride)=='"'){i+=stride;continue;}
                quoted=!quoted;
            }
            if(quoted||(c!='\t'&&c!='\n'))continue;
            size_t end=i;
            if(c=='\n'&&end>start&&unit(end-stride)=='\r')end-=stride;
            if(fields>=32768)return false;
            if(end>start)empty=false;
            if(!fields){
                key=end>start;
                stop=token(start,end)=="end";
            }else if(!row)language(start,end);
            else if(fields==en)english={start,end};
            else if(fields==pl)polish={start,end};
            ++fields;
            start=i+stride;
            if(c=='\t')continue;
            if(!row){
                width=fields;
                if(!en||!pl||ambiguous)return false;
                out.assign(s);
            }else if(!empty&&!stop){
                if(fields<=std::max(en,pl))return false;
                if(key&&!blank(polish)){
                    auto a=english,b=polish;
                    if(a.a>b.a)std::swap(a,b);
                    auto left=s.substr(a.a,a.b-a.a),right=s.substr(b.a,b.b-b.a);
                    if(left!=right){
                        auto mid=s.substr(a.b,b.a-a.b);
                        auto ptr=out.data()+a.a;
                        right.copy(ptr,right.size());
                        mid.copy(ptr+right.size(),mid.size());
                        left.copy(ptr+right.size()+mid.size(),left.size());
                        ++changes;
                    }
                }
            }
            ++row;fields=0;empty=true;
        }
        return !quoted&&row>0;
    }
    string stats()const{
        return string(" encoding=")+(stride==1?"utf8":big?"utf16be":"utf16le")+
            " bom="+std::to_string(bom)+" width="+std::to_string(width)+
            " en_col="+std::to_string(en)+" pl_col="+std::to_string(pl)+
            " duplicate="+std::to_string(ambiguous)+" row="+std::to_string(row)+
            " fields="+std::to_string(fields)+" swaps="+std::to_string(changes);
    }
};
}
