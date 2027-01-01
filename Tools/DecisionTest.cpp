#include "../Source/Genisis/Storage/Replay.h"
#include <cassert>
#include <future>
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
        p.trust=1;
        p.tired=p.hunger=p.thirst=0;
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
    assert(lost.groupPlan.members.empty());
    assert(restored.restore(lost.snapshot()));
    assert(restored.snapshot()==lost.snapshot());
}
static void negotiatedPlan(){
    Storm camp(731,false,4);
    camp.settle();
    camp.turns=0;
    camp.leader=0;
    camp.controlled.fill(true);
    for(auto& p:camp.people){
        p.task=Think;
        p.trust=1;
        p.consent=true;
        p.thirst=p.hunger=p.tired=0;
    }
    auto& independent=camp.people[1];
    independent.task=Walk;
    camp.destination[1]={30,6};
    independent.reason="Finish my wall";
    independent.consent=false;
    camp.people[3].pos={-9,0};
    camp.biome=Marsh;
    camp.people[0].known.set(0);
    auto& thirsty=camp.people[2];
    thirsty.thirst=.8;
    Storm::GroupPlan proposal{1,4,{{2,4,0,0,2},{3,2,0,0,2},{4,4,0,0,2}}};
    assert(camp.proposePlan(0,proposal));
    assert(!camp.assignmentFor(1));
    assert(independent.task==Walk && independent.reason=="Finish my wall");
    assert(camp.destination[1].distance({30,6})<.001);
    auto* offer=camp.assignmentFor(2);
    assert(offer && offer->start>camp.time);
    int later=offer->start;
    assert(later==10);
    Storm counter;
    assert(counter.restore(camp.snapshot()));
    assert(counter.assignmentFor(2) && counter.assignmentFor(2)->start==later);
    counter.time=later-1;
    counter.people[2].thirst=0;
    counter.dispatchPlan();
    assert(counter.people[2].task==Think);
    counter.time=later;
    counter.dispatchPlan();
    assert(counter.people[2].task==Drink);
    camp.dispatchPlan();
    assert(thirsty.task==Think && camp.people[3].task==Walk);
    assert(independent.task==Walk && independent.reason=="Finish my wall");
    auto& worker=camp.people[3];
    worker.thirst=1.01;
    worker.water=1;
    camp.step();
    assert(worker.thirst==0 && worker.task==Think && camp.assignmentFor(3));
    camp.step();
    assert(worker.task==Walk);
    worker.thirst=1.01;
    worker.water=1;
    camp.step();
    assert(worker.task==Think);
    camp.start=camp.time;
    assert(camp.flooded(camp.assignmentFor(3)->target));
    camp.step();
    assert(!camp.assignmentFor(3) && worker.task!=Walk);
    camp.start=300;
    thirsty.thirst=0;
    camp.time=later;
    camp.dispatchPlan();
    assert(thirsty.task==Drink);
    camp.beasts[0].kind=Storm::Bear;
    camp.seedWildlife();
    camp.beginEncounter(2,0,-1);
    camp.people[2].skills.reset(Defence);
    camp.beasts[0].resolve=1;
    camp.turnRound=4;
    camp.chooseTactic(2,"strike");
    camp.resolveTactics();
    assert(thirsty.collapse);
    Storm safe;
    assert(safe.restore(camp.snapshot()));
    safe.controlled.fill(true);
    camp.resources[0]=camp.resources[1];
    for(int tick=0;tick<36;tick++) camp.step();
    assert(!camp.assignmentFor(2) && thirsty.task!=Drink);
    for(int tick=0;tick<36 && safe.people[2].task!=Drink;tick++) safe.step();
    assert(safe.assignmentFor(2) && safe.people[2].task==Drink);
    assert(safe.assignmentFor(2)->target.distance(safe.resources[0])<.001);
}
static void scheduledListener(){
    Storm camp(731,false,2);
    camp.settle();
    camp.turns=0;
    camp.leader=0;
    for(auto& p:camp.people){
        p.task=Think;
        p.pos={0,0};
        p.trust=1;
        p.consent=true;
        p.tired=p.hunger=p.thirst=0;
    }
    camp.controlled[1]=true;
    assert(camp.proposePlan(0,{camp.people[0].id,4,{{camp.people[1].id,4,0,10,1}}}));
    assert(!camp.boundary(1));
    assert(camp.canChat(0,1));
    camp.speak(0,{"ask",2},"Can you scout the shore?");
    while(camp.hold) camp.step();
    assert(camp.speaker()==1 && camp.boundary(1));
    assert(camp.commit(1,{"reply",1},camp.options(1),"I'll check the shore."));
    camp.controlled[1]=false;
    for(int tick=0;tick<30 && camp.talking();++tick) camp.step();
    assert(!camp.talking() && camp.scheduled(1) && !camp.boundary(1));
}
static void sharedPlanning(){
    Storm world(731,false,5);
    world.settle();
    world.turns=0;
    world.leader=3;
    world.controlled.fill(true);
    for(auto& p:world.people){
        int i=p.id-1;
        p.pos=i==3?Point{}:Point{1.5,double(i)-2.};
        world.facing[i]=0;
        p.task=Think;
        p.thirst=p.hunger=p.tired=0;
        p.consent=true;
        p.trust=1;
        p.remember("PARTY_PRIVATE_SENTINEL");
    }

    world.people[3].story.clear();
    world.people[1].reason="PARTY_PRIVATE_SENTINEL";
    world.personalProfile[1]="PARTY_PRIVATE_SENTINEL";
    world.people[1].known.set(1);
    world.people[3].known.reset(1);
    int votes=0,maxCrew=0;
    for(int count:{5,8,30}){
        for(int seed=1;seed<=10;++seed){
            Storm fresh(seed,false,count);
            fresh.settle();
            int accepted=0;
            for(int t=0;t<900;++t){
                fresh.step();
                accepted=std::max(accepted,int(fresh.groupPlan.members.size()));
                if(accepted>=5) break;
            }
            if(fresh.leader>=0) ++votes;
            assert(!fresh.modelDecisions);
            maxCrew=std::max(maxCrew,accepted);
            if(accepted) std::cout<<"Crew size "<<accepted<<" seed "<<seed<<" population "<<count<<" second "<<fresh.time<<std::endl;
        }
    }
    std::cout<<"Leaders in 30 camps "<<votes<<", most assignments "<<maxCrew<<std::endl;
    assert(votes>0 && votes<30 && maxCrew==5);
    auto prompt=world.options(3);
    assert(prompt.find("PARTY_PRIVATE_SENTINEL")==std::string::npos);
    auto choices=world.menu(3);
    auto selected=std::find_if(choices.begin(),choices.end(),[](auto& c){return c.action.starts_with("party-scout-");});
    assert(selected!=choices.end());
    assert(selected->action=="party-scout-4-1-2-3-5");
    assert(!world.commit(3,{"party-scout-4-1-2-3-999",0},prompt));
    for(auto& c:choices) if(c.action.starts_with("party-")){
        assert(prompt.find(c.token())!=std::string::npos);
        assert(prompt.find("PARTY_PRIVATE_SENTINEL")==std::string::npos);
    }
    auto prior=world.people[0].pos;
    world.people[0].pos={-40,0};
    assert(!world.commit(3,*selected,world.options(3)));
    world.people[0].pos=prior;
    assert(!world.commit(2,*selected,world.options(2)));
    assert(world.commit(3,*selected,prompt));
    world.decision(3,"Local",selected->action);
    assert(world.modelDecisions==1 && world.groupPlan.members.size()==5);
    for(int k=0;k<4;++k){
        for(int i=0;i<5;i++) assert(!world.boundary(i) && !world.previewWalk(i));
        world.step();
    }
    Storm offline;
    assert(offline.restore(world.snapshot()));
    assert(offline.snapshot()==world.snapshot());
    std::array<Point,5> goals{};
    for(int i=0;i<5;++i){
        auto* a=offline.assignmentFor(i);
        assert(a && a->running && a->kind==4);
        goals[i]=a->target;
    }
    for(int tick=0;tick<45 && !offline.groupPlan.members.empty();++tick){
        for(int i=0;i<5;i++){
            assert(!world.boundary(i) && !world.previewWalk(i));
            assert(!offline.controlled[i]);
        }
        world.step();
        offline.step();
        assert(world.modelDecisions==1 && offline.modelDecisions==1);
    }
    assert(world.groupPlan.members.empty());
    for(int i=0;i<5;++i){
        assert(offline.people[i].pos.distance(world.people[i].pos)<.001);
        assert(!offline.assignmentFor(i) && offline.people[i].pos.distance(goals[i])<3);
        assert(offline.modelDecisions==1);
    }
}
static void isolatedPrompts(){
    Storm camp(731,false,2);
    for(int i=0;i<2;++i){
        auto& person=camp.people[i];
        person.pos={0,0};
        person.consent=true;
        person.provisions=1;
        person.foodExpiry=500;
        person.remember("MEMORY_"+std::to_string(i));
        person.reason="PRIVATE_REASON_"+std::to_string(i);
    }
    auto check=[&](int actor){
        auto prompt=camp.options(actor);
        auto other=std::to_string(1-actor);
        assert(prompt.find("nearby #"+std::to_string(2-actor))!=std::string::npos);
        assert(prompt.find("MEMORY_"+std::to_string(actor))!=std::string::npos);
        assert(prompt.find("MEMORY_"+other)==std::string::npos);
        assert(prompt.find("PRIVATE_REASON_"+other)==std::string::npos);
    };
    for(int actor:{0,1,0,1}) check(actor);
    auto first=std::async(std::launch::async,[&]{for(int n=0;n<16;++n) check(0);});
    auto second=std::async(std::launch::async,[&]{for(int n=0;n<16;++n) check(1);});
    first.get();
    second.get();

    camp.settle();
    camp.transcript.push_back({0,camp.session,1,-1,0,"say","HEARD_ONLY_BY_FIRST",1u});
    camp.transcript.push_back({0,camp.session,0,-1,0,"say","HEARD_ONLY_BY_SECOND",2u});
    for(int actor:{0,1}){
        auto prompt=camp.options(actor);
        assert((prompt.find("HEARD_ONLY_BY_FIRST")!=std::string::npos)==(actor==0));
        assert((prompt.find("HEARD_ONLY_BY_SECOND")!=std::string::npos)==(actor==1));
    }
}
static void recoveryChoices(){
    auto checkObservation=[](const std::string& prompt,const char* menuLabel){
        auto menu=prompt.find(menuLabel);
        assert(menu!=std::string::npos);
        assert(prompt.find("Rest now:")==std::string::npos);
        assert(prompt.substr(0,menu).find("Rest conditions:")!=std::string::npos);
        assert(prompt.find("Rest conditions:",menu)==std::string::npos);
        assert(prompt.find(" rest:0",menu)!=std::string::npos);
    };
    Storm camp(731,false,1);
    auto& p=camp.people[0];
    p.hunger=p.thirst=p.tired=p.cold=0;
    auto ordinaryRested=camp.options(0);
    checkObservation(ordinaryRested,"Allowed action:target pairs only:");
    assert(ordinaryRested.find("Rest conditions: no fatigue, no need for warmth.")!=std::string::npos);
    p.tired=.04;
    auto ordinaryTired=camp.options(0);
    checkObservation(ordinaryTired,"Allowed action:target pairs only:");
    assert(ordinaryTired.find("Rest conditions: fatigue remains.")!=std::string::npos);
    camp.settle();
    camp.controlled[0]=true;
    p.hunger=p.thirst=p.tired=p.cold=0;
    auto choices=camp.menu(0);
    auto rest=[&](){
        assert(camp.commit(0,{"rest",0},camp.options(0)));
        assert(p.task==Rest);
    };
    for(int tick=0;tick<3;++tick){
        int before=camp.time;
        rest();
        camp.step();
        assert(camp.time==before+1 && p.task==Think && !p.tired);
    }
    auto rested=camp.options(0);
    p.tired=.04;
    auto tired=camp.options(0);
    assert(camp.menu(0)==choices);
    rest();
    camp.step();
    assert(p.task==Rest && p.tired>0 && p.tired<.04);
    assert(camp.options(0).find("Rest conditions:")==std::string::npos);
    for(int n=0;n<12 && p.task==Rest;++n) camp.step();
    assert(p.task==Think && !p.tired);
    p.cold=.39;
    auto cold=camp.options(0);
    rest();
    camp.recover(0,1);
    assert(p.task==Rest);
    p.cold=.38;
    camp.recover(0,1);
    assert(p.task==Think);
    p.cold=.39;
    p.hunger=.73;
    auto noWarmth=camp.options(0);
    rest();
    camp.recover(0,1);
    assert(p.task==Think);
    p.tired=.3;
    p.hunger=p.thirst=.75;
    auto edge=camp.options(0);
    rest();
    camp.recover(0,1);
    assert(p.task==Rest && p.tired<.3);
    p.hunger=.751;
    camp.recover(0,1);
    assert(p.task==Think && p.tired>0);
    auto hungry=camp.options(0);
    rest();
    camp.step();
    assert(p.task==Think && p.tired>0);
    p.hunger=.75;
    p.thirst=.751;
    auto thirsty=camp.options(0);
    rest();
    camp.step();
    assert(p.task==Think && p.tired>0);
    p.hunger=.751;
    auto both=camp.options(0);
    assert(camp.commit(0,{"decline",0},both));

    Storm neighbors(731,false,2);
    auto own=neighbors.options(0);
    neighbors.people[1].hunger=neighbors.people[1].thirst=.76;
    neighbors.people[1].tired=.5;
    assert(neighbors.options(0)==own);
    neighbors.people[0].tired=0;
    auto fresh=neighbors.options(0);
    neighbors.people[0].tired=.04;
    assert(!neighbors.commit(0,{"rest",0},fresh));
    neighbors.settle();
    assert(neighbors.options(0).find("Rest conditions:")==std::string::npos);

    checkObservation(rested,"Available choices:");
    checkObservation(tired,"Available choices:");
    assert(rested.find("Rest conditions: no fatigue, no need for warmth.")!=std::string::npos);
    assert(tired.find("Rest conditions: fatigue remains.")!=std::string::npos);
    assert(cold.find("Rest conditions: seeking warmth, no fatigue.")!=std::string::npos);
    assert(noWarmth.find("Rest conditions: no fatigue, no need for warmth.")!=std::string::npos);
    assert(edge.find("Rest conditions: fatigue remains.")!=std::string::npos);
    assert(hungry.find("Rest conditions: hunger interrupts recovery.")!=std::string::npos);
    assert(thirsty.find("Rest conditions: thirst interrupts recovery.")!=std::string::npos);
    assert(both.find("Rest conditions: hunger and thirst interrupt recovery.")!=std::string::npos);
}
int main(){
    isolatedPrompts();
    sharedPlanning();
    negotiatedPlan();
    authorizedPlan();
    scheduledListener();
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
    recoveryChoices();
}
