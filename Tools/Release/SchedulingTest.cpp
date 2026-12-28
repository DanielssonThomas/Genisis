#include "../../Source/Genisis/Decision/Scheduling.h"
#include <cassert>
#include <iostream>

using namespace Clearing;

int main(){
    Storm world(731,false,4);
    world.settle();
    world.turns=0;
    world.leader=-1;
    world.beasts={{{105,0},Storm::Bear}};
    for(int i=0;i<world.size();++i){
        auto& p=world.people[i];
        p.pos={100.,double(i)};
        p.hunger=p.thirst=p.tired=.1;
        p.task=i?Walk:Think;
        world.facing[i]=0;
        world.controlled[i]=true;
        if(i) world.observe(p);
        assert(world.boundary(i));
    }
    world.people[2].tired=.8;
    world.facing[3]=3.141592653589793;
    DecisionSchedule schedule;
    schedule.refresh(world);
    assert(schedule.priority(world,1)>schedule.priority(world,0));
    assert(!schedule.deferred(world,1));
    assert(!schedule.deferred(world,2)); // personal needs
    assert(!schedule.deferred(world,3)); // unrelated observation
    world.facing[3]=0;
    schedule.refresh(world,true);
    assert(!schedule.deferred(world,3));
    schedule.refresh(world);
    assert(schedule.deferred(world,3));
    auto pending=schedule;
    world.facing[1]=3.141592653589793;
    pending.refresh(world);
    assert(!pending.deferred(world,3)); // first witness lost sight before dispatch
    world.facing[1]=0;
    schedule.dispatched(1);
    assert(world.commit(1,{"continue",0},world.options(1)));
    schedule.refresh(world);
    assert(schedule.deferred(world,3)); // same sighting after the answer
    world.time+=7;
    world.observe(world.people[3]); // a new observation can re-open the event
    schedule.refresh(world);
    assert(!schedule.deferred(world,3));
    schedule.dispatched(3);
    Storm smaller(731,false,1);
    smaller.settle();
    smaller.beasts=world.beasts;
    schedule.refresh(smaller); // prior observer no longer in this roster
    schedule.refresh(world);
    world.people[3].task=Think;
    assert(world.boundary(3) && !schedule.deferred(world,3));
    assert(!schedule.queueExpired(world,7.99));
    assert(schedule.queueExpired(world,8.));
    std::cout<<"Scheduling: priority, shared observation, release and queue deadline passed\n";
}
