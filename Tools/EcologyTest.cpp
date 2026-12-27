#include "../Source/Genisis/Storm.h"
#include <cassert>
#include <fstream>
#include <iostream>
using namespace Clearing;

int main(){
    Storm world(473,false,8);
    world.settle();
    Storm loaded;
    if(world.terrainVersion==1){
        std::ofstream("Intermediate/Before17.txt")<<world.snapshot();
        std::cerr<<"Missing ecology generation and fox habitat in a new camp\n";
        return 1;
    }
    assert(world.terrainVersion==2);
    assert(std::any_of(world.beasts.begin(),world.beasts.end(),[](auto& b){
        return std::string(b.species())=="Fox";
    }));
    assert(loaded.restore(world.snapshot()) && loaded.snapshot()==world.snapshot());
    for(unsigned key:{731,473,882,97,1907}){
        Storm a(key,false,8),b(key,false,8);
        a.settle();b.settle();
        assert(a.snapshot()==b.snapshot());
        for(auto node:a.resources) assert(a.reachable(node));
        for(auto& tree:a.trees) assert(a.dryTreeSite(tree.pos));
    }
}
