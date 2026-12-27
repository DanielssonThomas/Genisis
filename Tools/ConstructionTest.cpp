#include "../Source/Genisis/Storm.h"
#include <iostream>
#include <cassert>
using namespace Clearing;
int main(){
    Storm world(473,false,8);
    world.settle();
    for(auto& p:world.people) if(!p.seen && p.site.distance({})>0){
        std::cerr<<"FAIL: preassigned lot before first observation or choice\n";
        return 1;
    }
    bool staged=false;
    for(int tick=0;tick<3000;++tick){
        world.step();
        for(auto& p:world.people) staged|=p.work>0 && p.wood>0 && p.wood<6;
    }
    assert(staged && world.roofs()>0);
}

