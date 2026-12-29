#include "../Source/Genisis/Storm.h"
#include <cassert>
#include <iostream>
#include <set>

using namespace Clearing;

template<class World>
static void survey(const World& world){
    if constexpr(requires { world.resourceChunk(0,0); }){
        using Region=decltype(world.resourceChunk(0,0).region);
        std::set<Region> regions;
        std::set<int> forage,wildlife,minerals;
        for(int y=-7;y<=7;++y) for(int x=-7;x<=7;++x){
            auto chunk=world.resourceChunk(x,y);
            assert(chunk==world.resourceChunk(x,y));
            regions.insert(chunk.region);
            forage.insert(chunk.forage);
            wildlife.insert(chunk.wildlife);
            minerals.insert(chunk.minerals);
        }
        assert(regions.count(Region::Pass) && regions.count(Region::Valley));
        assert(regions.count(Region::Desert) && regions.count(Region::Swamp));
        assert(forage.size()>1 && wildlife.size()>1 && minerals.size()>1);
    }else{
        // Baseline map classification before the regional index is available.
        std::set<Biome> regions;
        for(int y=-7;y<=7;++y) for(int x=-7;x<=7;++x)
            regions.insert(world.region({64.*x+32,64.*y+32}));
        std::cerr<<"Seed "<<world.seed<<" has "<<regions.size()<<" terrain regions, expected at least four\n";
        assert(regions.size()>=4);
    }
}

template<class World>
static void checkSeam(const World& world){
    if constexpr(requires { world.knownDeposits(0,0,0); }){
        auto visible=world.knownDeposits(0,0,0);
        assert(visible.size()==1 && visible.front().kind==Inventory::Good::Copper);
        assert(visible.front().units==0);
        assert(world.knownDeposits(1,0,0).empty());
        assert(world.knownDeposits(0,-1,0).empty());
    }
}

int main(){
    Storm world(97,false,2);
    world.settle();
    auto before=world.snapshot();
    survey(world);
    assert(world.snapshot()==before);

    // Exhaust the east seam, then revisit the chunk through the save reader.
    world.deposits[0].units=0;
    world.people[0].seams.reset();
    world.people[0].seams.set(0);
    world.people[1].seams.reset();
    checkSeam(world);
    Storm loaded;
    assert(loaded.restore(world.snapshot()));
    assert(loaded.deposits[0].units==0 && loaded.people[0].seams[0] && loaded.people[1].seams.none());
    survey(loaded);
    checkSeam(loaded);
    assert(loaded.snapshot()==world.snapshot());
}
