#include "../Source/Genisis/Construction/TerritoryReview.h"
#include <cassert>
#include <iostream>

using namespace Clearing;

int main(){
    Storm world;
    assert(Construction::territoryOpening(world));
    auto& host=world.people[0];
    auto& miner=world.people[2];
    auto [x,y]=Storm::claimCell(host.site);
    assert(!world.canRecognize(-1,2) && !world.canRecognize(0,world.size()));
    assert(!world.commit(0,{"recognize-claim",3},world.options(0)));
    assert(world.regionClaim(x,y).status()=="Claimed");
    assert(world.regionClaim(x+1,y).status()=="Unclaimed");
    assert(Construction::workTin(world));
    assert(world.regionClaim(x,y).status()=="Claimed");
    assert(Construction::workTin(world));
    assert(miner.tin==2);
    assert(world.regionClaim(x,y).status()=="Disputed");
    assert(world.commit(0,{"recognize-claim",3},world.options(0)));
    host.job={};
    assert(!world.commit(0,{"recognize-claim",3},world.options(0)));
    assert(world.grantSite(0,0,{2},Storm::Pass));
    assert(world.regionClaim(x,y).status()=="Disputed");
    assert(world.grantSite(0,0,{2},Storm::Extract,world.time+30));
    const auto before=world.snapshot();
    assert(world.regionClaim(x,y).status()=="Shared");
    assert(world.snapshot()==before);
    Storm loaded;
    assert(!before.empty() && loaded.restore(before) && loaded.snapshot()==before);
    assert(loaded.regionClaim(x,y).status()=="Shared" && loaded.regionClaim(x,y).recognized.contains(1));
    loaded.time+=30;
    assert(loaded.regionClaim(x,y).status()=="Disputed");
    host.work=0;
    assert(world.regionClaim(x,y).status()=="Claimed");
    miner.departed=true;
    assert(world.regionClaim(x,y).status()=="Unclaimed");
    assert(!world.commit(0,{"recognize-claim",3},world.options(0)));
    std::cout<<"Territory checks passed\n";
}
