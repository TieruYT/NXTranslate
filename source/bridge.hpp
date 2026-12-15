#pragma once
#include <sys/socket.h>
#include <arpa/inet.h>
#include <poll.h>
#include <unistd.h>
#include <sodium.h>
#include <cstring>
#include <cstdio>
#include "scan.hpp"

namespace bridge {
using std::string;
struct Socket {
    int fd=-1;
    ~Socket(){if(fd>=0)close(fd);}
};
inline bool transfer(int fd,void* buf,size_t bytes,bool writing=true) {
    auto ptr=static_cast<unsigned char*>(buf);
    while(bytes){
        auto n=writing?send(fd,ptr,bytes,0):recv(fd,ptr,bytes,0);
        if(n<=0) return false;
        ptr+=n;bytes-=n;
    }
    return true;
}
inline bool frame(int fd,const unsigned char* key,const unsigned char* prefix,
                  uint64_t index,const string& name,const string& file,size_t size) {
    unsigned char nonce[24];
    memcpy(nonce,prefix,16);
    for(int i=0;i<8;i++) nonce[i+16]=static_cast<unsigned char>(index>>(8*i));
    std::vector<unsigned char> data(16+name.size()+1+size);
    memcpy(data.data()+16,name.data(),name.size());
    if(size) {
        FILE* f=fopen(file.c_str(),"rb");
        if(!f) return false;
        bool ok=fread(data.data()+17+name.size(),1,size,f)==size && fgetc(f)==EOF && !ferror(f);
        fclose(f);
        if(!ok) return false;
    }
    if(crypto_secretbox_easy(data.data(),data.data()+16,data.size()-16,nonce,key)) return false;
    uint32_t length=htonl(data.size());
    return transfer(fd,&length,4) && transfer(fd,data.data(),data.size());
}

// NXT3: commit the console's ephemeral public key and nonce before the
// peer chooses its public key. Reveal, verify the client proof, compare
// the short authentication string in person, then allow one transfer.
struct Session {
    unsigned char sk[32]{},rx[32]{},tx[32]{};
    ~Session(){sodium_memzero(this,sizeof(*this));}
};
template<class Confirm, class Report>
bool stream(int fd,const unsigned char* random48,const string& id,
            const string& base,const scan::Results& r,bool overlay,Confirm confirm,Report progress) {
    Session session;
    unsigned char hello[36]={'N','X','T','3'};
    unsigned char reveal[48],client[32],proof[32],expected[32],shortCode[32];
    crypto_kx_seed_keypair(reveal,session.sk,random48);
    memcpy(reveal+32,random48+32,16);
    crypto_hash_sha256(hello+4,reveal,sizeof(reveal));
    if(!transfer(fd,hello,sizeof(hello)) || !transfer(fd,client,32,false))return false;
    if(crypto_kx_server_session_keys(session.rx,session.tx,reveal,session.sk,client))return false;
    if(!transfer(fd,reveal,sizeof(reveal)) || !transfer(fd,proof,32,false))return false;
    crypto_auth_hmacsha256(expected,hello,sizeof(hello),session.rx);
    if(sodium_memcmp(proof,expected,sizeof(proof)))return false;
    crypto_auth_hmacsha256(shortCode,reveal,sizeof(reveal),session.rx);
    uint32_t number=0;
    for(int i=0;i<4;i++)number=(number<<8)|shortCode[i];
    char digits[7];
    snprintf(digits,sizeof(digits),"%06u",unsigned(number%1000000));
    if(!confirm(string(digits)))return false;
    const auto* key=session.tx;
    const auto* prefix=reveal+32;
    if(!frame(fd,key,prefix,0,id,"",0))return false;
    for(size_t i=0;i<r.hits;i++){
        auto& item=r.items[i];
        if(!progress(i,r.hits) || !frame(fd,key,prefix,i+1,(overlay?"":"romfs/")+item.path,
                                         base+item.path,item.size))return false;
    }
    return frame(fd,key,prefix,r.hits+1,"END","",0);
}
}
