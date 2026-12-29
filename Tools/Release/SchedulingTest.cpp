#include "../../Source/Genisis/Decision/Scheduling.h"
#include "../../Source/Genisis/Decision/Measurement.h"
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

// Council publishes waiting only when continuous play admits a tick.
// A controlled turn without that admission keeps the legacy frozen clock.
static void compareWait(Storm world,int rate,bool reserve){
    // One unresolved dispatch, no retries. The trace supplies tick opportunities
    // at a known rate, never a clock override or a live inference call.
    DecisionSchedule schedule;
    schedule.refresh(world);
    int actor=world.turnActor();
    assert(actor==0 && world.boundary(actor));
    schedule.turn.reserve(world);
    schedule.turn.limit=reserve?DecisionSchedule::Turn::CandidateLimit:0;
    schedule.dispatched(actor);
    world.waiting[actor]=true;
    int start=world.time;
    int calls=1;
    auto menu=world.menu(actor);
    auto work=world.people[2].work;
    constexpr int localDeadline=12;
    int frames=0;
    while(frames<rate*localDeadline && !schedule.turn.due(world) && schedule.turn.eligible(world)){
        if(reserve) world.step();
        else world.advanceWorld({},{}); // #29 pending work, no participant reservation.
        ++frames;
    }
    const double age=double(frames)/rate;
    const auto elapsed=world.time-start;
    const bool eligible=schedule.turn.eligible(world);
    const auto available=world.menu(actor);
    std::cout<<"stalled "<<(reserve?"local":"async")<<" rate="<<rate<<" age_s="<<age
        <<" world_s="<<elapsed<<" world_s_per_wall_s="<<elapsed/age<<" requests="<<calls
        <<" defender_x="<<world.people[0].pos.x<<" threat_x="<<world.beasts[0].pos.x
        <<" scout_x="<<world.people[1].pos.x<<" work_delta="<<world.people[2].work-work
        <<" eligible="<<eligible<<" choices="<<available.size()<<" same_menu="<<(menu==available)
        <<" due="<<schedule.turn.due(world)<<std::endl;
    assert(frames && elapsed==frames && calls==1);
    assert(world.people[1].pos.x>100. && world.people[2].work>work);
    if(reserve){
        assert(eligible && schedule.turn.due(world) && elapsed==8 && menu==available);
        assert(world.people[0].pos.x==100. && world.beasts[0].pos.x==101.);
    }
    if(world.turnActor()==actor){
        world.waiting[actor]=false;
        world.fallback[actor]=true;
        world.step();
        assert(world.turnActor()!=actor && world.time==start+elapsed);
        std::cout<<"rules="<<world.stance<<std::endl;
    }
}

static void stalledEncounter(){
    Storm world(731,false,3);
    world.settle();
    world.turns=0;
    world.leader=-1;
    for(int i=0;i<world.size();++i){
        auto& p=world.people[i];
        p.pos={100.,double(i)*20};
        p.hunger=p.thirst=p.tired=.1;
        p.task=Walk;
        world.destination[i]={190.,p.pos.y};
    }
    auto& builder=world.people[2];
    builder.task=Build;
    builder.site=builder.pos;
    builder.wood=6;
    assert(world.ready(builder));
    world.controlled[0]=true;
    world.beasts={{{101,0},Storm::Bear}};
    world.beginEncounter(0,0,-1);
    assert(world.turnActor()==0 && world.helper<0);
    auto strict=world;
    strict.step();
    assert(strict.time==world.time && strict.people[1].pos.x==100. && strict.people[2].work==builder.work);

    DecisionSchedule schedule;
    schedule.refresh(world);
    assert(schedule.priority(world,0)>schedule.priority(world,1));
    for(int rate:{1,5,25}){
        compareWait(world,rate,false);
        compareWait(world,rate,true);
    }
    world.waiting[0]=true;
    const auto start=world.time;
    const auto hunger=world.people[0].hunger;
    const auto work=builder.work;
    world.step();
    assert(world.time==start+1 && "a stalled encounter must allow one continuous world tick");
    assert(world.turnActor()==0 && world.stance.empty() && world.people[0].pos.x==100.);
    assert(world.people[0].hunger>hunger && world.beasts[0].pos.x==101.);
    assert(world.people[1].pos.x>100. && builder.work>work);
}

static void routeMeasurement(){
    Storm world(731,false,4);
    world.settle();
    world.turns=0;
    world.leader=-1;
    std::vector<bool> waiting{true,true,false,false};
    std::vector<double> queued{10,15,0,0};
    RouteMeasurement route;
    world.controlled[3]=true;
    world.people[3].task=Think;
    assert(world.boundary(3));
    route.sample(world,waiting,queued,12);
    route.boundary(world,3); // Warmup only.
    world.controlled[3]=false;
    route={};
    auto start=route.sample(world,waiting,queued,17.999);
    assert(std::abs(start.age-7.999)<1e-8 && start.eligible==3);
    auto between=route.sample(world,waiting,queued,18.02);
    assert(std::abs(between.age-8.02)<1e-8 && between.peak==between.age);
    route.beforeUpdate(waiting,queued,18.125);
    waiting[0]=false; // Completion or expiry before the next draw.
    auto next=route.sample(world,waiting,queued,18.25);
    assert(next.age==3.25 && next.peak==8.125);
    route.beforeUpdate(waiting,queued,18.5);
    waiting[1]=false;
    waiting[2]=true;
    queued[2]=18.5;
    auto arrival=route.sample(world,waiting,queued,18.75);
    assert(arrival.age==.25 && arrival.peak==3.5);
    route.beforeUpdate(waiting,queued,19);
    waiting[2]=false; // Cancellation.
    assert(route.sample(world,waiting,queued,19.5).peak==.5);
    auto idle=route.sample(world,waiting,queued,20);
    assert(!idle.age && !idle.peak);
    route={};
    assert(!route.sample(world,waiting,queued,21).eligible);
}

int main(){
    routeMeasurement();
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
    RouteMeasurement route;
    std::vector<bool> idle(4);
    std::vector<double> timestamps(4);
    world.controlled.fill(false);
    route.sample(world,idle,timestamps,0);
    world.controlled.fill(true);
    route.boundary(world,3);
    route.boundary(world,3);
    assert(route.sample(world,idle,timestamps,1).eligible==8);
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
    stalledEncounter();
    std::cout<<"Scheduling: priority, witness movement, replay, release and queue deadline passed\n";
}
