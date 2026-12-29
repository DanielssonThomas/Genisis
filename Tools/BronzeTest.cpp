#include "../Source/Genisis/Civilization/BronzeReview.h"
#include "../Source/Genisis/Storage/Replay.h"
#include <cassert>
#include <iostream>

using namespace Clearing;
using Inventory::Good;

static void sticks(Person& worker,int units){
    Inventory::Batch wood{Good::Stick,units};
    wood.species.add(Oak,units);
    worker.receiveStock(wood);
}

static void finish(Storm& world){
    auto& p=world.people[0];
    assert(p.job.type>=0);
    for(int tick=0;tick<600 && p.job.type>=0;++tick) world.step();
    assert(p.job.type<0 && p.task==Think);
}

static void mine(Storm& world,Good kind,int units){
    auto& p=world.people[0];
    int index=0;
    while(index<int(world.deposits.size()) && world.deposits[index].kind!=kind) ++index;
    assert(index<int(world.deposits.size()));
    auto& deposit=world.deposits[index];
    int initial=deposit.units;
    int other=p.availableStock(kind==Good::Copper?Good::Tin:Good::Copper);
    p.pos=deposit.pos;
    world.observe(p);
    assert(p.seams[index]);
    for(int n=0;n<units;++n){
        assert(world.mineOre(0,index));
        finish(world);
        assert(deposit.units==initial-n-1 && p.availableStock(kind)==n+1);
    }
    assert(p.availableStock(kind==Good::Copper?Good::Tin:Good::Copper)==other);
}

static void missingInputs(const Storm& trained){
    for(auto missing:{Good::Copper,Good::Tin,Good::Stick}){
        auto world=trained;
        auto& p=world.people[0];
        if(missing!=Good::Stick) sticks(p,1);
        else p.takeStock(Good::Stick,p.sticks);
        if(missing!=Good::Stick) p.takeStock(missing,1);
        auto before=world.snapshot();
        assert(!world.smeltBronze(0) && !world.forgeAxe(0));
        assert(world.snapshot()==before && !p.availableStock(Good::BronzeAxe));
    }
}

// One call to advanceBuild represents one worker-second on this course.
static int clearBrush(Storm& world){
    auto& p=world.people[0];
    int ticks=0;
    int end=Construction::sequence[Construction::ClearingLot].end;
    while(p.work<end && ticks<100){
        world.advanceBuild(0);
        ++ticks;
    }
    assert(p.work==end && p.project.practice==1);
    return ticks;
}

static void compareLabor(Storm world){
    auto& p=world.people[0];
    p.project.design=Construction::Byre;
    p.site={8,8};
    p.strength=p.stamina=25;
    p.task=Build;
    p.pos=p.project.entry(p.site);
    auto stone=world;
    auto& control=stone.people[0];
    control.takeStock(Good::BronzeAxe,control.bronzeAxes);
    assert(control.skills[StoneAxe] && control.tool && !control.availableStock(Good::BronzeAxe));
    int baseline=clearBrush(stone);
    int improved=clearBrush(world);
    std::cout<<"Brush clearing worker-seconds: stone "<<baseline<<", bronze "<<improved<<'\n';
    assert(improved<baseline && p.bronzeCourses==1 && control.bronzeCourses==0);
}

static void offline(){
    Storm world;
    assert(beforeBronze(world) && !world.freshBatches);
    Storm resumed;
    assert(resumed.restore(world.snapshot()) && resumed.snapshot()==world.snapshot());
    Replay tape;
    const wchar_t* path=L"Intermediate/BronzeReplay.txt";
    tape.begin(path,resumed);
    for(int tick=0;tick<48;++tick){
        tape.step(resumed);
        resumed.step();
    }
    assert(tape.finish(resumed));
    std::ifstream input(path);
    Storm replayed;
    assert(Replay::play(input,replayed) && replayed.snapshot()==resumed.snapshot());
    assert(resumed.restore(world.snapshot()));
    int user=afterBronze(world);
    assert(user>=0 && afterBronze(resumed)==user && resumed.snapshot()==world.snapshot());
    assert(!world.modelDecisions && world.freshBatches>=2 && world.validBronze(39));
    int makers=0,untrained=0;
    for(auto& p:world.people){
        if(p.smelts){
            assert(p.metalworking && p.metalTrials && p.seams.all());
            ++makers;
            std::cout<<"Resident #"<<p.id<<" smelted "<<p.smelts<<" batch(es), "<<p.bronze
                <<" bronze left, "<<p.bronzeAxes<<" axes, "<<p.bronzeCourses<<" cuts\n";
        }
        if(!p.metalworking) ++untrained;
    }
    assert(makers>=2 && untrained && world.people[user].bronzeCourses);
    assert(resumed.restore(world.snapshot()) && resumed.snapshot()==world.snapshot());
    auto invalid=world;
    ++invalid.freshBatches;
    assert(!resumed.restore(invalid.snapshot()) && resumed.snapshot()==world.snapshot());
    invalid=world;
    ++invalid.people[user].bronze;
    assert(!resumed.restore(invalid.snapshot()) && resumed.snapshot()==world.snapshot());
    std::cout<<"Offline seed 97, t="<<world.time<<" / fresh batches "<<world.freshBatches<<"\n";
}

int main(){
    offline();
    Storm world(97,false,1);
    world.settle();
    world.turns=0;
    world.beasts.clear();
    world.woodland.clear();
    auto& p=world.people[0];
    p.hunger=p.thirst=p.tired=0;
    Storm old;
    assert(old.restore(world.snapshot(38)) && !old.people[0].metalworking && !old.freshBatches);
    p.site=p.pos;
    world.time=2;
    p.pos=world.deposits[0].pos;
    world.observe(p);
    assert(!world.mineOre(0,0));
    p.discover(Pack);
    p.discover(StoneAxe);
    p.discover(Fire);
    auto restricted=world;
    restricted.people[0].bornAt=restricted.time-12*Storm::yearSeconds;
    assert(!restricted.mineOre(0,0));
    restricted=world;
    restricted.people[0].gestation.started=true;
    restricted.people[0].gestation.at=world.time-6*720;
    assert(!restricted.mineOre(0,0));
    auto decision=world;
    decision.controlled[0]=true;
    assert(decision.commit(0,{"mine-copper",Storm::MineCopper},decision.options(0)));
    assert(decision.people[0].job.type==Storm::MineCopper);
    decision.step();
    assert(!decision.people[0].copper && decision.deposits[0].units==world.deposits[0].units);
    decision.cancelJob(0);
    assert(!decision.people[0].copper && decision.deposits[0].units==world.deposits[0].units);
    assert(!p.metalworking);
    mine(world,Good::Copper,9);
    mine(world,Good::Tin,1);
    p.pos=p.site;
    sticks(p,1);
    assert(!p.metalworking && !world.smeltBronze(0));
    for(int trial=0;trial<2 && !p.metalworking;++trial){
        assert(world.startMetal(0,Storm::ExperimentBronze));
        finish(world);
    }
    assert(p.metalworking && p.metalTrials);
    missingInputs(world);
    int fuel=p.sticks;
    assert(world.smeltBronze(0));
    auto interrupted=world;
    auto& smith=interrupted.people[0];
    smith.takeStock(Good::Tin,1);
    interrupted.step();
    assert(smith.job.type<0 && smith.copper==9 && smith.sticks==fuel &&
        !smith.bronze && !smith.bronzeAxes && !interrupted.freshBatches);
    finish(world);
    assert(!p.availableStock(Good::Copper) && !p.availableStock(Good::Tin));
    assert(p.sticks==fuel-1 && p.availableStock(Good::Bronze)==10 && world.freshBatches==1);
    assert(!p.availableStock(Good::BronzeAxe));

    Storm loaded;
    assert(loaded.restore(world.snapshot()) && loaded.snapshot()==world.snapshot());
    auto& maker=loaded.people[0];
    maker.takeStock(Good::Stick,maker.sticks);
    assert(!loaded.forgeAxe(0) && maker.availableStock(Good::Bronze)==10);
    assert(!maker.availableStock(Good::BronzeAxe));
    sticks(maker,2);
    auto novice=loaded;
    novice.people[0].metalworking=false;
    assert(!novice.forgeAxe(0) && !novice.people[0].availableStock(Good::BronzeAxe));
    assert(!loaded.smeltBronze(0) && loaded.freshBatches==1);
    for(int axes=1;axes<=2;++axes){
        assert(loaded.forgeAxe(0));
        finish(loaded);
        assert(maker.availableStock(Good::BronzeAxe)==axes);
        assert(maker.availableStock(Good::Bronze)==10-5*axes && maker.sticks==2-axes);
        assert(loaded.freshBatches==1);
        if(axes==1) compareLabor(loaded);
    }
    sticks(maker,1);
    assert(!loaded.forgeAxe(0) && maker.availableStock(Good::BronzeAxe)==2);
    mine(loaded,Good::Copper,9);
    mine(loaded,Good::Tin,1);
    maker.pos=maker.site;
    assert(loaded.smeltBronze(0));
    finish(loaded);
    assert(loaded.freshBatches==2 && maker.availableStock(Good::Bronze)==10);
    assert(!maker.availableStock(Good::Copper) && !maker.availableStock(Good::Tin));
    assert(!maker.sticks && maker.availableStock(Good::BronzeAxe)==2);
}
