// Compiled against each accepted revision. No game save directory is read or written.
#include "Storm.h"
#include <fstream>
#include <iostream>
#include <cassert>
using namespace Clearing;

#if ORIGIN==79
#include "Households/CareReview.h"
#include "Storage/Replay.h"

// Use the last pre-passage writer for both complete household histories.
template<class Home> static void record(const std::wstring& path){
    auto world=Home::opening();
    Replay tape;
    tape.begin(path.c_str(),world);
    for(int tick=0;tick<4300 && world.time<Home::shared;++tick){
        tape.step(world);
        world.step();
    }
    assert(world.time==Home::shared && world.place(Home::host)==Home::host &&
           world.place(Home::guest)==Home::host);
    if(!tape.finish(world)) std::exit(2);
}
int wmain(int argc,wchar_t** argv){
    if(argc!=2) return 1;
    const std::wstring prefix=argv[1];
    // The editor discovers raw saves by m*-*.txt. Keep tapes out of that set.
    record<Households::OfflineHome>(prefix+L"migrated.replay");
    record<Households::NewHome>(prefix+L"fresh.replay");
    return 0;
}
#else
static void save(Storm& s,const std::string& path){
    std::string raw=s.snapshot();
    Storm copy;
    if(!copy.restore(raw) || copy.snapshot()!=raw){
        std::cerr<<"Historical writer cannot round-trip "<<path<<'\n';
        std::exit(2);
    }
    std::ofstream out(path+".txt",std::ios::binary);
    out<<raw;
    out.close();
    assert(out);
    std::cout<<path<<" schema "<<Storm::CurrentSchema<<" terrain "<<s.terrainVersion<<" t "<<s.time<<" people "<<s.size()
        <<" roofs "<<s.roofs()<<" wildlife "<<s.beasts.size()<<" bytes "<<raw.size()<<'\n';
}

int main(int argc,char** argv){
    if(argc!=2) return 1;
    const std::string prefix=argv[1];
    Storm s(473,false,8);
    s.settle();
    save(s,prefix+"opening");
#if ORIGIN==4
    bool transit=false,partial=false,mid=false,damaged=false;
#endif
    for(int k=0;k<2000;++k){
        s.step();
#if ORIGIN==4
        for(auto& p:s.people){
            if(!transit && p.load){save(s,prefix+"transit");transit=true;}
            if(!partial && p.wood && p.wood<6 && p.work>0){save(s,prefix+"partial");partial=true;}
            if(!mid && p.task==Build && p.work>34 && p.work<52){save(s,prefix+"active");mid=true;}
            if(!damaged && p.work==180 && p.project.claimed()){
                Storm d=s;
                auto& a=d.people[p.id-1].project;
                a.condition=.31;
                a.defects=2;
                a.mending=9;
                save(d,prefix+"damaged");
                damaged=true;
            }
        }
#endif
    }
    save(s,prefix+"developed");
#if ORIGIN==4
    assert(transit && partial && mid && damaged);
#elif ORIGIN==5
    Storm legacy(731,false,8,Forest,false,1);
    legacy.settle();
    for(int k=0;k<220;++k) legacy.step();
    save(legacy,prefix+"terrain1");
    Storm rain(882,false,8,Marsh,false,2,1.5);
    rain.settle();
    rain.stormNow();
    rain.extract(rain.trees.front(),rain.trees.front().stock,rain.people.front());
    for(auto& crop:rain.harvest) assert(crop.take(rain.time,25));
    save(rain,prefix+"rain");
#endif
    Storm crowded(731,false,30);
    crowded.settle();
    for(int k=0;k<610;++k) crowded.step();
    save(crowded,prefix+"crowded");
}
#endif
