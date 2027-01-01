#pragma once
#include "Journey.h"

namespace CampUI {
// Both checks watch the same untouched opening. An earlier distant departure
// disqualifies a camp even if a newer receipt has replaced that journey.
struct JourneyReview {
    // On seed 3 with larger sites the second camp also travels for timber
    // before the carrier returns. Keep that opening in the portable migration test.
    static constexpr int seed=1, originalSeed=3;
    int traveller=-1,local=-1;

    bool observe(Clearing::Storm& world,Clearing::Storm::StandChecks checks=Clearing::Storm::StandChecks::Scheduled){
        std::vector<bool> away(world.campCount());
        for(int tick=0;tick<1200;++tick){
            world.step({},checks);
            traveller=local=-1;
            for(int i=0;i<world.size();++i){
                const auto& p=world.people[i];
                if(p.journey.started<0 || !distantTimber(world,p)) continue;
                away[world.campOf(i)]=true;
                if(p.load && p.journey.finished<0) traveller=i;
            }
            if(traveller<0) continue;
            for(int i=0;i<world.size();++i){
                if(!away[world.campOf(i)] && world.people[i].journey.delivered>0){
                    local=i;
                    return true;
                }
            }
        }
        return false;
    }
};
}
