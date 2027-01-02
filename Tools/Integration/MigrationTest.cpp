// Read actual pinned writers. Compare every field by projecting back onto that
// exact legacy layout before advancing the migrated camp.
#include "Storm.h"
#include "Storage/Replay.h"
#include "Households/CareReview.h"
#include <cassert>
#include <fstream>
#include <iostream>
using namespace Clearing;

static std::string read(const std::string& path){
    std::ifstream in(path,std::ios::binary);
    if(!in){std::cerr<<"Missing generated fixture "<<path<<'\n';std::exit(2);}
    return {std::istreambuf_iterator<char>(in),{}};
}

static void rejected(Storm& s,const std::string& raw){
    auto before=s.snapshot();
    if(s.restore(raw) || s.snapshot()!=before){
        std::cerr<<"Unexpected restore of malformed save or mutation of live state\n";
        std::exit(3);
    }
}

static void test(const std::string& name){
    const auto raw=read("Intermediate/Legacy/"+name+".txt");
    std::cout<<"Testing "<<name<<" for unique layout and exact trailer"<<std::endl;
    Storm s(991,false,2);
    if(!s.restore(raw)){
        std::cerr<<"Cannot read "<<name<<'\n';
        std::exit(1);
    }
    rejected(s,raw+" EndOfCamp");
    const int schema=name.starts_with("m3")?17:18;
    Record out;
    out.data<<"Genisis 2 "<<schema<<" 0 0 ";
    s.archive(out,schema,name.starts_with("m4")?Storm::Layout18::Construction:Storm::Layout18::Ecology);
    if(out.data.str()+" EndOfCamp"!=raw){
        std::cerr<<"Historical field drift in "<<name<<'\n';std::exit(1);
    }
    auto migrated=s.snapshot();
    assert(s.snapshot(45).starts_with("Genisis 2 45 0 0 "));
    assert(s.snapshot(46).starts_with("Genisis 2 46 0 0 "));
    assert(s.snapshot(47).starts_with("Genisis 2 47 0 0 "));
    assert(s.snapshot(48).starts_with("Genisis 2 48 0 0 "));
    assert(s.snapshot(49).starts_with("Genisis 2 49 0 0 "));
    assert(s.snapshot(50).starts_with("Genisis 2 50 0 0 "));
    assert(s.snapshot(68).starts_with("Genisis 2 68 0 0 "));
    assert(s.snapshot(69).starts_with("Genisis 2 69 0 0 "));
    assert(s.snapshot(70).starts_with("Genisis 2 70 0 0 "));
    assert(s.snapshot(71).starts_with("Genisis 2 71 0 0 "));
    assert(s.snapshot(72).starts_with("Genisis 2 72 0 0 "));
    assert(s.snapshot(73).starts_with("Genisis 2 73 0 0 "));
    assert(s.snapshot(78).starts_with("Genisis 2 78 0 0 "));
    assert(s.snapshot(79).starts_with("Genisis 2 79 0 0 "));
    assert(migrated.starts_with("Genisis 2 80 0 0 "));
    Record previous;
    previous.data<<"Genisis 2 19 0 0 ";
    s.archive(previous,19);
    Storm old;
    assert(old.restore(previous.data.str()+" EndOfCamp") && old.snapshot()==migrated);
    assert(old.restore(s.snapshot(20)) && old.snapshot()==migrated);
    assert(old.restore(s.snapshot(21)) && old.snapshot()==migrated);
    assert(old.restore(s.snapshot(22)) && old.snapshot()==migrated);
    assert(old.restore(s.snapshot(23)) && old.snapshot()==migrated);
    assert(old.restore(s.snapshot(24)) && old.snapshot()==migrated);
    assert(old.restore(s.snapshot(25)) && old.snapshot()==migrated);
    assert(old.restore(s.snapshot(26)) && old.snapshot()==migrated);
    assert(old.restore(s.snapshot(27)) && old.snapshot()==migrated);
    assert(old.restore(s.snapshot(28)) && old.snapshot()==migrated);
    assert(old.restore(s.snapshot(29)) && old.snapshot()==migrated);
    assert(old.restore(s.snapshot(30)) && old.snapshot()==migrated);
    assert(old.restore(s.snapshot(31)) && old.snapshot()==migrated);
    assert(old.restore(s.snapshot(32)) && old.snapshot()==migrated);
    assert(old.restore(s.snapshot(39)) && old.snapshot()==migrated);
    assert(old.restore(s.snapshot(40)) && old.snapshot()==migrated);
    assert(old.restore(s.snapshot(41)) && old.snapshot()==migrated);
    assert(old.restore(s.snapshot(42)) && old.snapshot()==migrated);
    assert(old.restore(s.snapshot(43)) && old.snapshot()==migrated);
    assert(old.restore(s.snapshot(44)) && old.snapshot()==migrated);
    assert(old.restore(s.snapshot(45)) && old.snapshot()==migrated);
    assert(old.restore(s.snapshot(46)) && old.snapshot()==migrated);
    assert(old.restore(s.snapshot(47)) && old.snapshot()==migrated);
    assert(old.restore(s.snapshot(48)) && old.snapshot()==migrated);
    assert(old.restore(s.snapshot(49)) && old.snapshot()==migrated);
    assert(old.restore(s.snapshot(73)) && old.snapshot()==migrated);
    assert(old.restore(s.snapshot(78)) && old.snapshot()==migrated);
    Storm reload;
    assert(reload.restore(migrated) && reload.snapshot()==migrated);
    rejected(reload,raw.substr(0,raw.size()-36)+" EndOfCamp");
    rejected(reload,raw.substr(0,raw.size()-10)+" 726 18 2 EndOfCamp");
    rejected(reload,migrated+" EndOfCamp");
    rejected(reload,"Genisis 2 18 0 0 "+migrated.substr(17));
    rejected(reload,"Genisis 2 19 0 0 "+raw.substr(17));
    rejected(reload,"Genisis 2 20 0 0 "+raw.substr(17));
    rejected(reload,"Genisis 2 21 0 0 "+raw.substr(17));
    rejected(reload,"Genisis 2 22 0 0 "+raw.substr(17));
    rejected(reload,"Genisis 2 23 0 0 "+raw.substr(17));
    rejected(reload,"Genisis 2 24 0 0 "+raw.substr(17));
    rejected(reload,"Genisis 2 25 0 0 "+raw.substr(17));
    rejected(reload,"Genisis 2 26 0 0 "+raw.substr(17));
    rejected(reload,"Genisis 2 27 0 0 "+raw.substr(17));
    rejected(reload,"Genisis 2 28 0 0 "+raw.substr(17));
    rejected(reload,"Genisis 2 29 0 0 "+raw.substr(17));
    rejected(reload,"Genisis 2 30 0 0 "+raw.substr(17));
    rejected(reload,"Genisis 2 999 0 0 "+raw.substr(17));
    const int t=s.time;
    for(int tick=0;tick<320;tick++){
        s.step();reload.step();
        if(tick%80==79){
            auto next=s.snapshot();
            assert(next==reload.snapshot() && reload.restore(next) && next==reload.snapshot());
        }
    }
    assert(s.time>t);
    std::cout<<"Migrated "<<name<<" t="<<t<<" through "<<s.time<<" without field loss or drift\n";
}

template<class Home> static void householdTape(const char* name){
    std::ifstream input(std::string("Intermediate/Legacy/m79-")+name+".replay",std::ios::binary);
    Storm world;
    assert(Replay::play(input,world));
    assert(world.seed==Home::seed && world.time==Home::shared && !world.historicalDoors);
    assert(world.place(Home::host)==Home::host && world.place(Home::guest)==Home::host);
    assert(world.household(Home::host) && world.household(Home::host)->deliveriesMade==1);
    std::cout<<"Schema 79 household tape / seed "<<world.seed<<" through "<<world.time
             <<" / historical writer matched exactly"<<std::endl;
}
int main(){
    householdTape<Households::OfflineHome>("migrated");
    householdTape<Households::NewHome>("fresh");
    for(std::string key:{"m32","m31","m4","m5"})
        for(std::string phase:{"opening","developed","crowded"}) test(key+"-"+phase);
    for(std::string key:{"m4-transit","m4-partial","m4-active","m4-damaged","m5-terrain1","m5-rain"}) test(key);
    std::cout<<"Migration PASS 18 historical saves, exact legacy projection, invalid input and subsequent advancement\n";
}
