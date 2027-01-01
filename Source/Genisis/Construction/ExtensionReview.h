#pragma once
#include "../Storm.h"

namespace Clearing::Construction {
inline bool completedHut(Storm& s,int builder,Point centre){
    auto& p=s.people[builder];
    auto& a=p.project;
    if(centre.distance({})>0) p.pos=centre;
    p.skills[Branches]=p.skills[Timber]=p.skills[Rope]=true;
    p.tired=p.hunger=p.thirst=0;
    p.sticks=s.kit[Hut].wood;
    p.fibre=s.kit[Hut].fibre;
    p.strength=60;
    p.consent=p.tool=true;
    p.social=1;
    p.task=Think;
    s.observe(p);
    auto lot=s.survey(builder);
    if(!lot.project.claimed()) return false;
    p.site=lot.location;
    a=lot.project;
    a.design=Lodge;
    if(!s.stageKit(p)) return false;
    p.work=180;p.wood=6;p.house=Hut;
    p.furniture[Roll]=true;
    p.pos=a.entry(p.site);
    s.facing[builder]=0;
    return true;
}

// Opening state for the offline acceptance run. The hut and its bedding
// already exist. All stands, weather, routes and extension supplies are live.
inline bool furnishedLodge(Storm& s,int seed,bool existing,Point centre={}){
    auto kit=s.kit;
    s=Storm(seed,false,4);
    s.kit=kit;
    s.settle();
    s.turns=0;
    s.historicalRooms=existing;
    bool built=completedHut(s,0,centre);
    s.historicalRooms=false;
    if(!built) return false;
    auto& p=s.people[0];
    // Both residents agree to the original invitation before offline handoff.
    s.controlled.fill(true);
    for(int i=1;i<s.size();++i){
        auto& q=s.people[i];
        q.task=Think;
        q.consent=true;
        q.pos={p.pos.x+i*.85,p.pos.y+1};
    }
    if(!s.executeOffer(0,1,"invite")) return false;
    s.observe(p);
    return true;
}
inline bool fullHousehold(Storm& s,Point centre={}){
    if(!furnishedLodge(s,166,true,centre)) return false;
    if(!s.commit(0,{"extend"},s.options(0))) return false;
    s.controlled.fill(false);
    s.time=314;
    return true;
}
}
