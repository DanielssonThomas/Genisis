#pragma once
#include "ExtensionReview.h"

namespace Clearing::Construction {
// Use an actual hearth and the original tin vein on the same side of both
// cell boundaries. Both adults meet at the seam for the recognition decision.
inline bool territoryOpening(Storm& world){
    if(!fullHousehold(world)) return false;
    world.homeCamp={0,0,1,1};
    world.otherCouncils.resize(1);
    world.history.localBronze.resize(2);
    auto& miner=world.people[2];
    miner.pos=world.deposits[1].pos;
    miner.hunger=miner.thirst=miner.tired=0;
    miner.discover(Pack);
    miner.discover(StoneAxe);
    world.observe(miner);
    world.people[0].task=Think;
    world.people[0].pos=miner.pos;
    world.controlled.fill(true);
    return Storm::claimCell(miner.pos)==Storm::claimCell(world.people[0].site);
}
inline bool workTin(Storm& world){
    if(!world.mineOre(2,1)) return false;
    for(int tick=0;tick<Storm::metalSeconds(Storm::MineTin);++tick) world.advanceMetal(2);
    return world.people[2].job.type<0;
}
}
