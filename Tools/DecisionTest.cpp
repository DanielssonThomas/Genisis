#include "../Source/Genisis/Storage/Replay.h"
#include <cassert>
#include <iostream>
using namespace Clearing;
static void authorizedPlan(){
    Storm camp(731,false,5);
    camp.settle();
    camp.turns=0;
    camp.leader=0;
    camp.controlled.fill(true);
    Storm::GroupPlan proposal;
    proposal.planner=camp.people[0].id;
    proposal.goal=4;
    for(int i=4;i>=0;--i){
        auto& p=camp.people[i];
        p.task=Think;
        int direction=0;
        while(direction<8 && (!camp.reachable(camp.waypoint(i,direction)) || camp.flooded(camp.waypoint(i,direction)))) ++direction;
        assert(direction<8);
        proposal.members.push_back({p.id,4,direction,10+i,1});
    }
    auto before=camp.snapshot();
    // A prior release writes schema 19 in both checkpoints. Verify even one
    // altered field in its final checkpoint is still caught.
    auto tape=[&](Storm& end){
        std::stringstream data;
        data<<"ClearingReplay 5 "<<std::quoted(camp.snapshot(19))
            <<"\nE "<<camp.time<<" "<<camp.start<<" "<<camp.end<<" "<<int(camp.weather)<<" "
            <<std::setprecision(17)<<camp.intensity<<" "<<camp.phaseIndex<<" 0 "<<std::quoted(end.snapshot(19))<<"\n";
        Storm copy;
        return Replay::play(data,copy);
    };
    assert(tape(camp));
    Storm tampered=camp;
    tampered.people[3].reason="Other assignment";
    assert(!tape(tampered));
    assert(!camp.proposePlan(1,proposal));
    auto forged=proposal;
    forged.planner=camp.people[1].id;
    assert(!camp.proposePlan(1,forged));
    assert(!camp.proposePlan(0,forged));
    auto duplicate=proposal;
    duplicate.members.back().actor=duplicate.members.front().actor;
    assert(!camp.proposePlan(0,duplicate));
    auto outOfBounds=proposal;
    outOfBounds.members[1].node=8;
    assert(!camp.proposePlan(0,outOfBounds));
    assert(camp.snapshot()==before);
    assert(camp.proposePlan(0,proposal));
    Storm restored;
    assert(restored.restore(camp.snapshot()) && restored.snapshot()==camp.snapshot());
    for(int now=9;now<15;++now){
        camp.time=now;
        camp.dispatchPlan();
        for(int i=0;i<5;++i){
            assert(camp.people[i].task==(now>=10+i?Walk:Think));
            if(now>=10+i) assert(camp.destination[i].distance(camp.waypoint(i,proposal.members[4-i].node))<.001);
        }
    }
    Storm lost(731,false,5);
    lost.settle();
    lost.turns=0;
    lost.leader=0;
    lost.people[0].known.set(0);
    proposal.members={{lost.people[1].id,2,0,1,1}};
    assert(lost.proposePlan(0,proposal));
    lost.resources[0]={1.e6,1.e6};
    lost.time=1;
    lost.dispatchPlan();
    assert(lost.people[1].task==Think);
}
int main(){
    authorizedPlan();
    Storm a(731,false,8);
    a.observe(a.people[0]);
    a.people[1].remember("PRIVATE_SENTINEL");
    auto request=a.options(0);
    assert(request.find("PRIVATE_SENTINEL")==std::string::npos);
    assert(request.find("forage")==std::string::npos);
    assert(!a.commit(0,{"forage",1},request));
    Storm b=a;
    assert(a.commit(0,{"drink",0},request));
    assert(b.commit(0,{"eat",1},request));
    a.step(); b.step();
    assert(a.people[0].pos.distance(b.people[0].pos)>1);
    assert(!a.commit(0,{"eat",1},request));
    assert(!b.commit(0,{"teach",99},request));
    assert(!a.events.empty());
    Storm world(731,false,2);
    world.controlled[0]=world.controlled[1]=true;
    for(auto& p:world.people){
        world.observe(p);
        p.consent=true;
        p.pos={0,0};
    }
    world.people[0].provisions=1;
    world.people[0].foodExpiry=500;
    double initialMass=world.people[0].mass()+world.people[1].mass();
    auto first=world.options(0);
    auto stale=world.options(1);
    assert(world.commit(0,{"offer-food",2},first));
    assert(!world.commit(1,{"drink",0},stale));
    assert(world.awaitingAnswer(0));
    auto pending=world.snapshot();
    Storm copy;
    assert(copy.restore(pending));
    copy.controlled=world.controlled;
    assert(copy.snapshot()==pending);
    assert(copy.commit(1,{"decline",1},copy.options(1)));
    assert(copy.people[0].provisions==1 && copy.people[1].provisions==0);
    auto consent=world.options(1);
    world.people[0].consent=false;
    assert(!world.commit(1,{"accept",1},consent));
    world.people[0].consent=true;
    assert(world.commit(1,{"accept",1},world.options(1)));
    assert(world.people[0].provisions==0 && world.people[1].provisions==1);
    assert(world.people[0].mass()+world.people[1].mass()==initialMass);
    Storm transferred;
    assert(transferred.restore(world.snapshot()));
    auto& recipient=transferred.people[1];
    assert(recipient.foodExpiry==500 && recipient.volume()>=.2 && !recipient.skills[Barrel]);
    for(int tick=0;tick<30 && transferred.talking();++tick) transferred.step();
    assert(!transferred.talking());
    recipient.task=Eat;
    recipient.hunger=.7;
    for(int tick=0;tick<10 && recipient.provisions;++tick) transferred.step();
    assert(!recipient.provisions && !recipient.hunger);
    recipient.sticks=3;
    recipient.stone=2;
    assert(!recipient.canStoreFood());
    recipient.gatherFood(30);
    assert(!recipient.provisions);
    Storm routine(731,false,1);
    routine.people[0].hunger=.97;
    routine.controlled[0]=routine.waiting[0]=true;
    routine.step();
    assert(routine.people[0].task==Eat);
    Storm route(731,false,1);
    route.settle();route.turns=0;
    auto& scout=route.people[0];
    scout.task=Walk;
    scout.hunger=scout.thirst=scout.tired=.1;
    route.destination[0]={3,0};
    scout.pos={0,0};
    assert(route.previewWalk(0) && !route.boundary(0));
    route.signalDecision(0);
    route.signalDecision(0);
    assert(route.boundary(0));
    assert(route.commit(0,{"continue",0},route.options(0)));
    route.signalDecision(0);
    assert(!route.boundary(0) && scout.task==Walk);
    auto restored=route.snapshot();
    Storm resumed;
    assert(resumed.restore(restored) && !resumed.boundary(0));
    int baseline=0,current=0;
    for(int trip=0;trip<16;++trip){
        route.time+=60;
        route.destination[0]={double(1+trip%5),0};
        baseline+=route.previewWalk(0);
        current+=route.boundary(0);
    }
    assert(baseline==16 && !current);
    std::cout<<"Near-arrival request candidates over 16 walk scenarios: preview "<<baseline<<", event scheduler "<<current<<" before arrival\n";
    Storm witnesses(731,false,3);
    witnesses.settle();witnesses.turns=0;
    witnesses.people[0].pos={101,0};
    witnesses.people[1].pos={102,0};
    auto& observer=witnesses.people[2];
    observer.pos={100,0};
    observer.task=Walk;
    observer.hunger=observer.thirst=observer.tired=.1;
    witnesses.facing[2]=0;
    assert(!witnesses.boundary(2));
    assert(witnesses.interact(0,1,Broken));
    assert(witnesses.boundary(2));
    Storm trapped(731,false,1);
    trapped.settle();trapped.turns=0;
    auto& traveller=trapped.people[0];
    traveller.task=Walk;
    traveller.pos={100,0};
    traveller.hunger=traveller.thirst=traveller.tired=.1;
    assert(!trapped.boundary(0));
    for(int k=0;k<12;k++){
        double heading=k*3.141592653589793/6;
        trapped.trees[k].pos={100+.8*cos(heading),.8*sin(heading)};
    }
    assert(!trapped.travel(traveller,{105,0},1.));
    assert(trapped.boundary(0));
    Storm wardrobe(731,false,3);
    assert(wardrobe.people[0].outfit==Outfit::Summer);
    wardrobe.people[1].outfit=Outfit::Winter;
    wardrobe.people[2].outfit=Outfit::Unclothed;
    Storm dressed;
    assert(dressed.restore(wardrobe.snapshot()));
    assert(dressed.people[0].outfit==Outfit::Summer);
    assert(dressed.people[1].outfit==Outfit::Winter);
    assert(dressed.people[2].outfit==Outfit::Unclothed);
    Record previous;
    previous.data<<"Genisis 2 14 0 0 ";
    wardrobe.archive(previous,14);
    assert(dressed.restore(previous.data.str()+" EndOfCamp"));
    for(auto& person:dressed.people) assert(person.outfit==Outfit::Summer);
    wardrobe.people[2].outfit=Outfit(3);
    assert(!dressed.restore(wardrobe.snapshot()));
    assert(dressed.people[2].outfit==Outfit::Summer);
    Storm before(731,false,1);
    Record old;
    old.data<<"Genisis 2 1 0 0 ";
    before.archive(old,1);
    assert(copy.restore(old.data.str()+" EndOfCamp") && copy.events.empty());
    std::cout<<"Different routes, isolation and stale action checks passed\n";
}
