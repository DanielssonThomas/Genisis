#include "../Source/Genisis/Storm.h"
#include <cassert>
#include <cstdio>
using namespace Clearing;

// Exercise the current single opening on the pre-partition revision too.
template<class World>
static void openCamps(World& world,int count){
    if constexpr(requires { world.settle(count); }) world.settle(count);
    else world.settle();
}

static std::vector<int> openingGroup(const Storm& world){
    assert(world.talking() && world.listener<0);
    std::vector<int> members;
    for(int i=0;i<world.size();++i)
        if(world.participant(i)) members.push_back(world.people[i].id);
    return members;
}

int main(){
    Storm original(731,false,8);
    original.settle();
    assert(openingGroup(original).size()==8);
    Storm legacy;
    assert(legacy.restore(original.snapshot(45)));
    assert(openingGroup(legacy)==openingGroup(original));

    for(int count:{2,3}){
        Storm world(731,false,8);
        openCamps(world,count);
        assert(world.size()==8);
        const auto group=openingGroup(world);
        if(group.size()<8/count || group.size()>(8+count-1)/count){
            std::fprintf(stderr,"%d camps: opening meeting includes %zu of 8 residents\n",count,group.size());
            return 1;
        }
        const int actor=world.speaker();
        assert(actor>=0 && world.participant(actor));
        world.people[actor].remember("Private water survey");
        assert(world.commit(actor,{"propose-wood",1},world.options(actor),"Let's gather wood for shelter."));
        for(int i=0;i<world.size();++i)
            assert(world.transcript.back().audience.contains(i)==world.participant(i));

        Storm restored;
        assert(restored.restore(world.snapshot()));
        assert(openingGroup(restored)==group);
        for(int i=0;i<world.size();++i){
            assert(restored.people[i].id==world.people[i].id);
            assert(restored.people[i].story==world.people[i].story);
        }
    }
}
