#pragma once
#include "../Storm.h"

namespace Clearing {
// Start an ordinary offline camp. Stop in a live smelt for the disk checkpoint.
inline bool beforeBronze(Storm& world,bool beforeEntrances=false){
    world=Storm(97,false,8);
    world.replayBeforeEntrances=beforeEntrances;
    world.historicalWildlife=beforeEntrances;
    world.historicalRooms=beforeEntrances;
    world.settle();
    for(int tick=0;tick<6000;++tick){
        world.step();
        for(auto& p:world.people)
            if(p.job.type==Storm::SmeltBronze && p.job.remaining==12 && !world.freshBatches) return true;
    }
    return false;
}
inline int afterBronze(Storm& world){
    for(int tick=0;tick<6000;++tick){
        world.step();
        if(world.freshBatches<2) continue;
        for(auto& p:world.people) if(p.bronzeCourses && p.bronzeAxes && p.axesMade) return p.id-1;
    }
    return -1;
}
}
