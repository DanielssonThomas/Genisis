#include "../../Source/Genisis/Decision/Scheduling.h"
#include "../../Source/Genisis/Storage/Replay.h"
#include <cassert>
#include <filesystem>
#include <iostream>

using namespace Clearing;

// Old tick records end with the fallback mask. A controlled walker with
// a pending sighting must still pause in these recordings.
static void previousReplay(Storm world,int schema){
    world.replayBeforeBays=schema<21;
    std::stringstream tape;
    tape<<std::setprecision(17)<<"ClearingReplay 5 "<<std::quoted(world.snapshot(schema))
        <<"\nS 0 "<<world.start<<' '<<world.end<<' '<<int(world.weather)<<' '<<world.intensity<<" 0 3 1 0";
    world.step();
    assert(world.people[1].pos.x==100.);
    tape<<"\nE "<<world.time<<' '<<world.start<<' '<<world.end<<' '<<int(world.weather)<<' '
        <<world.intensity<<' '<<world.phaseIndex<<" 3 "<<std::quoted(world.snapshot(schema))<<'\n';
    Storm copy;
    assert(Replay::play(tape,copy));
}

static void stalledWitness(){
    Storm world(731,false,2);
    world.settle();
    world.turns=0;
    world.leader=-1;
    world.beasts={{{107,0},Storm::Boar}};
    for(int i=0;i<2;++i){
        auto& p=world.people[i];
        p.pos={100.,double(i)};
        world.destination[i]={190.,double(i)};
        p.hunger=p.thirst=p.tired=.1;
        p.task=Walk;
        world.facing[i]=0;
        world.controlled[i]=true;
        world.observe(p);
        assert(world.boundary(i));
    }
    DecisionSchedule schedule;
    schedule.refresh(world,true);
    assert(!schedule.deferred(world,1));
    world.controlled[1]=false;
    schedule.refresh(world);
    assert(!schedule.deferred(world,1));
    world.controlled[1]=true;
    schedule.refresh(world);
    schedule.dispatched(0);
    world.waiting[0]=true;
    previousReplay(world,20);
    previousReplay(world,Storm::CurrentSchema);
    Storm::DeferredWitnesses deferred{};
    deferred[1]=schedule.deferred(world,1);
    assert(deferred[1]);
    Replay tape;
    const auto path=L"Intermediate/WitnessReplay.txt";
    tape.begin(path,world);
    tape.step(world,deferred);
    world.step(deferred);
    assert(!world.tactical() && world.time==1 && world.seesThreat(world.people[1],world.beasts.front()));
    assert(world.people[0].pos.x==100.);
    assert(world.people[1].pos.x>100.);
    bool written=tape.finish(world);
    assert(written);
    {
        std::ifstream input(path);
        Storm copy;
        assert(Replay::play(input,copy));
    }
    std::filesystem::remove(path);
    world.people[1].tired=.8;
    schedule.refresh(world);
    assert(!schedule.deferred(world,1) && world.boundary(1));
    world.people[1].tired=.9;
    schedule.refresh(world);
    assert(world.urgent(world.people[1]) && !schedule.deferred(world,1));
}

int main(){
    stalledWitness();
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
    std::cout<<"Scheduling: priority, witness movement, replay, release and queue deadline passed\n";
}
