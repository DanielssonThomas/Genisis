// The wet starting basin must not grant free land or prevent all construction.
#include "Storm.h"
#include <cassert>
#include <iostream>
using namespace Clearing;
namespace C=Clearing::Construction;

int main(){
    Storm s(731,false,8);
    s.settle();
    C::Project lot;
    lot.design=C::Byre;
    lot.orientation=1;
    lot.spacious=lot.prepare=true;
    Point wet{26.9708,4.12989};
    assert(s.fits(3,wet,lot));
    lot.prepare=false;
    assert(!s.fits(3,wet,lot));
    int roofs=0,prepared=0,draining=0;
    for(int tick=0;tick<6400;++tick){
        s.step();
        roofs=std::max(roofs,s.roofs());
        for(auto& p:s.people){
            if(!p.project.claimed()) continue;
            auto g=s.assessGround(p.site);
            assert(g.slope<=.46 && g.flood<=.78 && g.stability>.1 && g.moisture<.95);
            if(g.suitability>=.34) continue;
            assert(p.project.prepare && g.flood<.62 && g.drainage>.2);
            if(p.work<30) assert(!p.project.reinforced);
            else {assert(p.project.reinforced);++prepared;}
            if(p.task==Build && C::stage(p.work)==C::Drain) ++draining;
        }
    }
    std::cout<<"Wet basin peak roofs "<<roofs<<" prepared "<<prepared<<" drainage ticks "<<draining<<std::endl;
    assert(roofs && prepared && draining);
}
