#pragma once
#include "CareReview.h"

namespace Clearing::Households {
// A completed sleeping bay for the child, beside the parents' existing household.
inline bool familyOpening(Storm& camp,bool existingBay=false){
    if(!careOpening(camp)) return false;
    auto& owner=camp.people[0];
    auto& peer=camp.people[2];
    for(int actor:{0,2}){
        auto& p=camp.people[actor];
        p.female=actor==0;
        p.style=(p.style&~1)+int(p.female);
        p.assignVoice(camp.seed*2654435761u);
        p.bornAt=camp.time-25*Storm::yearSeconds;
    }
    camp.controlled.fill(true);
    // The schema 35 migration controls start with an original sleeping bay.
    camp.historicalRooms=existingBay;
    bool started=camp.startExtension(0);
    camp.historicalRooms=false;
    if(!started) return false;
    owner.project.extension.work=180;
    owner.project.extension.wood=6;
    owner.task=peer.task=Think;
    owner.skills[Bucket]=peer.skills[Bucket]=true;
    owner.gatherFood(camp.time);
    camp.controlled.fill(false);
    return camp.spareBed(0);
}
}
