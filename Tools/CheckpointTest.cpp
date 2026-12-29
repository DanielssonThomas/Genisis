#include "../Source/Genisis/Storm.h"
#include <iostream>
using namespace Clearing;

int main(){
    Storm world(44,false,8);
    world.settle();
    for(int call=0;call<1600;++call) world.step();
    auto raw=world.snapshot();
    Storm loaded;
    if(world.time!=1525 || !loaded.restore(raw) || loaded.snapshot()!=raw){
        std::cerr<<"Seed 44 offline checkpoint failed at call 1600, time "<<world.time<<'\n';
        return 1;
    }
    // Reintroducing the unfunded repair must fail atomically.
    auto& learner=world.people[6];
    if(learner.job.type!=Lesson || !learner.patching() || learner.sticks || learner.task!=Think) return 2;
    learner.task=Build;
    if(loaded.restore(world.snapshot()) || loaded.snapshot()!=raw) return 3;
    learner.task=Think;
    for(int call=0;call<1600;++call){
        world.step();
        loaded.step();
    }
    if(world.snapshot()!=loaded.snapshot()) return 4;

    std::cout<<"Offline checkpoint and forward replay passed\n";
}
