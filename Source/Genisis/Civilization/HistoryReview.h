#pragma once
#include "BronzeReview.h"

namespace Clearing {
// Controlled daily reviews after ordinary offline mining, smelting and tool use.
// Advance only the day boundary. No autonomous sourcing is implied.
inline void supplyReview(Storm& world,int missed=-1){
    using Inventory::FoodGroup;
    for(int i=0;i<world.size();++i){
        auto& p=world.people[i];
        p.hunger=p.thirst=.2;
        p.intake.safeDrinks=0;
        p.intake.consumed={};
        if(i==missed) continue;
        p.intake.drink(Inventory::WaterSource::Rain);
        p.intake.eat(FoodGroup::Pulses);
        p.intake.eat(FoodGroup::Fruit);
    }
    world.time=(world.time/720+1)*720;
    world.closeSupplyDay();
}
inline bool historyLoss(Storm& world){
    if(!beforeBronze(world) || afterBronze(world)<0 || world.history.bronzeAt!=-1) return false;
    supplyReview(world,0);
    for(int d=0;d<4;++d) supplyReview(world);
    if(world.history.bronzeAt!=world.time) return false;
    supplyReview(world,0);
    return world.history.setbacks.size()==1 && world.history.setbacks.front().lostAt==world.time;
}
inline bool historyRecovery(Storm& world){
    for(int d=0;d<4;++d) supplyReview(world);
    return !world.modelDecisions && world.history.setbacks.size()==1 &&
        world.history.setbacks.front().restoredAt==world.time;
}
}
