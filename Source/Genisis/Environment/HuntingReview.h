#pragma once
#include "../Storm.h"

namespace Clearing::HuntingReview {
inline Storm opening(int kind=Storm::Deer){
    Storm camp(731,false,3);
    camp.settle();
    camp.turns=0;
    camp.leader=-1;
    auto& hunter=camp.people[0];
    hunter.pos={100,0};
    hunter.task=Walk;
    hunter.hunger=.55;
    hunter.thirst=hunter.tired=.1;
    hunter.discover(StoneAxe);
    hunter.skills.set(Snaring);
    hunter.sticks=hunter.fibre=1;
    hunter.huntAttempts=4;
    hunter.huntCatches=2;
    camp.destination[0]={114,0};
    camp.facing[0]=0;
    camp.controlled[0]=true;
    auto& scout=camp.people[1];
    scout.pos={100,12};
    scout.task=Walk;
    scout.hunger=scout.thirst=scout.tired=.1;
    camp.destination[1]={140,12};
    camp.people[2].pos={130,30};
    camp.beasts={{{103.,0},kind}};
    camp.beasts[0].activity="Resting";
    camp.beasts[0].fatigue=.88;
    camp.seedWildlife();
    camp.explored.set();
    return camp;
}
}