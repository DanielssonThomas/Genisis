#include "../Source/Genisis/Storm.h"
#include <cassert>
#include <set>

using namespace Clearing;

static void survey(const Storm& world){
    using Region=Storm::ResourceRegion;
    std::set<Region> regions;
    std::set<int> forage,wildlife,minerals;
    int seenAnimals=0,seenOre=0,seenFood=0,seenBanks=0;
    for(int y=-7;y<=7;++y) for(int x=-7;x<=7;++x){
        auto chunk=world.resourceChunk(x,y);
        assert(chunk==world.resourceChunk(x,y));
        assert(chunk.traversable && world.reachable(chunk.approach));
        assert(world.inResourceChunk(chunk.approach,x,y));
        assert(world.resourceRegion(chunk.approach)==chunk.region);
        if(regions.insert(chunk.region).second){
            Storm scout=world;
            scout.people[0].pos=chunk.approach;
            std::string local=std::string("Local terrain: ")+world.landscape(chunk.region);
            assert(scout.viewData(0).find(local)!=std::string::npos);
        }
        forage.insert(chunk.forage);
        wildlife.insert(chunk.wildlife);
        minerals.insert(chunk.minerals);
        seenAnimals+=chunk.wildlife;
        seenOre+=chunk.minerals;
        seenFood+=chunk.forage;
        seenBanks+=chunk.riverBanks;
    }
    assert(regions.count(Region::Pass) && regions.count(Region::Valley));
    assert(regions.count(Region::Desert) && regions.count(Region::Swamp));
    assert(forage.size()>1 && wildlife.size()>1 && minerals.size()>1);
    assert(seenAnimals>0 && seenBanks>0);
    assert(seenOre==world.deposits[0].units+world.deposits[1].units);
    assert(seenFood==world.harvest[Berries].units+world.harvest[Herbs].units+world.harvest[Fungi].units);
}

static void checkSeam(const Storm& world){
    auto visible=world.knownDeposits(0,0,0);
    assert(visible.size()==1 && visible.front().kind==Inventory::Good::Copper);
    assert(visible.front().units==0);
    assert(world.knownDeposits(1,0,0).empty());
    assert(world.knownDeposits(0,-1,0).empty());
    assert(world.resourceChunk(0,0).minerals==0);
    assert(world.resourceChunk(-1,0).minerals==world.deposits[1].units);
}

int main(){
    Storm world(97,false,2);
    world.settle();
    assert(!world.resourceChunk(8,0).traversable);
    auto before=world.snapshot();
    survey(world);
    assert(world.snapshot()==before);

    // Keep every unit in the ledger. A save with missing copper must fail.
    world.deposits[0].units=0;
    world.people[0].seams.reset();
    world.people[0].seams.set(0);
    world.people[1].seams.reset();
    checkSeam(world);
    Storm loaded;
    assert(!loaded.restore(world.snapshot()));

    Storm camp(97,false,30);
    camp.settle();
    camp.time=2;
    auto& seam=camp.deposits[0];
    camp.people[0].seams.reset();
    camp.people[0].pos=seam.pos;
    camp.observe(camp.people[0]);
    assert(camp.people[0].seams[0]);
    for(auto& person:camp.people){
        int count=std::min(seam.units,4);
        person.receiveStock({seam.kind,count});
        seam.units-=count;
    }
    camp.people[0].seams.reset(1);
    camp.people[1].seams.reset();
    checkSeam(camp);
    assert(loaded.restore(camp.snapshot()));
    assert(loaded.deposits[0].units==0 && loaded.people[0].seams[0] && loaded.people[1].seams.none());
    survey(loaded);
    checkSeam(loaded);
    assert(loaded.snapshot()==camp.snapshot());
}
