#pragma once
#include "../Construction/TerritoryReview.h"

namespace Clearing::Civilization {
// Two represented camps at an occupied mine. Work, offers, signatures,
// travel and payment are ordinary simulation decisions after this meeting.
inline bool mineMeeting(Storm& world){
    if(!Construction::territoryOpening(world)) return false;
    for(auto& person:world.people){
        person.trust=person.social=person.giving=1;
        person.consent=true;
    }
    for(int actor:{0,2}) world.civicDuty(world.campOf(actor));
    world.time+=60;
    for(int actor:{0,2}){
        world.civicDuty(world.campOf(actor));
        for(int motion:{Charter::Assembly,Charter::Work,Charter::Stock})
            if(!world.convene(actor,motion)) return false;
        if(!(world.civicPower(actor,Charter::Work) && world.civicPower(actor,Charter::Stock))) return false;
        world.observe(world.people[actor]);
    }
    return true;
}
inline bool confirmDelegates(Storm& world){
    for(auto [host,guest]:{std::pair{0,2},std::pair{2,0}}){
        world.people[guest+1].pos=world.people[guest].pos;
        world.introduce(host,guest);
        world.introduce(host,guest+1);
        if(!world.commit(host,{"check-membership",guest+1},world.options(host))) return false;
        world.people[host].job={};
    }
    return true;
}
inline bool offlineShift(Storm& world){
    if(!mineMeeting(world) || !confirmDelegates(world)) return false;
    world.controlled.fill(false);
    for(int tick=0;tick<60;++tick){
        world.step();
        auto& job=world.people[2].job;
        if(job.type==Storm::MineSilver && job.remaining==1) return world.silverLeft==Storm::SilverReserve;
    }
    return false;
}
}
