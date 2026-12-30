#include "../Source/Genisis/Civilization/HistoryReview.h"
#include <cassert>
#include <iostream>

using namespace Clearing;

static void stoneWork(){
    Storm world(97,false,1);
    world.settle();
    auto& p=world.people[0];
    assert(world.time==0 && world.history.bronzeAt==-1);
    assert(world.history.stoneSeconds(0)==0 && world.history.bronzeSeconds(0)==0);
    world.time=100;
    p.discover(StoneAxe);
    assert(world.history.stoneAt==-1 && world.history.stoneSeconds(world.time)==100);
    p.project.design=Construction::Byre;
    p.site={8,8};
    p.task=Build;
    p.pos=p.project.entry(p.site);
    const int end=Construction::sequence[Construction::ClearingLot].end;
    for(int tick=0;tick<100 && p.work<end;++tick){
        assert(world.history.stoneAt==-1);
        ++world.time;
        world.advanceBuild(0);
    }
    assert(p.work==end && world.history.stoneAt==world.time);
    assert(world.history.bronzeAt==-1);
}

static void offline(){
    Storm world;
    assert(beforeBronze(world));
    assert(!world.modelDecisions && !world.freshBatches && world.history.bronzeAt==-1);
    assert(afterBronze(world)>=0 && world.freshBatches>=2);
    assert(world.history.bronzeAt==-1 && !world.history.discoveries.empty());
    assert(world.history.batches.size()==2 && world.history.bronze.at>=0);
    // Recognition uses proven work even if another smelt is no longer possible.
    Storm depleted=world;
    depleted.deposits[1].units=0;
    for(int i=0;i<4;++i) supplyReview(depleted);
    assert(depleted.history.bronzeAt==depleted.time);
    assert(depleted.history.suspended(Storm::History::Smelting));
    assert(!depleted.history.suspended(Storm::History::Axes));
    depleted.deposits[1].units=world.deposits[1].units;
    depleted.reviewAge();
    assert(!depleted.history.suspended(Storm::History::Smelting));

    // Schema 41 cannot represent installed entrances or work in progress.
    Storm legacy;
    assert(beforeBronze(legacy,true) && afterBronze(legacy)>=0 && legacy.freshBatches>=2);
    Storm imported;
    assert(imported.restore(legacy.snapshot(41)) && imported.history.batches.empty());
    for(int i=0;i<4;++i) supplyReview(imported);
    assert(imported.history.bronzeAt==-1);
    const auto first=world.history.discoveries.front();
    const int stone=world.history.stoneAt;
    assert(stone>=0 && stone<=world.time);

    supplyReview(world,0);
    assert(!world.coverage.streak);
    for(int i=0;i<3;++i) supplyReview(world);
    world.springWaste=true;
    supplyReview(world);
    assert(world.coverage.covered==world.coverage.eligible && world.history.bronzeAt==-1);
    world.springWaste=false;
    for(int i=0;i<3;++i) supplyReview(world);
    world.time+=719;
    assert(world.history.bronzeAt==-1);
    supplyReview(world);
    const int transition=world.time;
    assert(world.history.bronzeAt==transition && world.history.setbacks.empty());
    supplyReview(world);
    assert(world.history.stoneSeconds(world.time)==transition);
    assert(world.history.bronzeSeconds(world.time)==720);

    supplyReview(world,0);
    const int loss=world.time;
    Storm invalid;
    auto bad=world;
    bad.history.bronze.job=100+ItemCount;
    assert(!invalid.restore(bad.snapshot()));
    bad=world;
    bad.history.setbacks.front().lostAt=transition-1;
    assert(!invalid.restore(bad.snapshot()));
    bad=world;
    bad.history.discoveries.front().worker=world.size();
    assert(!invalid.restore(bad.snapshot()));
    assert(world.history.setbacks.size()==1 && world.history.setbacks.front().lostAt==loss);
    Storm loaded;
    assert(loaded.restore(world.snapshot()) && loaded.snapshot()==world.snapshot());
    assert(loaded.history.stoneAt==stone && loaded.history.bronzeAt==transition);
    assert(loaded.history.setbacks.size()==1 && loaded.history.setbacks.front().lostAt==loss);
    assert(loaded.history.setbacks.front().restoredAt==-1);
    const auto& discovery=loaded.history.discoveries.front();
    assert(discovery.at==first.at && discovery.worker==first.worker && discovery.technique==first.technique);
    for(int i=0;i<4;++i){
        supplyReview(world);
        supplyReview(loaded);
        assert(loaded.snapshot()==world.snapshot());
    }
    assert(loaded.history.setbacks.size()==1 && loaded.history.setbacks.front().restoredAt==loaded.time);
    supplyReview(loaded,0);
    assert(loaded.history.setbacks.size()==2 && loaded.history.setbacks.front().lostAt==loss);
    assert(loaded.history.setbacks.back().lostAt==loaded.time && loaded.history.bronzeAt==transition);
    assert(loaded.history.bronzeSeconds(loaded.time)==loaded.time-transition);
    std::cout<<"Offline seed 97: Bronze at "<<transition<<", first setback at "<<loss<<'\n';
}

int main(){
    Storm fixture;
    assert(historyLoss(fixture) && historyRecovery(fixture));
    Storm recorded;
    assert(recorded.restore(fixture.snapshot()) && recorded.snapshot()==fixture.snapshot());
    std::cout<<"Controlled Bronze: "<<fixture.history.bronzeAt<<", loss "<<fixture.history.setbacks.front().lostAt
             <<", recovery "<<fixture.time<<", batches "<<fixture.history.batches.size()
             <<", use "<<fixture.history.bronze.at<<", population "<<fixture.population()<<'\n';
    std::cout<<"Need: "<<fixture.aspiration()<<", copper: "<<fixture.deposits[0].units<<", tin: "<<fixture.deposits[1].units<<'\n';
    const int transition=fixture.history.bronzeAt;
    const int nextReview=fixture.time+720;
    for(int tick=0;tick<1440 && recorded.time<nextReview;++tick){
        fixture.step();
        recorded.step();
    }
    assert(recorded.snapshot()==fixture.snapshot() && !recorded.modelDecisions);
    assert(recorded.time==nextReview && recorded.history.bronzeAt==transition &&
        recorded.history.suspended(Storm::History::Supplies));
    std::cout<<"After one unassisted day: t="<<recorded.time<<", streak="<<recorded.coverage.streak
             <<", covered="<<recorded.coverage.covered<<"/"<<recorded.coverage.eligible<<'\n';
    stoneWork();
    offline();
}
