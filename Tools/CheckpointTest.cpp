#include "../Source/Genisis/Storm.h"
#include <iostream>
using namespace Clearing;

static int checkpoint(bool historical){
    Storm world(44,false,8);
    world.replayBeforeEntrances=historical;
    world.historicalWildlife=historical;
    world.replayInventory(historical?Storm::EntranceSchema-1:Storm::CurrentSchema);
    world.settle();
    for(int call=0;call<1600;++call) world.step();
    world.replayBeforeEntrances=false;
    world.finishWildlifeReplay();
    world.replayInventory(Storm::CurrentSchema);
    auto raw=world.snapshot();
    Storm loaded;
    if((historical && world.time!=1525) || !loaded.restore(raw) || loaded.snapshot()!=raw){
        std::cerr<<"Seed 44 offline checkpoint failed at call 1600, time "<<world.time<<'\n';
        return 1;
    }
    if(historical){
        // Reintroducing the unfunded repair must fail atomically.
        auto& learner=world.people[6];
        if(learner.job.type!=Lesson || !learner.patching() || learner.sticks || learner.task!=Think) return 2;
        learner.task=Build;
        if(loaded.restore(world.snapshot()) || loaded.snapshot()!=raw) return 3;
        learner.task=Think;
    }
    for(int call=0;call<1600;++call){
        world.step();
        loaded.step();
    }
    if(world.snapshot()!=loaded.snapshot()) return 4;

    return 0;
}

int main(){
    if(int result=checkpoint(true)) return result;
    if(int result=checkpoint(false)) return result;
    std::cout<<"Offline checkpoint and forward replay passed\n";
}
