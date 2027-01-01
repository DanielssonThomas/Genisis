#pragma once
#include "../Construction/ExtensionReview.h"

namespace Clearing::Households {
// The original household starts with eight pre-change claims. Replay the
// original opening through its first 30 seconds, then migrate before the
// natural formation, handoff and disk checks. No resident is scripted.
struct OfflineHome {
    static constexpr int seed=2864,formed=766,delivered=920,shared=953;
    static constexpr int host=1,guest=2;
    static Storm opening(){
        Storm camp(seed,false,8,Forest,false,2);
        camp.historicalRooms=true;
        camp.settle();
        Storm replay;
        if(!replay.loadRoster(camp.snapshot(73),nullptr,PublicPopulation,true)) return Storm{};
        for(int tick=0;tick<300 && replay.time<30;++tick) replay.step();
        if(replay.time!=30) return Storm{};
        for(auto& actor:replay.people)
            if(!actor.project.claimed() || actor.project.spacious) return Storm{};
        Storm migrated;
        if(!migrated.restore(replay.snapshot(73)) || migrated.historicalRooms) return Storm{};
        return migrated;
    }
};
// Fresh-world counterpart. Both residents start in separate new homes.
struct NewHome {
    static constexpr int seed=3879,formed=1781,delivered=1782,shared=1783;
    static constexpr int host=0,guest=6;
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
