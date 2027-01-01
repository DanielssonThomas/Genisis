#pragma once
#include "../Construction/ExtensionReview.h"

namespace Clearing::Households {
// Natural offline household shared by the formation, handoff and disk checks.
struct OfflineHome {
    static constexpr int seed=2864,formed=766,delivered=920,shared=953;
    static Storm opening(){
        Storm camp(seed,false,8,Forest,false,2);
        camp.settle();
        return camp;
    }
};
// Reproducible offline opening for both the disk gate and portable check.
inline bool careOpening(Storm& camp,Point centre={}){
    if(!Construction::fullHousehold(camp,centre)) return false;
    camp.people[0].project.extension={};
    camp.beasts.clear();
    for(auto& p:camp.people){
        p.task=Think;
        p.consent=true;
        p.social=p.trust=1;
        p.thirst=p.hunger=p.tired=.1;
    }
    camp.people[0].gatherFood(camp.time);
    camp.facing[2]=3.14;
    return camp.interact(2,0,Gift) && camp.askHousehold(0,2);
}
}
