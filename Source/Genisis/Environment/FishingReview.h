#pragma once
#include "../Storm.h"

namespace Clearing::FishingReview {
inline Storm opening(int site){
    Storm camp(731,false,1,Forest,false,site==coastBank?Storm::ContinentalTerrain:2);
    camp.settle();
    camp.turns=0;
    camp.leader=-1;
    auto& p=camp.people[0];
    p.pos=camp.fishingBank(site);
    p.task=Think;
    p.hunger=.7;
    p.thirst=p.tired=.1;
    p.discover(Rope);
    p.sticks=p.fibre=1;
    p.known[1]=false;
    camp.explored.set();
    return camp;
}
inline bool cast(Storm& camp){
    if(!camp.commit(0,{"eat",1},camp.options(0))) return false;
    camp.step();
    return true;
}
inline bool storeAndReload(Storm& camp,int k){
    if(!camp.dropStock(1,Inventory::Good::Food,1)) return false;
    auto save=camp.snapshot();
    if(!camp.restore(save) || !camp.pickUpStock(1,Inventory::Good::Food,1)) return false;
    const auto& p=camp.people[0];
    return p.rod && p.casts==fishKinds[k].practice && p.provisions==1 && p.lots.size()==1 &&
        p.lots.front().fish==k && camp.shoals[k].units==fishKinds[k].capacity-1;
}
}
