#pragma once
#include "BarterReview.h"

namespace Clearing {
inline bool missedCut(Storm& s){
    s=barterClearing();
    s.people[1].sticks=2;
    s.people[1].packWood.add(Oak,2);
    if(!s.commit(0,{"hire-wood",2},s.options(0))) return false;
    int lastReply=s.people[0].offer.deadline-1;
    for(int tick=0;tick<lastReply;++tick) s.step();
    if(s.time!=lastReply) return false;
    if(!s.commit(1,{"accept",1},s.options(1))) return false;
    s.step();
    return s.openCut(0,1) && s.people[0].provisions==1 && s.trees[0].stock==6;
}
}
