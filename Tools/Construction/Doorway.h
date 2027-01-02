#pragma once
#include "../../Source/Genisis/Storm.h"

// The same paid installation and ordinary sleep request drive portable
// checks and the follow camera. The second bed is available for contention.
namespace Clearing::DoorTrial {
inline bool opening(Storm& world,int item,bool spacious=true,bool checkedPlot=false){
    world=Storm(checkedPlot?47:97,false,2);
    world.settle();
    world.turns=0;
    world.beasts.clear();
    auto& p=world.people[0];
    p.task=Think;
    p.thirst=p.hunger=p.wet=p.tired=p.cold=0;
    p.consent=true;
    p.skills.set(Branches);
    p.skills.set(Rope);
    p.skills.set(Timber);
    // Seed 97 passes the house and landing surveys here. The old (8,8)
    // demonstration point placed the pivot stop on a timber stand.
    p.site={9,24};
    p.project.design=Construction::Lodge;
    p.project.spacious=spacious;
    if(checkedPlot){
        p.site={2,-4};
        p.project.prepare=true;
        p.project.orientation=Construction::Lodge;
        if(!world.assessGround(p.site).supports(true) || !world.fits(0,p.site,p.project)) return false;
    }
    p.pos=p.project.entry(p.site);
    p.sticks=world.kit[Hut].wood;
    p.packWood.add(Oak,p.sticks);
    p.fibre=world.kit[Hut].fibre;
    if(!world.stageKit(p)) return false;
    p.work=180;
    p.wood=6;
    p.house=Hut;
    p.sticks=2;
    p.packWood.add(Willow,2);
    p.fibre=1;
    world.rebuild();
    if(item>=0){
        if(!Storm::entranceItem(item) ||
           !world.commit(0,{item==PivotDoor?"make-door":"make-flap",item},world.options(0))) return false;
        for(int tick=0;tick<world.kit[item].fittingSeconds();++tick) world.advanceJob(0);
        if(!p.furniture[item]) return false;
    }
    world.controlled.fill(true);
    p.tired=.65;
    return world.place(0)==0 && world.commit(0,{"sleep",1},world.options(0)) && p.task==Sleep;
}
}
