#pragma once
#include "../Construction/ExtensionReview.h"

namespace Clearing::Households {
// Previous fixtures retain the exact household histories captured by the
// schema-79 writer. Only playback uses the old rules, never ordinary loads.
template<int Seed,int Schema> struct Opening {
    static constexpr int seed=Seed,schema=Schema;
    static Storm start(Storm& camp){
        if constexpr(schema==Storm::CurrentSchema) return camp;
        Storm replay;
        if(!replay.loadRoster(camp.snapshot(schema),nullptr,PublicPopulation,true)) return Storm{};
        return replay;
    }
};
// Replay the original opening for 30 seconds. All eight claims precede
// the larger plans. Migrate before formation without scripting a resident.
template<int Seed,int Schema> struct Migrated : Opening<Seed,Schema> {
    static Storm opening(){
        Storm camp(Seed,false,8,Forest,false,2);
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
        return Opening<Seed,Schema>::start(migrated);
    }
};
template<int Seed,int Schema> struct Fresh : Opening<Seed,Schema> {
    static Storm opening(){
        Storm camp(Seed,false,8,Forest,false,2);
        camp.settle();
        return Opening<Seed,Schema>::start(camp);
    }
};
struct OfflineHome : Migrated<2864,Storm::FamilySpaceSchema> {
    static constexpr int formed=766,delivered=920,shared=953;
    static constexpr int host=1,guest=2;
};
struct NewHome : Fresh<3879,Storm::FamilySpaceSchema> {
    static constexpr int formed=1781,delivered=1782,shared=1783;
    static constexpr int host=0,guest=6;
};
struct LiveMigration : Migrated<1014,Storm::CurrentSchema> {
    static constexpr int host=7,guest=3,agreement=9,gift=8;
    static constexpr int formed=1887,delivered=2041,shared=2118;
    static constexpr int formationSteps=1933,deliverySteps=154,residenceSteps=90;
    static constexpr int previousHost=7,previousGuest=3;
    static constexpr Task beforeHost=Think,beforeGuest=Think;
};
struct LiveFoundation : Fresh<2630,Storm::CurrentSchema> {
    static constexpr int host=7,guest=1,agreement=9,gift=8;
    static constexpr int formed=1322,delivered=1341,shared=3412;
    static constexpr int formationSteps=1393,deliverySteps=19,residenceSteps=2106;
    static constexpr int previousHost=7,previousGuest=1;
    static constexpr Task beforeHost=Think,beforeGuest=Drink;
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
