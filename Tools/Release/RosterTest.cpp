#include "../../Source/Genisis/Decision/Scheduling.h"
#include "../../Source/Genisis/Storage/Replay.h"
#include <cassert>
#include <fstream>
#include <iostream>

using namespace Clearing;

static void publicAdmission(){
    Storm fixture(731,false,PublicPopulation);
    fixture.settle();
    fixture.turns=0;
    assert(fixture.size()==30 && fixture.population()==30 && fixture.publicRoster());
    const auto saved=fixture.snapshot();
    Storm active;
    assert(active.restore(saved) && active.snapshot()==saved);

    // Build an actual oversized checkpoint. A constructor request would clamp to 30.
    assert(fixture.join()==PublicPopulation && fixture.population()==31);
    assert(!fixture.publicRoster());
    const auto oversized=fixture.snapshot();
    Storm internal;
    assert(internal.restoreRoster(oversized) && internal.snapshot()==oversized);
    assert(!active.restore(oversized) && active.snapshot()==saved);
    Storm reopened;
    assert(reopened.restore(saved) && reopened.snapshot()==saved);
    active.step();
    reopened.step();
    assert(active.snapshot()==reopened.snapshot());
}

static void departureDuringRecovery(){
    Storm camp(473,false,3);
    camp.people[0].tired=1;
    assert(camp.emergency(0));
    int remaining=camp.people[0].collapse;
    Storm resumed;
    assert(remaining>0 && resumed.restoreRoster(camp.snapshot()));
    assert(camp.leave(0));
    auto saved=camp.snapshot();
    assert(resumed.restoreRoster(saved) && resumed.snapshot()==saved);
    assert(!resumed.member(0) && resumed.people[0].task==Rest && resumed.people[0].collapse==remaining);
}

static void history(){
    Storm camp(473,false,3);
    int care=camp.promise(0,1,Gift);
    camp.agreements.back().outcome=1;
    camp.controlled.fill(true);
    assert(camp.formHousehold(0,1));
    int home=camp.household(1)->id;
    camp.people[1].guest=0;
    camp.people[0].bed=1;
    camp.inbox[2]={1,20,{"invite",3}};
    camp.inbox[1]={0,20,{"invite",2}};
    camp.rebuildIndices();
    camp.leader=1;
    camp.workPlan[1]=2;
    camp.ballots[2]=camp.size()+1;
    camp.usage.add(0,1,14,false,0);
    assert(camp.leave(1));
    assert(!camp.household(0) && camp.people[0].bed<0 && camp.leader<0);
    assert(camp.fact(home)->care==care && camp.fact(home)->to==1);
    assert(!camp.recipients[0] && camp.inbox[2].sender<0);
    camp.ballots[2]=camp.size()*2+1;
    auto good=camp.snapshot();
    camp.ballots[2]=2;
    Storm bad;
    assert(!bad.restoreRoster(camp.snapshot()));
    assert(camp.restoreRoster(good));
    int fresh=camp.join();
    assert(fresh==3 && !camp.member(1) && camp.population()==3);
    assert(camp.ballots[2]==2*camp.size()+1 && camp.workPlan[fresh]==0);
    assert(camp.usage.bySettler[1]==14 && !camp.usage.bySettler[fresh]);
    assert(camp.workerIndex(1)==0 && camp.workerIndex(2)<0);
    camp.controlled[fresh]=true;
    camp.promise(0,fresh,Gift);
    camp.agreements.back().outcome=1;
    assert(camp.formHousehold(0,fresh));
    auto saved=camp.snapshot();
    Storm loaded;
    assert(!loaded.restore(saved) && loaded.restoreRoster(saved));
    assert(loaded.household(0)->to==fresh && loaded.fact(home)->to==1);
    assert(!loaded.household(1) && loaded.household(fresh)==loaded.household(0));
    assert(loaded.join()==4 && loaded.people.back().id==5);
}

static void witnessTape(Storm& camp){
    constexpr auto path=L"Intermediate/RosterWitness.tape";
    Replay tape;
    tape.begin(path,camp);
    assert(tape.out.good());
    camp.controlled.fill(false);
    camp.controlled[32]=true;
    camp.waiting[29]=true;
    camp.fallback[31]=true;
    Storm::DeferredWitnesses deferred;
    deferred[32]=true;
    tape.step(camp,deferred);
    camp.step(deferred);
    assert(tape.finish(camp));
    Storm resumed;
    std::ifstream input(path,std::ios::binary);
    const auto original=resumed.snapshot();
    assert(!Replay::play(input,resumed) && resumed.snapshot()==original);
    input.clear();
    input.seekg(0);
    assert(Replay::play(input,resumed,true));
    assert(resumed.controlled[32] && !resumed.controlled[0]);
    assert(resumed.waiting[29] && !resumed.waiting[32] && resumed.fallback[31]);
    assert(resumed.snapshot()==camp.snapshot());
}

int main(){
    publicAdmission();
    departureDuringRecovery();
    history();
    ActorSet audience;
    for(int actor:{-1,0,29,30,31,32,63,64,127,128}) audience.add(actor);
    for(int k=0;k<129;++k)
        assert(audience.contains(k)==(k==0 || k==29 || k==30 || k==31 || k==32 || k==63 || k==64 || k==127 || k==128));
    for(int actor:{-1,0,29,30,31,32,63,64,127,128}) audience.remove(actor);
    assert(!audience);
    Storm world(731,false,31);
    assert(world.size()==30);
    world.settle();
    world.turns=0;
    for(int i=30;i<=32;++i) assert(world.join()==i);
    assert(world.size()==33);
    assert(!world.publicRoster() && world.snapshot(23).empty());
    world.ballots[30]=world.size()*2+31;
    world.workPlan[30]=2;
    world.workPlan[32]=4;
    assert(world.workPlan[0]==0 && world.ballots[30]==97);
    assert(world.workPlan[30]==2 && world.workPlan[32]==4);
    world.usage.add(0,32,31,false,0);
    world.usage.add(0,0,2,false,0);
    assert(world.usage.bySettler[0]==2 && world.usage.bySettler[32]==31);
    for(int i:{0,29,30,31,32}){
        auto& p=world.people[i];
        p.task=Think;
        p.hunger=p.thirst=p.tired=.1;
        world.controlled[i]=true;
        assert(world.commit(i,{"look",i%8},world.options(i)));
        world.decision(i,"Local",p.name);
        assert(world.publicReason[i]==p.name);
        p.job={};
    }
    assert(world.publicReason[0]==world.people[0].name);
    world.subject=2;
    world.guideNode=0;
    ActorSet passengers;
    passengers.add(29);
    passengers.add(32);
    world.startTrip(30,passengers);
    assert(world.trips[30].guide==30 && world.trips[29].guide==30 && world.trips[32].guide==30);
    assert(world.trips[31].guide==-1 && world.trips[0].guide==-1);
    world.inbox[32]={31,20,{"invite",33}};
    world.rebuildIndices();
    assert(world.recipients[31].contains(32) && !world.recipients[31].contains(0));
    world.people[0].ties[30].trust=.4;
    world.logEvent(0,Storm::Cooperation,"remembered guide",30);
    world.transcript.push_back({0,1,30,0,0,"say","Water",passengers});
    world.session=1;
    assert(world.evidenceFor(32,30)==1 && !world.evidenceFor(0,30));
    auto oldVoice=world.people[30].voiceId;
    auto oldGoal=world.people[30].pos;
    assert(world.leave(30));
    assert(!world.leave(30) && !world.boundary(30) && world.workerIndex(31)<0);
    assert(world.trips[29].guide<0 && world.trips[32].guide<0);
    int newcomer=world.join();
    assert(newcomer==33 && world.people[newcomer].id==34);
    assert(world.people[newcomer].voiceId!=oldVoice && world.workerIndex(34)==newcomer);
    assert(world.people[0].ties[30].trust==.4 && world.people[0].ties[newcomer].trust==0);
    assert(world.inbox[newcomer].sender<0 && world.inbox[32].sender==31);
    assert(!world.controlled[newcomer] && world.publicReason[newcomer].empty());
    assert(world.transcript.back().actor==30 && !world.evidenceFor(newcomer,30));
    assert(!world.canOffer(0,30,"invite") && !world.canOffer(30,0,"invite"));
    auto saved=world.snapshot();
    Storm copy;
    assert(!copy.restore(saved));
    assert(copy.restoreRoster(saved) && copy.snapshot()==saved);
    assert(!copy.member(30) && copy.member(newcomer));
    assert(copy.people[30].voiceId==oldVoice && copy.transcript.back().actor==30);
    assert(copy.evidenceFor(32,30)==1 && !copy.evidenceFor(0,30));
    assert(copy.usage.bySettler[32]==31 && copy.workPlan[32]==4);
    assert(copy.recipients[31].contains(32) && !copy.recipients[31].contains(0));
    witnessTape(copy);
    for(int i=0;i<80;i++) copy.step();
    assert(copy.people[30].pos.distance(oldGoal)==0 && !copy.boundary(30));
    std::cout<<"Roster: trips, decisions, departure, history and reload passed\n";
}
