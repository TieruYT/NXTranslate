#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>
#include "version.hpp"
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
string shown;
void text(int,int,int,int,const string& s,int=0){shown+=s+"\n";}
void box(int,int,int,int,int){}
void status(const string&,const string&,const string&,int){}
void refresh(){}
bool cancel=false;
bool proceed(){return !cancel;}
int padGetButtons(int*){return 0;}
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
using u32=uint32_t;
using u8=unsigned char;
constexpr u32 bg=7,sky=8;
constexpr int HidNpadButton_R=512,HidNpadButton_L=1024;
#define RGBA8_MAXALPHA(a,b,c) (a+b+c)
vector<u32> cover(128*128);
vector<u32> buffer(1280*720);
u32* pixels=buffer.data();
constexpr int stride=1280;
const string Home=".";
vector<u32> decodeCover(const u8*,unsigned long){return {};}
#include "covers.hpp"
#include "all_games.hpp"
int main(int argc,char** argv){
    namespace fs=std::filesystem;
    assert(argc==2);
    fs::current_path(argv[1]);
    {
        using namespace queueui;
        using plan::Presence;
        List rows;
        plan::PresenceMap map;
        for(auto id:plan::group){
            Item row;
            row.id=id;row.version="1.0.0";row.game="Example\nTitle";row.state=State::NoCatalog;
            rows.push_back(row);map[id]=Presence::Installed;
        }
        rows.front().state=State::External;
        rows[1].state=State::ConfigActive;
        rows[2].state=State::LocalManual;
        rows[3].state=State::LocalReady;
        for(int i=0;i<4;i++)assert(plan::nextStep(rows[i],Presence::Installed).size()>4);
        for(int i:{4,5})assert(plan::shortStatus(rows[i])=="Potrzebny IPS");
        assert(plan::shortStatus(rows[6])=="Brak plików PL");
        assert(plan::nextStep(rows[7],Presence::Missing)=="Zainstaluj grę");
        assert(plan::nextStep(rows[7],Presence::Unknown)=="Sprawdź instalację w HOME");
        Item other;other.id="0100000000019000";rows.push_back(other);
        auto group=plan::selection(rows,false);
        assert(group.size()==8&&plan::selection(rows,true).size()==9);
        drawTests(rows,map,group,7,false,true);
        drawTests(rows,map,plan::selection(rows,true),8,true,false);
        reports::start(".","0.15.0","test","host");
        string previous;
        assert(plan::save(rows,map,previous)&&plan::save(rows,map,previous));
        string dir="./switch/NXTranslate/reports/tests-test-";
        assert(!fs::exists(dir+"101.txt"));
        auto raw=plan::render(rows,map);
        assert(raw.starts_with("NX-TEST-2")&&raw.find("BuildID")!=string::npos);
        assert(raw.find("IPS+PC-assets")!=string::npos&&raw.find("built-in-IPS")!=string::npos);
        drawTests(rows,map,{},0,false,true,true);
        assert(wonder::matches(dir+"100.txt",raw)&&raw.find("Example Title")!=string::npos);
        assert(raw.find("ips-import/0100416004C00000/1.0.0")!=string::npos);
        assert(raw.find("ips-import/010007B010FCC000")==string::npos);
        rows[4].state=State::ImportReady;
        assert(plan::save(rows,map,previous)&&fs::exists(dir+"101.txt"));
        assert(wonder::matches(dir+"100.txt",raw));
        std::cout<<"8 test cases, full library, IPS paths, snapshots and deduplication OK\n";
    }
    for(auto ver:{"","1.0.0","1.2.2"})assert(official::wonder("sdmc:",ver)==batch::State::WonderVersion);
    for(auto ver:{"1.1.0","1.2.0","1.2.1"})assert(official::wonder("sdmc:",ver)==batch::State::WonderPatch);
    {
        using batch::State;
        const string sd="ips-sd";
        fs::create_directory(sd);
        auto state=[&](string v){return wonder::inspect(sd,v);};
        auto change=[&](string v,State expected){return wonder::change(sd,v,expected,true);};
        assert(!change("1.0.0",State::WonderPatch));
        assert(!wonder::change(sd,"1.1.0",State::WonderPatch,false));
        for(auto v:{"1.1.0","1.2.0","1.2.1"}){
            auto p=wonder::select(v);
            assert(p&&batch::hash(wonder::payload(*p))==p->digest);
            assert(change(v,State::WonderPatch));
            assert(state(v)==State::WonderManaged&&!change(v,State::WonderPatch));
            assert(change(v,State::WonderManaged)&&state(v)==State::WonderPatch);
            assert(wonder::owned(wonder::inbox(sd,*p),*p));
        }
        assert(change("1.1.0",State::WonderPatch));
        assert(state("1.2.1")==State::WonderOld&&!change("1.2.1",State::WonderPatch));
        assert(change("1.2.1",State::WonderOld)&&change("1.2.1",State::WonderPatch));
        const auto& p=*wonder::select("1.2.1");
        auto box=wonder::inbox(sd,p),live=wonder::live(sd),file=live+"/"+p.filename;
        std::ofstream(box)<<"occupied";
        assert(!change("1.2.1",State::WonderManaged)&&fs::exists(file));
        fs::remove(box);
        std::ofstream(live+"/other.txt")<<"protected";
        assert(state("1.2.1")==State::WonderConflict&&!change("1.2.1",State::WonderManaged));
        fs::remove(live+"/other.txt");
        std::ofstream(file)<<string(23,'x');
        assert(state("1.2.1")==State::WonderConflict&&!change("1.2.1",State::WonderManaged));
        std::ofstream(file,std::ios::binary)<<wonder::payload(p);
        assert(change("1.2.1",State::WonderManaged));
        string manual=wonder::root(sd)+"/Manual";
        fs::create_directory(manual);
        std::ofstream(manual+"/"+p.filename,std::ios::binary)<<wonder::payload(p);
        assert(state("1.2.1")==State::WonderDetected&&!change("1.2.1",State::WonderPatch));
        assert(!change("1.2.1",State::WonderManaged)&&fs::exists(manual+"/"+p.filename));
        std::cout<<"Wonder IPS version selection, manual installs, changed files and rollback OK\n";
    }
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
    rows.resize(35);
    for(size_t i=0;i<rows.size();i++){
        auto& r=rows[i];
        r.id=i<3?hexid(i+1):"0100000000"+std::to_string(100+i)+"000";
        r.game="A long title with more than three words";
        r.state=i==0?batch::State::Ready:(i==1?batch::State::External:batch::State::Outside);
        r.selected=false;
    }
    keys={HidNpadButton_AnyRight,HidNpadButton_X,HidNpadButton_A,HidNpadButton_Y,
          HidNpadButton_R,HidNpadButton_R,HidNpadButton_R,HidNpadButton_R,HidNpadButton_L,
          HidNpadButton_Y,HidNpadButton_AnyLeft,HidNpadButton_X,HidNpadButton_A};
    assert(queueui::selectCatalog(rows,2)&&rows[0].selected&&!rows[1].selected&&keys.empty());
    keys={HidNpadButton_R,HidNpadButton_B};
    assert(!queueui::selectCatalog(rows,0));
    rows.resize(63);
    for(auto& row:rows)row.state=batch::State::NoCatalog;
    rows[61].state=batch::State::Ready;
    rows[44].state=batch::State::Update;
    rows[25].state=batch::State::Version;
    rows[4].state=batch::State::Installed;
    rows[7].state=rows[8].state=rows[9].state=batch::State::External;
    queueui::orderLibrary(rows);
    assert(rows[0].state==batch::State::Ready&&rows[1].state==batch::State::Update);
    assert(rows[2].state==batch::State::Version&&rows[6].state==batch::State::External&&
           rows[7].state==batch::State::NoCatalog);
    {
        // Translations available now lead the list, official Polish closes it.
        using batch::State;
        auto make=[](const char* id,const char* game,const char* version,State state){
            batch::Item r;r.id=id;r.game=game;r.version=version;r.state=state;return r;
        };
        const queueui::List library={
            make("0100E0A01DD20000","Beyond Good & Evil","1.0.1",State::Official),
            make("0100DF200B24C000","Assault Android Cactus","1.0.2",State::NoCatalog),
            make("0100A760232D2000","LEGO Party!","1.4.3",State::OfficialCheck),
            make("0100DBF01000A000","Burnout Paradise","1.0.0",State::ImportActive),
            make("01001B300B9BE000","Diablo III","2.7.6",State::PackDetected),
            make("010030B00C316000","Planescape","1.0.4",State::PackAvailable),
            make("01006F8002326000","Animal Crossing","3.0.1",State::Update),
            make("010029B0118E8000","Need for Speed Hot Pursuit","1.0.3",State::WonderPatch),
            make("010007B010FCC000","Sniper Elite 4","1.0.3",State::LocalMissing),
            make("0100AB001A960000","Gothic II","1.0.3",State::Official)};
        auto names=[](const queueui::List& list){string out;for(auto& r:list)out+=r.game+"|";return out;};
        const string known="Need for Speed Hot Pursuit|Sniper Elite 4|Animal Crossing|Planescape|"
            "Burnout Paradise|Diablo III|LEGO Party!|";
        auto list=library;
        queueui::orderLibrary(list);
        assert(names(list)==known+"Assault Android Cactus|Beyond Good & Evil|Gothic II|");
        // The PL view cuts the list at the first title without a PL entry.
        queueui::orderLibrary(list,false);
        assert(names(list)==known+"Beyond Good & Evil|Gothic II|Assault Android Cactus|");
        for(int i=0;i<=int(State::Transfer);++i){
            auto r=make("0100000000001000","Any","1.0",State(i));
            assert((queueui::order(r,false)==6)==(queueui::priority(r.state)==5)&&queueui::order(r,false)<=6);
            assert(r.state==State::Official||queueui::order(r)<7);
        }
    }
    queueui::Art art;
    // Use distinct mock IDs for entries added by resize.
    for(size_t i=0;i<rows.size();i++)rows[i].id="0100000000"+std::to_string(100+i)+"000";
    for(int i=0;i<63;i++)queueui::drawCatalog(rows,i,63,7,art,1,0,true);
    queueui::drawCatalog(rows,6,7,7,art,1,0,true);
    vector<u32> icon(128*128,0xff123456);
    queueui::tileArt(0,0,rows[7],icon);
    assert((pixels[0]&255)==((pixels[0]>>8)&255)&&((pixels[0]>>8)&255)==((pixels[0]>>16)&255));
    queueui::tileArt(0,0,rows[0],icon);
    assert(pixels[0]==icon.front());
    using batch::State;
    constexpr u64 game=0x01001B300B9BE000ULL,pl=0x01001B300B9BF00EULL;
    auto noRead=[](u64,int,official::Entry*,int){assert(false);return -1;};
    auto unavailable=[](u64,int,official::Entry*,int){return -1;};
    auto other=[](u64,int,official::Entry* out,int){
        out[0]={pl-1,true,true};
        out[1]={pl,true,false};
        out[2]={pl,false,true};
        return 3;
    };
    auto present=[](u64 id,int pos,official::Entry* out,int size){
        assert(id==game);
        if(!pos)return size;
        out[0]={pl,true,true};
        return 1;
    };
    assert(official::classify(game,State::NoCatalog,present)==State::PackDetected);
    assert(official::classify(game,State::NoCatalog,other)==State::PackAvailable);
    assert(official::classify(game,State::NoCatalog,unavailable)==State::PackUnknown);
    assert(official::classify(game,State::External,noRead)==State::External);
    assert(official::classify(game+0x2000,State::NoCatalog,noRead)==State::NoCatalog);
    for(size_t i=1;i<std::size(official::titles);++i)
        assert(official::titles[i-1].game<official::titles[i].game);
    unsigned builtIn=0,ambiguous=0;
    std::set<u64> packs;
    for(const auto& item:official::titles){
        assert((item.game>>48)==0x0100&&(item.game&0xfff)==0);
        for(auto prior:{State::Ready,State::Installed,State::Occupied,State::Version,State::External})
            assert(official::classify(item.game,prior,noRead)==prior);
        if(!item.pack){
            auto expected=item.needsCheck?State::OfficialCheck:State::Official;
            assert(official::classify(item.game,State::NoCatalog,noRead)==expected);
            assert(official::classify(item.game,State::Unchecked,noRead)==expected);
            if(item.needsCheck)ambiguous++;else builtIn++;
            continue;
        }
        assert(!item.needsCheck&&packs.insert(item.pack).second);
        assert(item.pack>item.game+0x1000&&item.pack<item.game+0x2000);
        auto local=[&](u64 id,int pos,official::Entry* out,int size){
            assert(id==item.game);
            if(!pos)return size;
            out[0]={item.pack,true,true};
            return 1;
        };
        auto absent=[&](u64,int,official::Entry* out,int){
            out[0]={item.pack,true,false};out[1]={item.pack,false,true};
            out[2]={item.pack+1,true,true};
            return 3;
        };
        assert(official::classify(item.game,State::NoCatalog,local)==State::PackDetected);
        assert(official::classify(item.game,State::NoCatalog,absent)==State::PackAvailable);
        assert(official::classify(item.game,State::NoCatalog,unavailable)==State::PackUnknown);
    }
    std::cout<<builtIn<<" listed, "<<ambiguous<<" unconfirmed, "<<packs.size()<<" DLC IDs checked\n";
    assert(official::classify(0x0400000000000000ULL,State::NoCatalog,noRead)==State::NoCatalog);
    for(auto state:{State::PackAvailable,State::PackUnknown,State::PackDetected,State::Official,State::OfficialCheck}){
        rows[0].state=state;
        assert(queueui::priority(state)<5);
        queueui::drawCatalog(rows,0,63,7,art,0,0,true);
        queueui::tileArt(0,0,rows[0],icon);
        assert(pixels[0]==icon.front());
    }
    {
        // The Discord case: an old mod in the folder and an outdated game.
        const string id=hexid(1),live="sdmc:/atmosphere/contents/"+id,keep="sdmc:/switch/NXTranslate/stored/"+id+"-1";
        const auto outer=live+".saved";
        const bool had=fs::exists(live);
        if(had)fs::rename(live,outer);
        fs::create_directories(live+"/cheats");
        std::ofstream(live+"/cheats/a.txt")<<"cheat";
        batch::Item taken;
        taken.id=id;taken.game="Zelda";taken.version="1.6.0";taken.versions="1.9.0";
        taken.state=State::Occupied;taken.blocking="cheats/";
        queueui::List one{taken};
        shown.clear();
        queueui::drawCatalog(one,0,1,1,art,0,0,true);
        for(auto part:{"Potrzebna gra w wersji 1.9.0","W folderze: cheats/","A   Odłóż stary mod"})
            assert(shown.find(part)!=string::npos);
        one[0].version="1.9.0";shown.clear();
        queueui::drawCatalog(one,0,1,1,art,0,0,true);
        assert(shown.find("Potrzebna gra")==string::npos&&shown.find("W folderze")!=string::npos);
        string msg;
        cancel=true;
        assert(!queueui::moveOldMod(id,"Zelda",false,msg)&&fs::exists(live+"/cheats/a.txt")&&!msg.empty());
        assert(!queueui::offerStoredMod(id,"Zelda",msg));
        cancel=false;keys={HidNpadButton_A};shown.clear();
        assert(queueui::moveOldMod(id,"Zelda",false,msg)&&!fs::exists(live)&&fs::exists(keep+"/cheats/a.txt"));
        assert(shown.find("cheats/")!=string::npos);
        msg="kept";cancel=true;
        assert(!queueui::offerStoredMod(id,"Zelda",msg)&&msg=="kept"&&fs::exists(keep));
        cancel=false;keys={HidNpadButton_A};
        assert(queueui::offerStoredMod(id,"Zelda",msg)&&fs::exists(live+"/cheats/a.txt")&&!fs::exists(keep));
        assert(keys.empty());
        fs::remove_all(live);
        if(had)fs::rename(outer,live);
    }
    batch::Item wrong;
    wrong.id=hexid(1);wrong.version="3.0.1";wrong.versions="3.0.3";wrong.state=batch::State::Version;
    wrong.manifest=string(64,'a');
    queueui::List choices{wrong};
    keys={HidNpadButton_X,HidNpadButton_B};
    assert(!queueui::selectCatalog(choices,1)&&!choices[0].selected);
    keys={HidNpadButton_A};
    assert(queueui::selectCatalog(choices,1)&&choices[0].selected);
    keys={HidNpadButton_A,HidNpadButton_B};
    assert(!queueui::confirmTrial(wrong)&&keys.empty());
    keys={HidNpadButton_X};
    assert(queueui::confirmTrial(wrong)&&keys.empty());
    {
        auto other=wrong;other.id=hexid(2);
        queueui::List both{wrong,other};
        keys={HidNpadButton_X,HidNpadButton_AnyRight,HidNpadButton_X,HidNpadButton_A};
        assert(queueui::selectCatalog(both,2)&&keys.empty()&&both[0].selected&&both[1].selected);
        keys={HidNpadButton_A,HidNpadButton_B};
        assert(!queueui::reviewGroup(both)&&keys.empty()&&batch::canTry(both[0]));
        keys={HidNpadButton_X};
        assert(queueui::reviewGroup(both)&&both[0].state==State::Trial&&both[1].state==State::Trial);
        both.assign(8,wrong);
        for(auto& r:both)r.selected=true;
        keys={HidNpadButton_X,HidNpadButton_AnyRight,HidNpadButton_B};
        assert(!queueui::reviewGroup(both)&&keys.empty()&&batch::canTry(both.back()));
        both[2].state=State::Occupied;
        assert(!queueui::reviewGroup(both));
        assert(queueui::plan::ready(wrong,queueui::plan::Presence::Installed));
        assert(!queueui::plan::ready(wrong,queueui::plan::Presence::Missing));
        assert(!queueui::plan::ready(both[2],queueui::plan::Presence::Installed));
    }
    wrong.state=State::Unknown;
    wrong.versions="-";
    choices={wrong};
    keys={HidNpadButton_X,HidNpadButton_B};
    assert(!queueui::selectCatalog(choices,1)&&!choices[0].selected);
    keys={HidNpadButton_A};
    assert(queueui::selectCatalog(choices,1)&&choices[0].selected);
    keys={HidNpadButton_A,HidNpadButton_B};
    assert(!queueui::confirmTrial(wrong)&&keys.empty());
    keys={HidNpadButton_X};
    assert(queueui::confirmTrial(wrong)&&keys.empty());
    wrong.version="";
    assert(!queueui::confirmTrial(wrong));
    wrong.version="3.0.1";
    wrong.installedRelease="keep existing install";
    assert(!batch::canTry(wrong));
    // Simulate the single-game flow with a real Inbox and a mock controller.
    auto go=[](uint64_t){return true;};
    assert(installer::movePackage("sdmc:",hexid(1),"1.0",true,string(64,'a'),go)==installer::Result::Success);
    auto dir=batch::inbox("sdmc:",hexid(1));
    std::ofstream(dir+"/nxt.txt")<<"NXT-ROMFS-1\n"<<hexid(1)<<"\nA\nR\n-\npl\nhttps://example.org\n"
        <<string(64,'a')<<"\n1\n3\n"<<batch::hash("abc")<<"\t3\ten.txt\n";
    keys={HidNpadButton_X,HidNpadButton_A,HidNpadButton_B};
    batchMenu();
    assert(keys.empty()&&!live(1));
    choices={batch::inspect("sdmc:",hexid(1),"First","1.0",true)};
    assert(batch::canTry(choices.front())&&!choices[0].selected);
    choices[0].selected=true;
    queueui::Local local;
    keys={HidNpadButton_B};
    assert(!queueui::execute(local,choices,1,"Trial","",true)&&!live(1));
    keys={HidNpadButton_X,HidNpadButton_B};
    assert(queueui::execute(local,choices,1,"Trial","",true)&&live(1)&&keys.empty());
    assert(installer::movePackage("sdmc:",hexid(1),"1.0",true,string(64,'a'),go)==installer::Result::Success);
    string raw,msg;
    keys={HidNpadButton_B};
    assert(!queueui::reviewInboxTrial(hexid(1),"First","1.0",string(64,'a'),raw,msg)&&raw.empty());
    keys={HidNpadButton_X};
    assert(queueui::reviewInboxTrial(hexid(1),"First","1.0",string(64,'a'),raw,msg)&&!raw.empty());
    auto changed=raw+"x";
    assert(installer::movePackage("sdmc:",hexid(1),"1.0",false,string(64,'a'),go,&changed)==installer::Result::Invalid);
    assert(installer::movePackage("sdmc:",hexid(1),"1.0",false,string(64,'a'),go,&raw)==installer::Result::Success);
    assert(live(1)&&keys.empty());
    // The automatic path cannot authorize mismatches. Explicit group approval
    // stages both manifests together and B cancels before either installation.
    choices.clear();
    for(int i:{1,2}){
        auto id=hexid(i);
        assert(installer::movePackage("sdmc:",id,"1.0",true,string(64,'a'),go)==installer::Result::Success);
        auto path=batch::inbox("sdmc:",id);
        std::ofstream(path+"/nxt.txt")<<"NXT-ROMFS-1\n"<<id<<"\nA\nR\n1.0\npl\nhttps://example.org\n"
            <<string(64,'a')<<"\n1\n3\n"<<batch::hash("abc")<<"\t3\ten.txt\n";
        choices.push_back(batch::inspect("sdmc:",id,"Trial","1.2",true));
        assert(batch::canTry(choices.back()));
        choices.back().selected=true;
    }
    assert(!queueui::execute(local,choices,2,"Auto"));
    keys={HidNpadButton_B};
    assert(!queueui::execute(local,choices,2,"Group","",true)&&!live(1)&&!live(2));
    keys={HidNpadButton_X,HidNpadButton_B};
    assert(queueui::execute(local,choices,2,"Group","",true)&&live(1)&&live(2)&&keys.empty());
    for(int i:{1,2})assert(installer::movePackage("sdmc:",hexid(i),"1.2",true,string(64,'a'),go)==installer::Result::Success);
    std::cout<<"Group mismatch confirmation, auto rejection, cancel, install and undo OK\n";
    for(const auto& record:compatibility::records){
        batch::Item r;
        r.id=record.id;r.manifest=record.manifest;r.version=record.version;
        assert(compatibility::lookup(r)==&record);
        r.version="another";
        if(record.version[0])assert(compatibility::lookup(r)!=&record);
        r.manifest=string(64,'0');
        assert(!compatibility::lookup(r));
    }
    // Verify ALL built-in offline IPS profiles (Burnout, DOOM and 8 PLSwitchPatches).
    for(const auto& prof:language::profiles){
        assert(language::offline(prof));
        assert(language::inspect("sdmc:",prof,"9.9.9")==State::WonderVersion);
        assert(language::inspect("sdmc:",prof,prof.version)==State::WonderPatch);
        auto fetch=[](const language::File& f,string& out){
            assert(f.embedded!=nullptr);
            out.assign(reinterpret_cast<const char*>(f.embedded),f.size);
            return language::valid(f,out);
        };
        assert(language::change("sdmc:",prof,prof.version,State::WonderPatch,true,fetch));
        assert(language::inspect("sdmc:",prof,prof.version)==State::WonderManaged);
        assert(language::inspect("sdmc:",prof,"9.9.9")==State::WonderOld);
        assert(language::change("sdmc:",prof,prof.version,State::WonderManaged,true,fetch));
        assert(language::inspect("sdmc:",prof,prof.version)==State::WonderPatch);
        auto noFetch=[](const language::File&,string&){assert(false);return false;};
        assert(language::change("sdmc:",prof,prof.version,State::WonderPatch,true,noFetch));
        assert(language::inspect("sdmc:",prof,prof.version)==State::WonderManaged);
        assert(language::change("sdmc:",prof,prof.version,State::WonderManaged,true,noFetch));
        batch::Item probe;probe.id=prof.id;probe.version=prof.version;probe.state=State::WonderPatch;
        assert(queueui::plan::method(probe)=="built-in-IPS");
    }
    // Rayman Legends: Polish slot, then our texts for its gaps, then English.
    {
        auto be=[](uint32_t v){string s;for(int i=24;i>=0;i-=8)s+=char(v>>i);return s;};
        auto block=[&](uint32_t id,std::vector<string> t){
            string s=be(id)+be(uint32_t(t.size()));
            for(size_t i=0;i<t.size();++i)s+=be(uint32_t(i))+be(uint32_t(t[i].size()))+t[i];
            return s;
        };
        std::vector<string> en={"Teensies","Press [a.act] to make [m.act] cut the rope","Press [b.act] to jump","TBD"};
        string file=be(2)+block(0,en)+block(10,{"Małaki","","Press [b.act] to jump",""})+"end";
        assert(localpl::loc8(file));
        assert(file==be(2)+block(0,{"Małaki","Naciśnij [a.act], by [m.act] przeciął linę","Naciśnij [b.act], aby skoczyć","TBD"})+
            block(10,{"Małaki","","Press [b.act] to jump",""})+"end");
        assert(raymanpl::find("[a][b]unknown").empty()&&raymanpl::find("[a").empty()&&raymanpl::find("").empty());
    }
    // Verify special.hpp profiles including dual-version Zelda TOTK and multi-ID entries.
    assert(std::size(special::profiles)==25);
    assert(special::find("0100633007D48000","1.5.12620")!=nullptr);
    assert(special::hasWifi(*special::find("0100633007D48000","1.5.12620")));
    assert(special::hasWifi(*special::find("0100F2C0115B6000","1.4.2")));
    assert(special::hasWifi(*special::find("0100F2C0115B6000","1.4.3")));
    assert(special::hasWifi(*special::find("010006E0230AC000","2.1.0")));
    assert(special::hasWifi(*special::find("01005E701D168000","1.0.3")));
    assert(special::hasWifi(*special::find("01007A2027548000","1.0.3")));
    assert(special::hasWifi(*special::find("010055D009F78000","1.2.0")));
    assert(special::find("0100BA4026E94000","1.1.5")!=nullptr);
    assert(std::string(special::find("0100BA4026E94000","1.1.5")->release)=="v1.02");
    assert(special::find("0100E65002BB8000","1.6.15.13")!=nullptr);
    assert(!special::isLoader(*special::find("0100E65002BB8000","1.6.15.13")));
    assert(special::isLoader(*special::find("0100F2C0115B6000","1.4.3")));
    assert(std::string(special::find("0100F2C0115B6000","1.4.2")->version)=="1.4.2");
    assert(std::string(special::find("0100F2C0115B6000","1.4.3")->version)=="1.4.3");
    assert(special::extraCount(*special::find("010067300059A000"))==1);
    assert(special::extraCount(*special::find("0100317013770000"))==3);
    assert(special::extraCount(*special::find("010049900F546000"))==3);
    assert(special::extraCount(*special::find("0100AC20128AC000"))==2);
    assert(special::find("010006E0230AC000")->nroPatch);
    assert(special::find("01005E701D168000")->nroPatch);
    // Verify unified all-games directory & multi-version IPS lookup.
    {
        assert(std::size(language::profiles)==56);
    assert(std::string(language::find("0100F28011892000","1.0.12")->version)=="1.0.12");
        assert(std::string(language::find("010002100CDCC000","1.0")->version)=="1.0");
        assert(std::string(language::find("010002100CDCC000","1.1")->version)=="1.1");
        assert(std::string(language::find("0100416004C00000","1.4")->version)=="1.4");
        assert(std::string(language::find("0100416004C00000","1.4.1")->version)=="1.4.1");
        assert(std::string(language::find("010044500C182000","1.2.2")->version)=="1.2.2");
        assert(std::string(language::find("010044500C182000","1.2.19")->version)=="1.2.19");
        assert(std::string(language::find("0100D0E00E51E000","1.0.3")->version)=="1.0.3");
        assert(std::string(language::find("0100D0E00E51E000","2.0.3")->version)=="2.0.3");
        // A game update must leave the old patch undoable and the new one installable.
        auto embedded=[](const language::File& f,string& out){
            out.assign(reinterpret_cast<const char*>(f.embedded),f.size);
            return true;
        };
        int updates=0;
        for(auto& a:language::profiles)for(auto& b:language::profiles){
            if(&a==&b||std::string(a.id)!=b.id)continue;
            auto now=[&]{return language::resolve("sdmc:",a.id,b.version);};
            assert(now()==&b);
            assert(language::change("sdmc:",a,a.version,State::WonderPatch,true,embedded));
            assert(now()==&a&&language::inspect("sdmc:",*now(),b.version)==State::WonderOld);
            assert(language::change("sdmc:",*now(),b.version,State::WonderOld,true,embedded));
            assert(now()==&b&&language::inspect("sdmc:",*now(),b.version)==State::WonderPatch);
            assert(language::change("sdmc:",*now(),b.version,State::WonderPatch,true,embedded));
            assert(now()==&b&&language::inspect("sdmc:",*now(),b.version)==State::WonderManaged);
            assert(language::change("sdmc:",*now(),b.version,State::WonderManaged,true,embedded));
            ++updates;
        }
        assert(updates==10);
        {
            const string zelda="0100F2C0115B6000";
            auto older=special::find(zelda,"1.4.2"),newer=special::find(zelda,"1.4.3");
            special::Paths x("sdmc:",*older);
            auto progress=[](uint64_t){return true;};
            auto write=[](const string& path,const string& data){std::ofstream(path,std::ios::binary)<<data;};
            auto pick=[&]{return special::resolve("sdmc:",zelda,"1.4.3");};
            assert(pick()==newer&&special::resolve("sdmc:",zelda,"1.4.2")==older);
            std::filesystem::create_directories(x.data);
            write(x.data+"/nx-owner.txt",zelda+" "+older->dataHash+"\n");
            assert(pick()==older);
            std::filesystem::create_directories(std::filesystem::path(x.live).parent_path());
            std::filesystem::rename(x.data,x.live);
            assert(pick()==older);
            std::filesystem::remove(x.live+"/nx-owner.txt");
            write(x.live+"/manual","keep");
            assert(pick()==newer);
            std::filesystem::remove_all(x.live);
            // Same rules with a small stand-in, since the real pack is not in Git.
            auto pack=*older;
            const string digest=batch::hash(batch::hash("pack")+"  a.bin\n");
            pack.files=1;pack.bytes=4;pack.dataHash=digest.c_str();
            auto state=[&](const string& version){return special::Check{pack,progress}.inspect(x,version,true);};
            std::filesystem::create_directories(x.data);
            write(x.data+"/a.bin","pack");
            write(x.data+"/nx-owner.txt",zelda+" "+digest+"\n");
            // Leftovers of a removed mod do not stop special packs either.
            std::filesystem::create_directories(x.live+"/romfs/empty");
            write(x.live+"/romfs_metadata.bin","cache");
            assert(state("1.4.2")==State::LocalReady);
            assert(special::change(x,pack,"1.4.2",true,State::LocalReady,progress));
            assert(!std::filesystem::exists(x.live+"/romfs_metadata.bin"));
            assert(state("1.4.2")==State::LocalActive&&state("1.4.3")==State::LocalRecover);
            // An unknown version is not proof of a mismatch, any other one is for ExeFS.
            assert(state("")==State::LocalActive&&state("9.9.9")==State::LocalRecover);
            assert((special::Check{pack,progress}.inspect(x,"9.9.9",false)==State::LocalActive));
            pack.label="RomFS";
            assert(state("9.9.9")==State::LocalActive&&state("1.4.3")==State::LocalRecover);
            pack.label=older->label;
            assert(special::change(x,pack,"1.4.3",true,State::LocalRecover,progress));
            assert(state("1.4.3")==State::LocalVersion&&state("1.4.2")==State::LocalReady);
            assert(!std::filesystem::exists(x.live)&&std::filesystem::exists(x.data+"/a.bin"));
            std::filesystem::remove_all(x.box);
        }
        for(auto id:{"01007BB017812000","0100ABD01785C000","010060801843A000","0100207007EB2000","01007A2027548000"}){
            auto p=special::find(id);
            assert(special::outdated(*p,"9.9.9")&&!special::outdated(*p,p->version)&&!special::outdated(*p,""));
        }
        assert(!special::outdated(*special::find("0100E65002BB8000"),"9.9.9"));
        std::cout<<"Game update with two IPS or special profiles: undo and reinstall OK\n";
        auto rows=allgames::collect({},{},{"0100416004C00000"});
        assert(rows.size()==98);
        assert(rows.front().id=="0100416004C00000"&&rows.front().owned&&rows.front().kind==allgames::Kind::Ips);
        int ips=0,spec=0,loc=0,port=0;
        for(const auto& r:rows){
            if(r.kind==allgames::Kind::Ips)ips++;
            else if(r.kind==allgames::Kind::Special)spec++;
            else if(r.kind==allgames::Kind::Local)loc++;
            else if(r.kind==allgames::Kind::Port)port++;
            if(r.id=="01004AB00A260000")assert(r.version=="1.0.3");
            if(r.id=="010090400D366000")assert(r.version=="1.0.3");
        }
        assert(ips==52&&spec==24&&loc==20&&port==2);
        std::cout<<"Unified all-games directory OK: "<<rows.size()<<" non-WiFi entries (55 IPS profiles, 1 *-nx port)\n";
    }
    std::cout<<"All 55 built-in offline IPS profiles and 24 special profiles OK\n";
    std::cout<<"Unknown targets, isolated trial, undo and compatibility evidence OK\n";
    std::cout<<"One-game mismatch review, explicit X and B cancel OK\n";
    std::cout<<"Official PL, DLC pagination, wrong pack and unreadable status OK\n";
    std::cout<<"63 games, priority, cover grid and grayscale OK\n";
    std::cout<<"Queue controls, two-game install, archived title, catalog filter OK\n";
}
