#pragma once
#include "../Storm.h"

namespace Clearing {
inline Storm barterClearing(){
    Storm s(97,false,3);
    s.settle();
    s.turns=0;
    s.beasts.clear();
    s.trees[0]={Point{10,0},6,-1,Oak,0};
    s.rebuild();
    for(int i=0;i<s.size();++i){
        s.controlled[i]=true;
        s.people[i].pos=s.trees[0].pos;
        s.observe(s.people[i]);
    }
    s.people[0].gatherFood(s.time);
    s.people[1].skills.set(Branches);
    return s;
}
}
