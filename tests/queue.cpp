#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>
#include "batch.hpp"
using std::string;
using std::to_string;
using std::vector;
using u64=uint64_t;
struct Game {u64 id;string name,version;bool loaded=false;};
vector<Game> games={{1,"First",""},{2,"Second",""},{3,"Third",""}};
string hexid(u64 i){return "01000000000"+to_string(i)+"0000";}
void fetch(Game& g,bool){g.loaded=true;g.version="1.0";}
string note;
bool quit=false;
int nsStatus=0,pad=0;
bool R_SUCCEEDED(int n){return n==0;}
int nsIsAnyApplicationEntityInstalled(u64 id,bool* present){*present=id!=3;return 0;}
string tr(const char* pl,const char*){return pl;}
struct ScreenFrame {~ScreenFrame(){}};
constexpr int mint=0,white=1,muted=2,active=3,card=4,amber=5;
void text(int,int,int,int,const string&,int=0){}
void box(int,int,int,int,int){}
void status(const string&,const string&,const string&,int){}
void refresh(){}
bool proceed(){return true;}
bool appletMainLoop(){return true;}
void padUpdate(int*){}
void svcSleepThread(int){}
u64 armGetSystemTick(){return 1;}
u64 armTicksToNs(u64 n){return n;}
enum {HidNpadButton_A=1,HidNpadButton_X=2,HidNpadButton_AnyDown=4,HidNpadButton_B=8,
      HidNpadButton_AnyUp=16,HidNpadButton_AnyRight=32,HidNpadButton_AnyLeft=64,
      HidNpadButton_Plus=128,HidNpadButton_Y=256};
vector<int> keys;
int padGetButtonsDown(int*){
    assert(!keys.empty());
    int key=keys.front();keys.erase(keys.begin());return key;
}
#include "batch_ui.hpp"
int main(int argc,char** argv){
    namespace fs=std::filesystem;
    assert(argc==2);
    fs::current_path(argv[1]);
    for(auto& g:games){
        string id=hexid(g.id);
        auto dir=batch::inbox("sdmc:",id);
        fs::create_directories(dir+"/romfs");
        std::ofstream(dir+"/romfs/en.txt")<<"abc";
        std::ofstream(dir+"/nxt.txt")<<"NXT-ROMFS-1\n"<<id<<"\nA\nR\n1.0\npl\nhttps://example.org\n"
            <<string(64,'a')<<"\n1\n3\n"<<batch::hash("abc")<<"\t3\ten.txt\n";
    }
    auto live=[](int n){return fs::exists("sdmc:/atmosphere/contents/"+hexid(n));};
    keys={HidNpadButton_B};
    batchMenu();
    assert(!live(1)&&!live(2));
    keys={HidNpadButton_X,HidNpadButton_A,HidNpadButton_B};
    batchMenu();
    assert(!live(1)&&live(2)&&!live(3));
    assert(installer::movePackage("sdmc:",hexid(2),"1.0",true,string(64,'a'),[](uint64_t){return true;})
        ==installer::Result::Success);
    keys={HidNpadButton_A,HidNpadButton_B};
    batchMenu();
    assert(live(1)&&live(2)&&!live(3));
    queueui::List rows(3);
    rows[0].state=batch::State::Ready;rows[0].selected=true;
    rows[1].state=rows[2].state=batch::State::Outside;
    keys={HidNpadButton_Y,HidNpadButton_AnyRight,HidNpadButton_X,HidNpadButton_Y,HidNpadButton_A};
    assert(queueui::dialog(rows,"demo")&&!rows[2].selected);
    assert(keys.empty());
    std::cout<<"Queue controls, two-game install, archived title, catalog filter OK\n";
}
