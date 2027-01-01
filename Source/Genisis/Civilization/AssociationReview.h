#pragma once
#include "../Construction/ExtensionReview.h"

namespace Clearing::Civilization {
// Three independent settlements send two residents each to the first home.
// The middle town has a nominated officer. The last assembly is divided.
inline bool threeTowns(Storm& world){
    auto kit=world.kit;
    world=Storm(166,false,6);
    world.kit=kit;
    world.settle();
    world.turns=0;
    world.homeCamp={0,0,1,1,2,2};
    world.otherCouncils.resize(2);
    world.history.localBronze.resize(3);
    const char* names[]={"Aster","Birch","Cedar"};
    const Point sites[]={{},{-74,14},{17.38,-3.96}};
    for(int camp=0;camp<3;++camp){
        int actor=2*camp;
        world.facing[actor]=0;
        // Recreate the three established halls on their pre-78 parcels.
        world.historicalRooms=true;
        bool built=Construction::completedHut(world,actor,sites[camp]);
        world.historicalRooms=false;
        if(!built) return false;
        world.recordResidence(actor,{Storm::Residence::Village,0,actor+1,actor+1,actor+1,
            world.time,9,6,900,0,true,names[camp]});
        world.civicDuty(camp);
    }
    world.time+=60;
    for(auto& p:world.people){
        p.pos=world.people[0].site;
        p.pos.x+=(p.id-1)%2;
        p.pos.y+=((p.id-1)/2-1)*1.1;
        p.hunger=p.thirst=p.tired=0;
        p.trust=p.social=p.giving=1;
        p.consent=true;
        p.task=Think;
    }
    for(int actor:{0,2,4}){
        world.civicDuty(world.campOf(actor));
        if(!world.convene(actor,actor==2?Charter::Nominee:Charter::Assembly,actor==2?2:0) ||
           (actor==2 && !world.convene(actor,Charter::Appoint)) || !world.convene(actor,Charter::Work)) return false;
    }
    for(auto [host,peer]:{std::pair{0,2},std::pair{2,0},std::pair{0,4},std::pair{4,0}}){
        world.introduce(host,peer);
        world.introduce(host,peer+1);
        if(!world.discussVisitor(host,peer,"check-membership")) return false;
    }
    world.people[5].social=world.people[5].trust=0;
    world.controlled.fill(false);
    return true;
}
inline bool townVote(Storm& world){
    return world.convene(0,Charter::Recognize,0,2) && world.convene(0,Charter::Federate,0,2) &&
        world.associations.size()==1 && world.convene(0,Charter::Federate,0,4) &&
        world.associations.size()==1 && world.agreements.back().outcome==-1 &&
        world.hallRecognized(world.associations.front()) && !world.siteRights(0,2);
}
}
