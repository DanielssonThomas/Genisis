#include "../Source/Genisis/Construction/ExtensionReview.h"
#include "../Source/Genisis/Storage/Replay.h"
#include <cassert>
#include <cstdio>

using namespace Clearing;

static constexpr int year=12*720;
static constexpr int noon=360;

static Storm opening(){
    Storm world(731,false,4);
    world.settle();
    world.turns=0;
    world.beasts.clear();
    world.controlled.fill(true);
    world.time=noon;
    for(auto& p:world.people){
        p.pos={};
        p.task=Think;
        p.hunger=p.thirst=p.tired=0;
        p.consent=false;
    }
    return world;
}

static void founders(){
    Storm camp(731,false,8);
    Storm repeat(731,false,8);
    bool differentBirthday=false;
    for(int i=0;i<camp.size();++i){
        auto age=camp.ageSeconds(i);
        assert(age>=18*year && age<46*year);
        assert(age==repeat.ageSeconds(i));
        if(age%year!=camp.ageSeconds(0)%year) differentBirthday=true;
    }
    assert(differentBirthday);
}

static bool offersStone(const Storm& world,int i){
    for(auto& choice:world.menu(i)) if(choice.action=="stone") return true;
    return false;
}

static void birthdays(Storm& world){
    const int first=world.admitDependent(0,1);
    assert(first==4 && world.ageSeconds(first)==0);
    world.time+=9360;
    const int second=world.admitDependent(0,1);
    assert(second==5 && world.ageSeconds(second)==0 && world.ageSeconds(first)==9360);
    Storm loaded;
    assert(loaded.restore(world.snapshot()));
    assert(loaded.ageSeconds(first)==9360 && loaded.ageSeconds(second)==0);
    assert(loaded.people[first].bornAt==noon && loaded.people[second].bornAt==noon+9360);
    for(auto& p:loaded.people) p.consent=true;
    loaded.people[first].known[2]=true;
    loaded.people[first].tool=true;
    for(int birthday:{6,13,18}){
        // Jump the quiet years only. Cross each boundary via the ordinary clock.
        loaded.time=noon+birthday*year-1;
        assert(loaded.ageSeconds(first)==birthday*year-1);
        assert(!loaded.canWork(first,Carry) && !offersStone(loaded,first));
        assert(loaded.canWork(first,Study,0)==(birthday>6));
        assert(loaded.canWork(first,Deliver,0)==(birthday>13));
        auto paused=loaded.snapshot();
        Storm resumed;
        assert(resumed.restore(paused));
        assert(resumed.ageSeconds(first)==birthday*year-1);
        resumed.controlled.fill(true);
        resumed.step();
        assert(resumed.ageSeconds(first)==birthday*year);
        assert(resumed.ageSeconds(second)==birthday*year-9360);
        assert(resumed.canWork(first,Study,0));
        assert(resumed.canWork(first,Deliver,0)==(birthday>=13));
        assert(resumed.canWork(first,Carry)==(birthday==18));
        assert(!resumed.canWork(second,Carry));
        assert(offersStone(resumed,first)==(birthday==18));
        if(birthday<18) assert(!resumed.commit(first,{"stone",2},resumed.options(first)));
        else assert(resumed.commit(first,{"stone",2},resumed.options(first)));
    }
}

static void lesson(Storm& world){
    world.people[0].skills.set(Rope);
    world.people[0].skills.set(Fire);
    world.people[0].remember("private family story");
    world.people[0].known.set();
    int learner=world.admitDependent(0,1);
    world.time+=9360;
    int absent=world.admitDependent(0,1);
    for(int i:{learner,absent}){
        auto& p=world.people[i];
        assert(p.skills.none() && p.clues.none() && p.known.none());
        assert(p.story.empty() && p.discovered.empty());
    }
    world.time+=6*year;
    world.people[0].consent=true;
    world.people[learner].pos=world.people[0].pos;
    world.people[absent].pos={50,50};
    assert(!world.demonstrate(0,absent,Rope));
    assert(world.demonstrate(0,learner,Rope));
    assert(world.people[learner].skills[Rope] && !world.people[learner].skills[Fire]);
    assert(!world.people[absent].skills[Rope]);
    assert(world.demonstrate(0,learner,Branches));
    assert(world.people[learner].skills[Branches] && world.people[learner].teacher[Branches]==0);
    assert(!world.people[absent].skills[Branches]);
    Storm loaded;
    assert(loaded.restore(world.snapshot()));
    assert(loaded.people[learner].skills[Rope] && !loaded.people[absent].skills[Rope]);
    assert(loaded.people[learner].skills[Branches] && !loaded.people[absent].skills[Branches]);
}

static void independentHome(){
    Storm world(97,false,2);
    world.settle();
    world.turns=0;
    int pupil=world.admitDependent(0,1);
    assert(pupil==2);
    auto& p=world.people[pupil];
    auto& mentor=world.people[0];
    mentor.pos=p.pos={1,2};
    mentor.task=p.task=Think;
    mentor.consent=p.consent=true;
    p.social=p.trust=1;
    world.time+=18*year-1;
    assert(!world.beginLesson(0,pupil,Branches));
    ++world.time;
    world.observe(p);
    assert(world.nearestWood(pupil)>=0);
    assert(world.adult(pupil) && p.skills.none() && !world.survey(pupil).project.claimed());
    for(int attempt=0;attempt<2 && !world.people[pupil].skills[Branches];++attempt){
        bool offered=false;
        for(auto& choice:world.menu(0))
            if(choice.action=="teach-Lean-to" && choice.target==pupil+1) offered=true;
        assert(offered);
        assert(world.executeOffer(0,pupil,"teach-Lean-to"));
        Storm loaded;
        assert(loaded.restore(world.snapshot()));
        for(int tick=0;tick<recipes[Branches].seconds+12;++tick) loaded.advanceJob(0);
        world=std::move(loaded);
    }
    assert(world.people[pupil].skills[Branches] && world.people[pupil].teacher[Branches]==0);
    assert(world.claim(pupil,world.survey(pupil)));
}

static void care(Storm& world){
    auto a=world.people[0].id;
    auto b=world.people[1].id;
    int child=world.admitDependent(0,1);
    assert(child==4 && world.population()==5 && world.time==noon);
    assert(world.support(child).needsHome && world.support(child).needsCare);
    auto lineage=[&](const Storm& camp){
        auto& p=camp.people[child];
        assert(p.parents[0]==a && p.parents[1]==b && p.generation==1);
    };
    lineage(world);
    Storm loaded;
    assert(loaded.restore(world.snapshot()));
    lineage(loaded);
    assert(loaded.support(child).needsHome && loaded.support(child).needsCare);
    loaded.controlled.fill(true);
    auto& adult=loaded.people[0];
    auto& infant=loaded.people[child];
    for(int i=0;i<4;i++) loaded.people[i].consent=(i==0);
    adult.skills.set(Bucket);
    adult.gatherFood(loaded.time);
    adult.water=1;
    adult.drinks.add(Inventory::WaterSource::Protected);
    assert(adult.provisions==1 && adult.water==1);
    infant.pos=adult.pos;
    infant.hunger=infant.thirst=.8;
    loaded.step();
    assert(loaded.support(child).caregiver==a);
    assert(!adult.provisions && !adult.water && infant.hunger<.8 && infant.thirst<.8);
    assert(loaded.support(child).needsHome);
    adult.collapse=10;
    adult.task=Rest;
    loaded.people[1].consent=false;
    loaded.people[3].consent=false;
    auto& replacement=loaded.people[2];
    replacement.consent=true;
    replacement.pos=infant.pos;
    loaded.step();
    assert(loaded.support(child).caregiver==replacement.id);
    Storm check;
    assert(check.restore(loaded.snapshot()));
    assert(check.support(child).caregiver==replacement.id);
    lineage(check);
    lineage(loaded);
    replacement.consent=false;
    infant.hunger=infant.thirst=.8;
    loaded.step();
    assert(loaded.support(child).needsCare);
    assert(infant.hunger>=.8 && infant.thirst>=.8);
    lineage(loaded);
}

static void offline(){
    auto camp=opening();
    int child=camp.admitDependent(0,1);
    camp.people[0].consent=true;
    camp.people[0].skills.set(Rope);
    camp.people[0].skills.set(Fire);
    camp.people[0].fibre=2;
    camp.people[child].hunger=camp.people[child].thirst=1.;
    camp.controlled[child]=false;
    assert(!camp.boundary(child) && camp.menu(child).empty());
    assert(!camp.interact(0,child,Chat) && !camp.canOffer(0,child,"invite"));
    assert(!camp.askHousehold(0,child) && !camp.canTeach(0,child,Rope));
    assert(!camp.canHaul(0,child,0) && !camp.canHaul(child,0,0));
    assert(!camp.canAid(child,0) && !camp.canChat(0,child));
    assert(!camp.reserveDelivery(child,1) && !camp.study(child,2,-1));
    assert(!camp.offerStock(child+1,{1},Storm::Good::Fibre,1));
    camp.beginEncounter(child,-1,1);
    assert(!camp.tactical() && camp.workerIndex(child+1)<0);
    camp.leader=0;
    assert(!camp.proposePlan(0,{1,4,{{child+1,4,0,camp.time,2}}}));
    camp.workPlan[child]=1;
    camp.startWork();
    camp.step();
    assert(camp.people[child].task==Think && camp.people[child].known.none());
    assert(camp.support(child).needsFood && camp.support(child).needsWater);
    assert(camp.people[child].unmet && !camp.modelDecisions);
    assert(!camp.commit(child,{"eat",1},camp.options(child)));
    camp.people[child].task=Build;
    camp.people[child].work=12;
    camp.step();
    assert(camp.people[child].work==12 && camp.people[child].task==Think);
    camp.people[child].task=Carry;
    Storm invalid;
    assert(!invalid.restore(camp.snapshot()));


    auto group=opening();
    int learner=group.admitDependent(0,1);
    int distant=group.admitDependent(0,1);
    group.people[distant].pos={50,50};
    auto& mentor=group.people[0];
    mentor.consent=true;
    mentor.skills.set(Rope);
    mentor.skills.set(Fire);
    mentor.fibre=2;
    auto& pupil=group.people[learner];
    assert(!group.demonstrate(0,learner,Fire));
    group.time=noon+6*year-1;
    group.step();
    assert(pupil.skills[Rope] && pupil.teacher[Rope]==0 && !pupil.skills[Fire]);
    assert(!group.people[distant].skills[Rope] && pupil.fibre==0);
    group.time=noon+13*year-1;
    group.step();
    assert(pupil.fibre==1 && mentor.fibre==1 && !pupil.load);
    assert(!pupil.skills[Branches]);
    group.time+=Storm::careInterval-1;
    group.step();
    assert(pupil.skills[Branches] && !group.people[distant].skills[Branches]);
    for(int k=0;k<180;++k) group.step();
    assert(pupil.fibre==1 && mentor.fibre==1 && !group.modelDecisions);
}

static void housing(){
    Storm world;
    assert(Construction::fullHousehold(world));
    auto& host=world.people[0];
    host.project.extension={};
    host.task=Think;
    world.controlled.fill(true);
    int child=world.admitDependent(0,1);
    assert(world.support(child).needsHome);
    world.leaveBed(1);
    world.step();
    assert(world.place(child)==0 && !world.support(child).needsHome);
    Storm loaded;
    assert(loaded.restore(world.snapshot()));
    loaded.people[0].project.condition=.1;
    loaded.step();
    assert(loaded.support(child).needsHome);
    loaded.people[0].project.condition=1;
    loaded.step();
    assert(!loaded.support(child).needsHome && loaded.place(child)==0);
}

static void historical(){
    auto world=opening();
    world.time=100000;
    auto old=world.snapshot(34);
    Storm migrated;
    assert(migrated.restore(old) && migrated.snapshot(34)==old);
    for(int i=0;i<migrated.size();++i)
        assert(migrated.ageSeconds(i)==world.ageSeconds(i)-world.time);
    int child=world.admitDependent(0,1);
    world.people[child].generation=2;
    assert(!migrated.restore(world.snapshot()));
    Storm full(731,false,PublicPopulation);
    assert(full.admitDependent(0,1)<0 && full.size()==PublicPopulation);
}

static void replay(){
    auto world=opening();
    int child=world.admitDependent(0,1);
    world.people[1].consent=true;
    world.people[1].pos=world.people[child].pos;
    constexpr auto path=L"Intermediate/Cohort.tape";
    Replay tape;
    tape.begin(path,world);
    for(int n=0;n<200;++n){
        tape.step(world);
        world.step();
    }
    assert(tape.finish(world));
    std::ifstream input(path,std::ios::binary);
    Storm loaded;
    assert(Replay::play(input,loaded) && loaded.snapshot()==world.snapshot());
}

int main(){
    founders();
    auto camp=opening();
    care(camp);
    auto siblings=opening();
    birthdays(siblings);
    auto school=opening();
    lesson(school);
    independentHome();
    offline();
    housing();
    historical();
    replay();
    std::puts("Cohort: care, supervised learning, birthdays, housing, dispatch, migration and replay passed");
}
