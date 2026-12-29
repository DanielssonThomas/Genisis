#include "../Source/Genisis/Households/GestationReview.h"
#include "../Source/Genisis/Storage/Replay.h"
#include <cassert>
#include <iostream>

using namespace Clearing;

static Storm isolated(){
    Storm world(731,false,1);
    world.settle();
    world.turns=0;
    world.beasts.clear();
    world.controlled.fill(true);
    world.people[0].task=Think;
    world.people[0].thirst=1.2;
    return world;
}

static void tasksAndHistory(){
    Storm world(731,false,4);
    world.settle();
    world.turns=0;
    world.beasts.clear();
    auto& p=world.people[0];
    p.task=Think;
    p.pos=world.trees[0].pos;
    world.observe(p);
    int source=world.nearestWood(0);
    assert(world.reserveWood(0,source));
    p.task=Gather;
    world.inbox[1]={0,world.time+20,{"invite",2}};
    world.rebuildRecipients();
    world.controlled[0]=world.waiting[0]=true;
    world.leader=0;
    world.workPlan[0]=1;
    auto id=p.id;
    world.die(0,Person::Dehydration);
    assert(!world.controlled[0] && !world.waiting[0] && !world.recipients[0]);
    assert(world.trees[source].owner<0 && world.inbox[1].sender<0 && world.leader<0);
    assert(!world.options(0).size() && !world.commit(0,{"drink"},""));
    assert(!world.canWork(0,Gather) && !world.reserveWood(0,source));
    assert(!world.assignmentFor(0) && !world.scheduled(0) && !world.workPlan[0]);
    assert(world.restore(world.snapshot()) && world.people[0].id==id);
    assert(world.people[0].deathCause==Person::Dehydration && !world.member(0));
    auto invalid=world;
    invalid.people[0].departed=false;
    assert(!world.restore(invalid.snapshot()));
    assert(world.join()==4 && world.people[4].id==5 && !world.member(0));
    assert(world.leave(1) && !world.people[1].deathCause && !world.publicRoster());
}

static void competingNeeds(){
    Storm world(52,false,2);
    world.settle();
    auto& first=world.people[0];
    auto& other=world.people[1];
    other.pos=first.pos=world.resources[0];
    first.task=other.task=Drink;
    first.water=other.water=0;
    first.thirst=.55;
    other.thirst=1.14;
    world.spring.units=1;
    world.drinkAtSource(0);
    assert(world.spring.units==1 && first.thirst==.55);
    world.drinkAtSource(1);
    assert(!world.spring.units && !other.thirst);
    // Compare both supply orders when the next crossing is hazardous.
    first.task=Sleep;
    first.known.set(0);
    first.known.set(1);
    first.hunger=.93;
    first.thirst=.8;
    first.pos=world.resources[1];
    assert(world.survivalTrip(first)==Eat);
}

static void lastServing(){
    for(auto task:{Drink,Eat}) for(int urgent:{0,1}){
        Storm world(52,false,2);
        world.settle();
        world.beasts.clear();
        world.turns=0;
        auto source=world.resources[task==Drink?0:1];
        world.spring.units=world.harvest[Berries].units=1;
        for(int i=0;i<2;++i){
            auto& p=world.people[i];
            p.pos={source.x+(i?1.:-1.),source.y};
            p.task=task;
            p.water=p.provisions=0;
            p.thirst=p.hunger=.1;
            (task==Drink?p.thirst:p.hunger)=i==urgent?1.14:.55;
        }
        auto need=[task](const Person& p){return task==Drink?p.thirst:p.hunger;};
        // Direct walkers must reach the point before they join the queue.
        auto direct=world;
        direct.fireside=false;
        direct.people[0].pos=source;
        direct.step();
        assert(!need(direct.people[0]) && need(direct.people[1])>.5);
        auto historic=world;
        historic.replayBeforeMortality=true;
        historic.step();
        assert(!need(historic.people[0]) && need(historic.people[1])>.5);
        world.step();
        assert(!need(world.people[urgent]) && need(world.people[1-urgent])>.5);
    }
}

static void household(){
    Storm world;
    assert(Households::careOpening(world));
    world.controlled.fill(true);
    world.people[2].consent=false;
    world.people[0].thirst=1.2;
    for(int tick=0;tick<36;++tick) world.step();
    assert(world.people[0].rescue==1);
    Storm copy;
    assert(copy.restore(world.snapshot()));
    auto rescued=copy;
    auto& helper=rescued.people[2];
    rescued.controlled[2]=true;
    helper.consent=true;
    helper.skills[Bucket]=true;
    helper.water=1;
    helper.drinks.add(Inventory::WaterSource::Protected);
    assert(rescued.mayOfferCare(2,0));
    rescued.startCare(2,0);
    rescued.step();
    rescued.step();
    assert(!helper.water && rescued.member(0) && !rescued.people[0].collapse);
    copy.controlled.fill(true);
    copy.step();
    world.step();
    assert(!copy.member(0) && copy.grieving(2) && copy.people[2].mourns==1);
    assert(copy.snapshot()==world.snapshot() && copy.restore(world.snapshot()));
    assert(copy.people[2].reason.starts_with("Mourning") && !copy.people[2].pauseDue);
    assert(copy.people[0].guest<0 && copy.people[1].bed<0 && !copy.household(2));
}

static void rescueMeal(){
    Storm world;
    assert(Households::careOpening(world));
    world.controlled.fill(true);
    auto& patient=world.people[0];
    auto& helper=world.people[2];
    patient.sticks=3;
    patient.fibre=2;
    patient.hunger=1.2;
    helper.consent=false;
    for(int tick=0;tick<36;++tick) world.step();
    assert(patient.rescue==1 && !patient.canStoreFood() && !patient.provisions);
    helper.consent=true;
    assert(helper.provisions==1 && !world.canContribute(2,0,Storm::Good::Food));
    Storm restored;
    assert(restored.restore(world.snapshot()) && restored.snapshot()==world.snapshot());
    restored.controlled.fill(true);
    auto refused=world;
    refused.people[2].consent=false;
    refused.step();
    assert(!refused.member(0) && refused.people[2].provisions==1);
    auto hungry=world;
    hungry.people[2].hunger=.4;
    hungry.startCare(2,0);
    hungry.step();
    assert(!hungry.member(0) && hungry.people[2].provisions==1);
    auto offered=world;
    assert(offered.offerStock(helper.id,{patient.id},Storm::Good::Food,1));
    offered.startCare(2,0);
    offered.step();
    assert(!offered.member(0) && offered.people[2].carriedStock(Storm::Good::Food)==1);
    auto spoiled=world;
    spoiled.people[2].foodExpiry=world.time+1;
    spoiled.startCare(2,0);
    spoiled.step();
    assert(!spoiled.member(0) && !spoiled.people[0].supplies.eaten);
    assert(world.mayOfferCare(2,0));
    world.startCare(2,0);
    world.step();
    restored.startCare(2,0);
    restored.step();
    assert(restored.snapshot()==world.snapshot() && !restored.modelDecisions);
    assert(world.member(0) && !patient.hunger);
    assert(patient.supplies.eaten==1 && !helper.provisions && !patient.provisions);
    assert(patient.sticks==3 && patient.fibre==2);
    world.step();
    assert(!patient.collapse && !patient.rescue);
}

static void dependentMeal(){
    Storm s;
    assert(Households::careOpening(s));
    int child=s.admitDependent(0,2);
    assert(child==4);
    auto& p=s.people[child];
    p.hunger=.6;
    p.sticks=3;
    p.fibre=2;
    s.people[2].pos={p.pos.x+.5,p.pos.y};
    s.people[1].consent=s.people[3].consent=false;
    assert(!p.canStoreFood() && !s.people[0].provisions);
    auto historic=s;
    historic.replayBeforeMortality=true;
    historic.step();
    assert(historic.people[child].carer==1 && historic.people[child].hunger>.5);
    s.step();
    assert(p.carer==3 && !p.hunger && p.supplies.eaten==1 && !s.people[2].provisions);
}

static void dependents(){
    Storm s;
    assert(Households::careOpening(s));
    int child=s.admitDependent(0,2);
    assert(child==4);
    for(int j=0;j<4;++j) s.people[j].consent=j==0;
    s.step();
    assert(s.people[child].carer==1);
    auto& survivor=s.people[2];
    survivor.pos={75,75};
    s.people[1].pos=survivor.pos;
    s.people[3].pos=s.people[0].pos;
    s.die(0,Person::Starvation);
    auto& childState=s.people[child];
    assert(childState.parents[0]==1 && !childState.carer && s.support(child).needsCare);
    assert(!s.grieving(2) && !survivor.losses.contains(0));
    assert(s.grieving(child) && !s.grieving(3) && s.people[3].losses.contains(0));
    Storm loaded;
    assert(loaded.restore(s.snapshot()));
    assert(loaded.people[child].parents[0]==1 && !loaded.people[child].carer);
    auto& witness=loaded.people[3];
    witness.pos=loaded.people[2].pos;
    loaded.shareLosses(0);
    assert(loaded.grieving(2));
    loaded.controlled.fill(true);
    loaded.people[2].consent=true;
    loaded.people[2].pauseDue=false;
    loaded.people[2].task=Think;
    loaded.people[2].pos=loaded.people[child].pos;
    loaded.step();
    assert(loaded.support(child).caregiver==3);
    assert(loaded.people[child].parents[0]==1);
    int next=loaded.join();
    assert(next==5 && loaded.people[next].id==6 && !loaded.member(0));
}

static void family(){
    Storm s;
    assert(Households::familyOpening(s) && s.tryFamily(0,2,true,true,0,0));
    auto branch=s;
    branch.die(2,Person::Dehydration);
    assert(branch.reservations()==1 && branch.people[0].gestation.helper!=3);
    assert(branch.restore(branch.snapshot()));
    s.time+=3*Storm::gestationStageSeconds;
    s.reviewFamilies();
    assert(s.people[0].gestation.pending);
    s.die(0,Person::Dehydration);
    assert(!s.reservations() && s.people[0].gestation.lost && s.size()==4);
    assert(s.restore(s.snapshot()));
}

static void ageRisk(){
    assert(!Storm::annualRisk(64) && Storm::annualRisk(65)==100 && Storm::annualRisk(70)==200);
    assert(Storm::annualRisk(97)==8000 && Storm::annualRisk(200000)==8000);
    auto s=isolated();
    s.people[0].thirst=.1;
    s.time=65*Storm::yearSeconds+s.people[0].bornAt-1;
    auto old=s.snapshot(36);
    Storm loaded;
    assert(loaded.restore(old) && loaded.snapshot(36)==old && !loaded.people[0].deathCause);
    ++s.time;
    bool survived=false,died=false;
    for(unsigned key=0;key<3000 && !(survived && died);++key){
        s.seed=key;
        if(!s.naturalDeath(0)){survived=true;continue;}
        died=true;
        --s.time;
        assert(loaded.restore(s.snapshot()));
        loaded.step();
        assert(loaded.people[0].deathCause==Person::OldAge && !loaded.member(0));
        s.step();
        assert(s.snapshot()==loaded.snapshot());
    }
    assert(survived && died);
}

static void recovery(){
    auto s=isolated();
    auto& p=s.people[0];
    p.thirst=.1;
    p.tired=1;
    s.step();
    for(int i=0;i<18;++i) s.step();
    assert(s.member(0) && !p.collapse);
    s.injureParticipant(0);
    for(int tick=0;tick<18;++tick) s.step();
    assert(s.member(0) && !p.collapse && p.injury==12);
    s.injureParticipant(0);
    assert(s.criticalCondition(0)==Person::Trauma);
    auto treated=s;
    treated.people[0].dressed=true;
    for(int i=0;i<36;++i){
        s.step();
        treated.step();
    }
    assert(s.people[0].deathCause==Person::Trauma && treated.member(0));
}

static void offline(){
    Storm s;
    assert(Households::careOpening(s));
    s.controlled.fill(true);
    s.people[2].consent=false;
    s.people[0].thirst=1.2;
    Replay tape;
    auto path=L"Intermediate/Grief.tape";
    tape.begin(path,s);
    for(int i=0;i<36;++i){
        tape.step(s);
        s.step();
    }
    assert(s.people[0].rescue==1);
    Storm copy;
    assert(copy.restore(s.snapshot()));
    copy.controlled.fill(true);
    tape.step(s);
    s.step();
    copy.step();
    assert(!s.member(0) && s.grieving(2) && s.snapshot()==copy.snapshot());
    assert(tape.finish(s));
    std::ifstream input(path);
    Storm replayed;
    assert(Replay::play(input,replayed) && replayed.snapshot()==s.snapshot());
    auto last=isolated();
    last.controlled.fill(false);
    last.people[0].thirst=.1;
    last.people[0].hunger=1.2;
    for(int i=0;i<37;++i) last.step();
    assert(!last.population() && copy.restore(last.snapshot()) && last.snapshot()==copy.snapshot());
}

int main(){
    tasksAndHistory();
    competingNeeds();
    household();
    dependents();
    family();
    ageRisk();
    recovery();
    offline();
    lastServing();
    rescueMeal();
    dependentMeal();
    auto camp=isolated();
    camp.step();
    assert(camp.people[0].collapse==18);
    for(int second=1;second<=35;++second){
        camp.step();
        assert(camp.member(0));
    }
    auto rescued=camp;
    rescued.people[0].thirst=.2;
    rescued.step();
    assert(rescued.member(0) && !rescued.people[0].collapse);
    camp.step();
    if(camp.member(0)){
        std::cerr<<"Untreated critical thirst after 18 + 18 seconds left the last resident alive\n";
        return 1;
    }
    Storm restored;
    assert(restored.restore(camp.snapshot()) && !restored.population());
    assert(!restored.boundary(0) && !restored.canWork(0,Build));
    assert(restored.people[0].id==1);
    auto before=restored.people[0].thirst;
    restored.step();
    assert(restored.people[0].thirst==before);
    std::cout<<"Mortality and grief passed\n";
}
