#include "../Source/Genisis/Storm.h"
#include <cassert>
#include <iostream>
#include <tuple>
using namespace Clearing;

struct Opening {
    std::vector<double> terrain;
    std::vector<bool> lake;
    std::vector<std::tuple<double,double,Wood>> stands;
    std::vector<std::pair<double,double>> supplies;
    double waterDistance,foodDistance;
};

static Opening inspect(unsigned seed,Biome choice){
    Storm world(seed,false,8,choice);
    Storm previous(seed,false,8,choice,false,2);
    assert(world.biome==choice && world.region({})==choice);
    assert(world.rng==previous.rng && world.trialsRng==previous.trialsRng);

    Opening result;
    for(int x=-32;x<=32;++x){
        result.terrain.push_back(world.channel(x));
        for(int y=-32;y<=32;++y){
            result.terrain.push_back(world.relief(x,y));
            result.lake.push_back(world.lakeBank({double(x),double(y)})<0);
        }
    }
    for(auto& tree:world.trees)
        if(tree.pos.distance({})<=32) result.stands.emplace_back(tree.pos.x,tree.pos.y,tree.species);
    assert(!result.stands.empty());
    for(auto node:world.resources) result.supplies.emplace_back(node.x,node.y);
    for(int kind=0;kind<ProductCount;++kind){
        auto site=world.productSite(kind);
        assert(world.reachable(site) && world.harvest[kind].units>0);
        result.supplies.emplace_back(site.x,site.y);
    }
    for(auto& person:world.people){
        assert(world.reachable(person.pos) && world.reachable(person.site));
        for(auto node:world.resources)
            assert(world.reachable(node) && person.pos.distance(node)<26);
        assert(std::any_of(world.trees.begin(),world.trees.end(),[&](const Tree& tree){
            return tree.stock>0 && world.reachable(tree.pos) && person.pos.distance(tree.pos)<26;
        }));
    }
    auto origin=world.people.front().pos;
    result.waterDistance=origin.distance(world.resources[0]);
    result.foodDistance=origin.distance(world.productSite(Berries));
    std::cout<<"seed "<<seed<<" biome "<<choice<<" water "<<result.waterDistance
             <<" berries "<<result.foodDistance<<" fallback "<<world.regeneration<<std::endl;
    return result;
}

int main(){
    for(auto choice:{Forest,Ridge,Marsh}){
        std::vector<Opening> openings;
        for(unsigned seed:{44u,473u,731u}){
            auto first=inspect(seed,choice);
            auto repeat=inspect(seed,choice);
            assert(first.terrain==repeat.terrain && first.lake==repeat.lake);
            assert(first.stands==repeat.stands && first.supplies==repeat.supplies);
            assert(first.waterDistance==repeat.waterDistance && first.foodDistance==repeat.foodDistance);
            openings.push_back(first);
        }
        for(size_t i=0;i<openings.size();++i) for(size_t j=0;j<i;++j){
            auto& a=openings[i];
            auto& b=openings[j];
            assert(a.lake!=b.lake);
            assert(a.stands!=b.stands);
            assert(std::abs(a.foodDistance-b.foodDistance)>=1.);
        }
    }
}
