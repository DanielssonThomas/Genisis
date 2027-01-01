#include "../Source/Genisis/Construction/TerritoryReview.h"
#include <cstdio>
using namespace Clearing;

#define CHECK(test) do { if(!(test)){ \
    std::fprintf(stderr,"TreatyTest line %d: %s\n",__LINE__,#test);return false; \
} } while(false)

static bool bargain(){
    Storm world;
    CHECK(Construction::territoryOpening(world));
    for(auto& person:world.people){
        person.trust=person.social=person.giving=1;
        person.consent=true;
    }
    for(int actor:{0,2}) world.civicDuty(world.campOf(actor));
    world.time+=60;
    for(int actor:{0,2}){
        world.civicDuty(world.campOf(actor));
        CHECK(world.convene(actor,Charter::Assembly));
        CHECK(world.convene(actor,Charter::Work));
        CHECK(world.convene(actor,Charter::Stock));
        CHECK(world.civicPower(actor,Charter::Work) && world.civicPower(actor,Charter::Stock));
        world.observe(world.people[actor]);
    }
    auto act=[&](int actor,const char* verb,int target){
        return world.commit(actor,{verb,target+1},world.options(actor));
    };
    CHECK(!act(0,"offer-crossing",2));
    for(auto [host,guest]:{std::pair{0,2},std::pair{2,0}}){
        world.people[guest+1].pos=world.people[guest].pos;
        world.introduce(host,guest);
        world.introduce(host,guest+1);
        CHECK(act(host,"check-membership",guest));
        world.people[host].job={};
    }
    CHECK(act(0,"offer-crossing",2));
    CHECK(!world.permits(0,2,Storm::Pass));
    CHECK(act(2,"accept",0));
    world.people[2].job={};
    CHECK(world.permits(0,2,Storm::Pass) && !world.permits(0,2,Storm::Extract));
    CHECK(act(0,"offer-silver",2));
    CHECK(act(2,"decline",0));
    world.people[2].job={};
    CHECK(world.permits(0,2,Storm::Pass) && !world.permits(0,2,Storm::Extract));
    CHECK(act(0,"offer-silver",2));
    CHECK(act(2,"accept",0));
    world.people[2].job={};
    Storm loaded;
    CHECK(loaded.restore(world.snapshot()));
    loaded.controlled.fill(true);
    auto& miner=loaded.people[2];
    CHECK(loaded.commit(2,{"mine-silver"},loaded.options(2)));
    while(miner.job.type>=0 && miner.job.remaining>1) loaded.advanceJob(2);
    Storm resumed;
    CHECK(resumed.restore(loaded.snapshot()));
    resumed.controlled.fill(true);
    loaded.advanceJob(2);
    resumed.advanceJob(2);
    CHECK(loaded.snapshot()==resumed.snapshot());
    CHECK(resumed.restore(resumed.snapshot()));
    CHECK(resumed.options(0).find("Silver 1")!=std::string::npos);
    CHECK(resumed.options(2).find("Silver 1")!=std::string::npos);
    return true;
}

int main(){
    if(!bargain()) return 1;
    std::puts("TreatyTest passed / separate passage, rejection, mining share and reload");
}
