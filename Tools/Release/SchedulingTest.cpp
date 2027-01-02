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
    previousReplay(world,73);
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
    schedule.turn.limit=reserve?DecisionSchedule::Turn::CandidateLimit:0;
    int start=world.time;
    int calls=0;
    auto admit=[&]{
        schedule.refresh(world);
        for(int i=0;i<world.size();++i){
            if(!world.controlled[i] || !world.boundary(i) || !schedule.admit(world,i,world.waiting[i],world.fallback[i])) continue;
            assert(i==actor);
            schedule.dispatched(i);
            world.waiting[i]=true;
            ++calls;
        }
    };
    admit();
    auto menu=world.menu(actor);
    auto work=world.people[2].work;
    constexpr int localDeadline=12;
    int frames=0;
    while(frames<rate*localDeadline && !schedule.turn.due(world) && schedule.turn.eligible(world)){
        admit();
        if(reserve) world.step();
        else world.advanceWorld({},{}); // #29 pending work, no participant reservation.
        ++frames;
    }
    const double age=double(frames)/rate;
    const auto elapsed=world.time-start;
    const bool eligible=schedule.turn.eligible(world);
    const auto available=world.menu(actor);
    assert(frames && !world.beasts.empty());
    std::cout<<"stalled "<<(reserve?"local":"async")<<" rate="<<rate<<" modeled_age_s="<<age
        <<" world_s="<<elapsed<<" world_s_per_modeled_wall_s="<<elapsed/age<<" admissions="<<calls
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
        std::cout<<"rules="<<world.stance<<" resolve="<<world.beasts[0].resolve<<std::endl;
    }
}

static Storm pendingTurn(){
    Storm world(731,false,2);
    world.settle();
    world.turns=0;
    world.leader=-1;
    auto& defender=world.people[0];
    world.people[1].pos={100.,20};
    defender.pos={100.,0};
    defender.hunger=defender.thirst=defender.tired=.1;
    world.beasts={{{101,0},Storm::Bear}};
    world.beginEncounter(0,0,-1);
    world.controlled[0]=world.waiting[0]=true;
    return world;
}
static void verifyDefaultTurnTiming(){
    auto camp=pendingTurn();
    DecisionSchedule schedule;
    camp.waiting[0]=false;
    assert(schedule.admit(camp,0,false,false));
    assert(schedule.turn.limit==0);
    camp.waiting[0]=true;
    const auto start=camp.time;
    const auto prompt=camp.options(0);
    for(int tick=1;tick<=9;++tick){
        camp.step();
        assert(camp.time==start+tick && schedule.turn.start==start);
        assert(schedule.turn.eligible(camp) && !schedule.turn.due(camp));
        assert(!schedule.admit(camp,0,true,false));
    }
    assert(!schedule.queueExpired(camp,7.99) && schedule.queueExpired(camp,8.));
    camp.waiting[0]=false;
    assert(camp.commit(0,{"guard",0},prompt));
    assert(!schedule.turn.current(camp));
}

static void verifyTurnReservation(){
    auto world=pendingTurn();
    int actor=world.turnActor();
    DecisionSchedule::Turn request;
    request.reserve(world);
    const auto prompt=world.options(actor);
    const auto resistance=world.beasts[0].resolve;
    auto answer=[&](Storm& camp,Storm::Choice reply){
        return request.eligible(camp) && !request.due(camp) && camp.commit(actor,reply,prompt);
    };
    assert(!answer(world,{"drink",0}));
    assert(world.stance.empty() && world.beasts[0].resolve==resistance);
    for(int change=0;change<6;++change){
        auto stale=world;
        switch(change){
            case 0: stale.beasts[0].pos.x+=.25; break;
            case 1: stale.people[actor].pos.y+=.25; break;
            case 2: stale.people[actor].collapse=2; break;
            case 3: stale.people[actor].thirst=.99; break;
            case 4: stale.beasts[0].awayUntil=stale.time+10; break;
            case 5: stale.beasts[0].opponent=1; break;
        }
        auto before=stale.snapshot();
        assert(!answer(stale,{"strike",0}) && stale.snapshot()==before);
    }
    auto replaced=world;
    replaced.beasts[0].kind=Storm::Boar;
    assert(!request.eligible(replaced));
    auto missing=world;
    missing.beasts.clear();
    assert(!request.eligible(missing));
    auto restored=world;
    assert(restored.restore(restored.snapshot()));
    assert(restored.options(actor)==prompt);
    assert(restored.turnActor()==actor && !restored.waiting[actor]);
    assert(!answer(restored,{"strike",0}) && restored.stance.empty());
    restored.step(); // Rules resume an orphaned turn without a provider.
    assert(restored.turnActor()!=actor && restored.time==world.time);

    auto legacy=world;
    assert(legacy.restore(world.snapshot(14)) && legacy.turnActor()==actor);
    legacy.controlled[actor]=true;
    legacy.step();
    assert(legacy.time==world.time && legacy.stance.empty());

    world.beginEncounter(1,0,-1);
    assert(request.current(world) && world.combatant==actor && world.beasts[0].opponent==actor);
    assert(answer(world,{"guard",0}));
    assert(!answer(world,{"strike",0}) && world.stance=="guard");
    world.step();
    assert(world.turnRound==2 && !request.current(world));
    auto remaining=world.beasts[0].resolve;
    assert(remaining<resistance && !answer(world,{"strike",0}) && world.beasts[0].resolve==remaining);
}

static void replayTurn(bool useRules){
    auto world=pendingTurn();
    Replay tape;
    const auto path=L"Intermediate/EncounterWaitReplay.txt";
    tape.begin(path,world);
    int actor=world.turnActor();
    for(int i=0;i<3;++i){
        tape.step(world);
        world.step();
    }
    world.waiting[actor]=false;
    world.fallback[actor]=useRules;
    if(!useRules){
        Storm::Choice action{"guard",0};
        world.observe(world.people[actor]);
        assert(world.commit(actor,action,world.options(actor)));
        world.recordReflection(actor,action.action,"");
        tape.validated(world,actor,action,"guard");
        world.decision(actor,"Local","guard");
    }
    tape.step(world);
    world.step();
    if(useRules) assert(!world.stance.empty());
    else assert(world.turnRound==2);
    if(useRules){
        world.fallback[actor]=false;
        tape.step(world);
        world.step();
    }
    assert(tape.finish(world));
    {
        std::ifstream input(path);
        Storm copy;
        assert(Replay::play(input,copy));
        assert(copy.snapshot()==world.snapshot());
    }
    std::filesystem::remove(path);
}

static void verifySight(){
    auto camp=pendingTurn();
    camp.interruptEncounter();
    camp.beasts[0].kind=Storm::Boar;
    camp.beasts[0].pos={102.5,0};
    camp.fireside=true;
    camp.facing[0]=0;
    camp.beginEncounter(0,0,-1);
    DecisionSchedule::Turn request;
    request.reserve(camp);
    assert(request.eligible(camp));
    camp.facing[0]=3.141592653589793;
    assert(!request.eligible(camp));
    camp.step();
    assert(!camp.tactical() && camp.combatant<0 && camp.adversary<0 && camp.beasts[0].opponent<0);
}

static void verifySupportTurn(){
    auto world=pendingTurn();
    world.people[1].pos={101.,1};
    world.controlled[1]=true;
    world.people[1].hunger=world.people[1].thirst=world.people[1].tired=.1;
    world.interruptEncounter();
    world.beginEncounter(0,0,-1);
    assert(world.helper==1);
    DecisionSchedule::Turn request;
    request.reserve(world);
    auto interrupted=world;
    interrupted.people[0].collapse=2;
    interrupted.people[0].task=Rest;
    interrupted.step();
    assert(!interrupted.tactical() && interrupted.combatant<0 && !request.current(interrupted));
    auto unavailable=world;
    unavailable.people[1].collapse=2;
    assert(!request.eligible(unavailable));
    auto initial=world.options(0);
    world.step();
    assert(request.eligible(world) && world.people[1].pos.y==1.);
    assert(world.commit(0,{"guard",0},initial) && !request.current(world));
    assert(world.turnActor()==1 && !world.commit(0,{"strike",0},initial));
    auto assist=world.options(1);
    request.reserve(world);
    assert(request.eligible(world) && !world.commit(1,{"strike",0},assist));
    assert(world.commit(1,{"stand-clear",0},assist) && !request.current(world));
    world.step();
    assert(world.turnRound==2 && world.assistance.empty() && world.beasts[0].resolve==5);
    assert(!world.commit(1,{"stand-clear",0},assist));
}

static void idleBystanders(){
    Storm world(731,false,6);
    world.settle();
    world.turns=0;
    world.leader=-1;
    for(int i=0;i<world.size();++i){
        auto& p=world.people[i];
        p.pos={100.,double(i)*20};
        p.hunger=p.thirst=.1;
        p.tired=.4;
        p.task=Think;
    }
    auto& scout=world.people[1];
    scout.task=Walk;
    world.destination[1]={190.,scout.pos.y};
    auto& builder=world.people[2];
    builder.task=Build;
    builder.site=builder.pos;
    builder.wood=6;
    assert(world.ready(builder));
    auto& idle=world.people[3];
    world.controlled[0]=world.controlled[3]=world.controlled[4]=true;
    world.people[4].tired=.9;
    assert(world.boundary(3) && world.urgent(world.people[4]) && !world.controlled[5]);
    world.beasts={{{101,0},Storm::Bear}};
    world.beginEncounter(0,0,-1);
    world.waiting[0]=true;
    assert(world.turnActor()==0 && world.helper<0 && !world.boundary(3));
    const auto start=world.time;
    const auto work=builder.work;
    world.step();
    std::cout<<"pending defender turn: controlled bystander task="<<int(idle.task)
        <<" reason="<<idle.reason<<" expected Think="<<int(Think)<<std::endl;
    assert(world.time==start+1 && world.turnActor()==0 && world.waiting[0]);
    assert(scout.pos.x>100. && builder.work>work);
    assert(world.people[4].task==Rest && world.people[5].task!=Think);
    assert(idle.task==Think && !world.waiting[3] && !world.fallback[3]);
    world.waiting[0]=false;
    world.interruptEncounter();
    assert(world.boundary(3));
    assert(world.commit(3,{"rest",0},world.options(3)) && idle.task==Rest);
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

// A new threat can overtake an existing routine wait during one of the
// five perception cohorts. Refresh must never observe the other cohorts.
static void betweenSteps(){
    Storm world(731,false,3);
    world.settle();
    world.turns=0;
    world.leader=-1;
    world.beasts.clear();
    for(int i=0;i<world.size();++i){
        auto& p=world.people[i];
        p.seen=false;
        p.pos={100.,double(i)};
        p.thirst=p.hunger=p.tired=.1;
        p.task=i?Walk:Think;
        world.destination[i]={190.,double(i)};
        world.facing[i]=0;
        world.controlled[i]=true;
        world.observe(p);
    }
    DecisionSchedule schedule;
    std::vector<bool> waiting{true,false,false};
    std::vector<double> queued{10,0,0};
    RouteMeasurement route;
    assert(route.sample(world,waiting,queued,11).eligible==1);
    assert(!world.boundary(1) && !world.boundary(2));
    world.beasts={{{107,1},Storm::Boar}};
    for(int phase=0;phase<5;++phase){
        world.sense();
        auto snapshot=world.snapshot();
        schedule.refresh(world);
        assert(world.phaseIndex==phase+1 && world.snapshot()==snapshot);
        assert(world.boundary(1)==(phase>=1));
        assert(world.boundary(2)==(phase>=2));
        if(phase>=1) assert(schedule.priority(world,1)>schedule.priority(world,0));
        if(phase>=2) assert(schedule.deferred(world,2));
        auto sample=route.sample(world,waiting,queued,11+.2*phase);
        assert(sample.eligible==1 && std::abs(sample.age-(1+.2*phase))<1e-8);
    }
    assert(!world.time && !world.modelDecisions);
}

// A three-camp checkpoint after the final call of the day. There are no
// provider futures in a save. The charge must survive even without a reply.
static void savedAllowance(){
    Storm world(731,false,9,Forest,false,Storm::CampTerrain);
    world.settle(3);
    const auto legacy=world.snapshot(59);
    assert(!legacy.empty());
    Storm loaded;
    assert(loaded.restore(legacy));
    auto limited=legacy;
    limited.replace(std::string("Genisis 2 ").size(),2,"60");
    limited.insert(limited.rfind(" EndOfCamp"),"3 0 2 3 1 4 1 2 1 6 ");
    assert(loaded.restore(limited) && "the final daily dispatch and urgent tie order must survive reload");
    // Schema 61 adds regional records only to continental worlds. This
    // generation-three save still has the exact allowance payload from 60.
    auto regional=limited;
    regional.replace(std::string("Genisis 2 ").size(),2,"61");
    const auto current=loaded.snapshot();
    Storm resumed;
    assert(loaded.snapshot(73).starts_with("Genisis 2 73 0 0 "));
    assert(loaded.snapshot(78).starts_with("Genisis 2 78 0 0 "));
    assert(loaded.snapshot(79).starts_with("Genisis 2 79 0 0 "));
    assert(current.starts_with("Genisis 2 80 0 0 ") && resumed.restore(current) && resumed.snapshot()==current);
    auto unchanged=[&](){
        return loaded.snapshot()==current && loaded.snapshot(61)==regional &&
            loaded.snapshot(60)==limited && loaded.snapshot(59)==legacy;
    };
    assert(unchanged());
    auto overspent=limited;
    overspent.replace(overspent.rfind("3 0 2 3 1 4 1 2 1 6 "),1,"2");
    assert(!loaded.restore(overspent) && unchanged());
    auto& quota=loaded.allowance;
    assert(quota.spent(loaded.time)==3 && quota.exhausted(loaded.time) && quota.last==2);
    assert(!loaded.accountRequest(1,true) && unchanged());
    loaded.time=719;
    assert(quota.exhausted(loaded.time));
    loaded.time=720;
    assert(!quota.exhausted(loaded.time) && !quota.spent(loaded.time));
    assert(loaded.accountRequest(2,true));
    auto recorded=loaded.snapshot();
    assert(!recorded.empty() && world.restore(recorded));
    assert(world.allowance.spent(world.time)==1 && world.allowance.last==2);
    assert(world.accountRequest(2,true) && world.accountRequest(2,true));
    assert(!world.accountRequest(2,true) && world.accountRequest(2,false));
    assert(world.allowance.on(world.time,world.campOf(2)).deferred==1);
    assert(!world.allowance.on(719,world.campOf(2)).calls);
    const auto path=L"Intermediate/AllowanceReplay.txt";
    Replay tape;
    tape.begin(path,loaded);
    for(bool sent:{true,true,false}){
        tape.request(loaded,0,sent);
        assert(loaded.accountRequest(0,sent));
    }
    for(int tick=0;tick<12;tick++){
        tape.step(loaded);
        loaded.step();
    }
    assert(tape.finish(loaded));
    std::ifstream input(path);
    Storm played;
    assert(Replay::play(input,played) && played.snapshot()==loaded.snapshot());
    input.close();
    std::filesystem::remove(path);
}

int main(){
    savedAllowance();
    routeMeasurement();
    stalledWitness();
    betweenSteps();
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
    idleBystanders();
    verifyDefaultTurnTiming();
    verifyTurnReservation();
    verifySupportTurn();
    verifySight();
    replayTurn(false);
    replayTurn(true);
    std::cout<<"Scheduling: priority, witness movement, replay, release and queue deadline passed\n";
}
