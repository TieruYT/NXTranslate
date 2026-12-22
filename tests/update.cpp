#include "update.hpp"
#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>

using namespace updater;
namespace fs=std::filesystem;
static string load(const string& path){
    std::ifstream input(path,std::ios::binary);
    return string(std::istreambuf_iterator<char>(input),{});
}
static void write(const string& path,const string& data){
    std::ofstream out(path,std::ios::binary);
    out.write(data.data(),data.size());
    assert(out.good());
}
static string fixture(const string& version){
    string data(0x6000,0);
    data.replace(16,4,"NRO0");
    data[25]=0x10;
    data.replace(0x1000,4,"ASET");
    data[0x1000+24]=64;
    data[0x1000+32+1]=0x40;
    data.replace(0x1040,12,"NX Translate");
    data.replace(0x1040+0x3060,version.size(),version);
    return data;
}
int main(int argc,char** argv){
    assert(sodium_init()>=0);
    feed::Config source;
    source.base="https://github.com/TieruYT/NXTranslate-feed/releases/download/feed";
    assert(string(feed::indexName(source))=="catalog-v5.nxt");
    source.base="http://127.0.0.1:8080";
    assert(string(feed::indexName(source))=="catalog.nxt");
    if(argc==3){
        feed::Config cfg;
        Release release;
        assert(feed::configure(Releases,PublicKey,"",cfg));
        assert(decode(load(argv[2]),cfg.key,release));
        assert(release.version==Current&&matches(argv[1],release));
        std::cout<<"Signed production NRO and descriptor match\n";
        return 0;
    }
    assert(argc==2);
    fs::current_path(argv[1]);
    assert(validPath("sdmc:/switch/NXTranslate.nro"));
    assert(validPath("sdmc:/switch/NXTranslate/NXTranslate-0.9.0.nro"));
    for(auto p:{"sdmc:/switch/../x.nro","sdmc:/switch/.nro","sdmc:/other/test.nro","sdmc:/switch/x.nro.bak","nxlink:/test.nro"})
        assert(!validPath(p));
    assert(versionCode(Current)>versionCode("0.13.6"));
    assert(versionCode("0.13.6")>versionCode("0.13.5"));
    assert(versionCode("0.13.0")>versionCode("0.12.0"));
    assert(versionCode("0.12.0")>versionCode("0.11.0"));
    assert(versionCode("0.11.0")>versionCode("0.10.0"));
    assert(versionCode("0.10.0")>versionCode("0.9.9"));
    for(auto v:{"0.1","1.2.3.4","0.1.x","01.2.3","1.0.1000","1.2."})assert(versionCode(v)<0);
    string next="9.99.99";
    string current=fixture(Current),image=fixture(next);
    string path="test.nro",temp=path+".partial";
    write(path,current);
    write(temp,image);
    unsigned char pk[32],sk[64];
    crypto_sign_keypair(pk,sk);
    auto sign=[&](string payload){
        string raw(64,0);
        crypto_sign_detached(reinterpret_cast<unsigned char*>(raw.data()),nullptr,
            reinterpret_cast<const unsigned char*>(payload.data()),payload.size(),sk);
        return raw+payload;
    };
    string payload="NXTRANSLATE-NRO-1\n"+next+"\n"+std::to_string(image.size())+"\n"+batch::hash(image)+"\n";
    Release r;
    auto raw=sign(payload);
    assert(!decode(raw+"x",pk,r)&&!decode(raw.substr(0,63),pk,r));
    assert(!decode(sign(payload+"extra\n"),pk,r));
    assert(!decode(sign("NXT-FEED-1\n"+payload),pk,r));
    raw[0]^=1;assert(!decode(raw,pk,r));
    assert(decode(sign(payload),pk,r));
    assert(identity(path,Current)&&matches(temp,r));
    auto bad=r;bad.version=Current;
    assert(activate(path,bad,::rename)==Result::Invalid);
    bad=r;bad.version="0.8.3";assert(activate(path,bad,::rename)==Result::Invalid);
    write(temp,image+"x");
    assert(activate(path,r,::rename)==Result::Invalid);
    auto altered=image;altered.back()^=1;write(temp,altered);
    assert(activate(path,r,::rename)==Result::Invalid&&load(path)==current);
    write(temp,image);
    write(backup(path),"keep");
    assert(activate(path,r,::rename)==Result::Storage&&load(backup(path))=="keep");
    fs::remove(backup(path));
    auto fail=[&](const char* from,const char* to){return temp==from?-1:std::rename(from,to);};
    assert(activate(path,r,fail)==Result::Storage&&load(path)==current&&load(temp)==image);
    assert(activate(path,r,::rename)==Result::Success);
    assert(load(path)==image&&load(backup(path))==current&&!fs::exists(temp));
    assert(clearPartial(temp));
    write(temp,"interrupted");
    assert(clearPartial(temp)&&!fs::exists(temp)&&load(path)==image);
    fs::create_directory(temp);
    write(temp+"/keep","keep");
    assert(!clearPartial(temp)&&load(temp+"/keep")=="keep");
    std::cout<<"Signature, version, NRO, digest, backup and rollback OK\n";
}
