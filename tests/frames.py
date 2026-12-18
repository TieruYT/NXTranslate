"""Compile the real screen functions against a strict, in-memory frame mock.
Run with Python and g++ on Linux. An optional source path tests a prior build.
"""
import pathlib
import sys
import subprocess
import tempfile

root=pathlib.Path(__file__).resolve().parents[1]
src=pathlib.Path(sys.argv[1]) if len(sys.argv)>1 else root/"source/main.cpp"
cpp=src.read_text(encoding="utf-8")
def section(start,stop):
    i=cpp.index(start)
    return cpp[i:cpp.index(stop,i)]

mock=r'''
#include "scan.hpp"
#include <cassert>
#include <stdexcept>
#include <iostream>
using std::string;
using std::vector;
using std::to_string;
using u32=uint32_t;
using u64=uint64_t;
struct Game {u64 id;string name,version;bool loaded=false,mod=true,ready=false,managed=false,manual=false;};
vector<Game> games={{1,"Luigi","1.0"}};
vector<u32> cover;
int pos=0, indexRow=0;
string note;
bool overlay=true,browsing=false,mounted=false,showAll=false;
scan::Results result;
u64 host=1;
int fb=0,openFrames=0,presented=0;
u32* pixels;
u32 stride;
constexpr u32 bg=0,card=1,active=2,white=3,mint=4,amber=5,muted=6;
#include "version.hpp"
string tr(const char* pl,const char*){return pl;}
string hexid(u64){return "1";}
string profile(u64){return "NLOC";}
void fetch(Game&,bool){}
void romfsUnmount(const char*){}
void box(int,int,int,int,u32){}
void text(int,int,int,u32,const string&,int=1190){}
void* framebufferBegin(int*,u32* pitch){
    if(openFrames)throw std::runtime_error("next begin before previous frame was presented");
    openFrames++; *pitch=1280*4;return nullptr;
}
void framebufferEnd(int*){assert(openFrames==1);openFrames--;presented++;}
'''
frame = "struct ScreenFrame" if "struct ScreenFrame" in cpp else "void beginScreen()"
mock+=section("void back()",frame)+section(frame,"bool proceed()")
mock+=section("void drawResults()","void actions(")+section("void draw()","int main(")
if "string saveLibrary()" in cpp:
    mock+=r'''
#include <filesystem>
#include <fstream>
const string Home=".";
bool ensure(const string& path){std::filesystem::create_directories(path);return true;}
bool exists(const string& path){return std::filesystem::exists(path);}
u64 armGetSystemTick(){return 1;}
bool proceed(){return true;}
'''
    mock+=section("string saveLibrary()","enum class Phase")
    mock+=r'''
void testLibrary(){
    assert(saveLibrary().starts_with("OK"));
    std::ifstream input("reports/library-1.txt",std::ios::binary);
    string data((std::istreambuf_iterator<char>(input)),std::istreambuf_iterator<char>());
    assert(data=="NXT-LIBRARY-1\n1\t1.0\t1\n");
    assert(!saveLibrary().starts_with("OK"));
    presented=0;
}
'''
else:
    mock+="void testLibrary(){}"
mock+=r'''
int main(){
    testLibrary();
    try{
        for(int i=0;i<1000;i++){
            draw();
            status("Scan","Luigi");
            browsing=true;
            if(i%2==0){
                for(auto file:scan::LuigiFiles)scan::add(result,file,150);
                scan::order(result);
            }
            draw();
            back();
            draw();
        }
        assert(openFrames==0&&presented==4000);
        std::cout<<"1000 library -> scan -> results -> library cycles OK\n";
    }catch(const std::runtime_error& ex){
        std::cerr<<ex.what()<<'\n';
        return 2;
    }
}
'''
with tempfile.TemporaryDirectory() as tmp:
    exe=pathlib.Path(tmp)/"frames"
    subprocess.run(["g++","-x","c++","-std=c++20","-I",str(root/"source"),"-o",str(exe),"-"],
                   input=mock,text=True,check=True)
    sys.exit(subprocess.run([str(exe)],cwd=tmp).returncode)
