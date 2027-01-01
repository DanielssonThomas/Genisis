#include "../Source/Genisis/Civilization/TreatyReview.h"
#include <cstdio>

using namespace Clearing;

#define CHECK(test) do { if(!(test)){ \
    std::fprintf(stderr,"AssociationTest line %d: %s\n",__LINE__,#test);return false; \
} } while(false)

static bool federation(){
    Storm world;
    CHECK(Civilization::mineMeeting(world) && Civilization::confirmDelegates(world));
    CHECK(world.recognizeClaim(2,0));
    const auto camps=world.homeCamp;
    const auto rights=world.siteRights(0,2);
    const auto prior=world.lastAgreement;
    world.controlled.fill(false);
    // Replay's civic input is (actor, motion, rules, subject). The second
    // association motion asks both councils to federate through these delegates.
    constexpr int federate=Charter::HuntLimit+2;
    CHECK(world.convene(0,federate,0,2));
    CHECK(world.lastAgreement==prior+1 && world.fact(prior+1)->outcome==1);
    Storm loaded;
    CHECK(loaded.restore(world.snapshot()));
    CHECK(loaded.homeCamp==camps && loaded.campCount()==2);
    CHECK(loaded.holdsTitle(0,0) && !loaded.holdsTitle(0,2) && loaded.siteRights(0,2)==rights);
    CHECK(loaded.acknowledgements==world.acknowledgements && loaded.fact(prior+1)->outcome==1);
    CHECK(!loaded.modelDecisions);
    return true;
}

int main(){
    if(!federation()) return 1;
    std::puts("AssociationTest passed / voluntary federation, retained rights and reload");
}
