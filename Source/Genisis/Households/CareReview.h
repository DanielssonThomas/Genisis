#pragma once
#include "../Construction/ExtensionReview.h"

namespace Clearing::Households {
// Reproducible offline opening for both the disk gate and portable check.
inline bool careOpening(Storm& camp){
    if(!Construction::fullHousehold(camp)) return false;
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
