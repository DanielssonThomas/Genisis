#include "../Source/Genisis/Civilization/TreatyReview.h"
#include "../Source/Genisis/Civilization/AssociationReview.h"
#include "../Source/Genisis/Storage/Replay.h"
#include <cstdio>

using namespace Clearing;

#define CHECK(test) do { if(!(test)){ \
    std::fprintf(stderr,"AssociationTest line %d: %s\n",__LINE__,#test);return false; \
} } while(false)

static bool federation(){
    Storm world;
    CHECK(Civilization::mineMeeting(world) && Civilization::confirmDelegates(world));
    CHECK(world.recognizeClaim(2,0));
    CHECK(world.grantSite(0,0,{2},Storm::Pass));
    world.people[0].receiveStock({Storm::Good::Stick,1});
    auto sticks=world.people[0].sticks;
    const auto camps=world.homeCamp;
    const auto rights=world.siteRights(0,2);
    const auto prior=world.lastAgreement;
    world.controlled.fill(false);
    // Replay's civic input is (actor, motion, rules, subject). The second
    // association motion asks both councils to federate through these delegates.
    constexpr int federate=Charter::Federate;
    CHECK(world.convene(0,federate,0,2));
    CHECK(world.lastAgreement==prior+1 && world.fact(prior+1)->outcome==1);
    Storm loaded;
    CHECK(loaded.restore(world.snapshot()));
    CHECK(loaded.homeCamp==camps && loaded.campCount()==2);
    CHECK(loaded.people[0].sticks==sticks && loaded.permits(0,2,Storm::Pass) && !loaded.permits(0,2,Storm::Extract));
    CHECK(loaded.holdsTitle(0,0) && !loaded.holdsTitle(0,2) && loaded.siteRights(0,2)==rights);
    CHECK(loaded.acknowledgements==world.acknowledgements && loaded.fact(prior+1)->outcome==1);
    CHECK(!loaded.modelDecisions);
    return true;
}

static bool threeTowns(){
    Storm world;
    CHECK(Civilization::threeTowns(world));
    auto prior=world.snapshot(76);
    Storm loaded;
    CHECK(!prior.empty() && loaded.restore(prior) && loaded.associations.empty() && loaded.snapshot(76)==prior);
    CHECK(world.associationPartner(0,0)==2 && world.associationPartner(0,1)==4);
    CHECK(Civilization::townVote(world));
    CHECK(world.snapshot(76).empty() && loaded.restore(world.snapshot()));
    CHECK(loaded.snapshot()==world.snapshot());
    auto& pact=loaded.associations.front();
    CHECK(pact.chair.delegate==0 && pact.partner.delegate==2);
    CHECK(pact.citizen(0) && pact.citizen(2) && !pact.citizen(1) && !pact.citizen(4));
    CHECK(loaded.hallRecognized(pact));
    CHECK(loaded.settlementName(0)=="Aster" && loaded.settlementName(2)=="Birch" && loaded.settlementName(4)=="Cedar");
    CHECK(loaded.council(0).charter.form==Charter::Assembly && loaded.council(1).charter.form==Charter::Nominee);
    CHECK(loaded.council(1).charter.pause && !loaded.council(0).charter.pause);
    CHECK(!loaded.convene(4,Charter::JointSurvey,0,0) && !loaded.convene(0,Charter::JointSurvey,0,4));
    for(int site:{0,2,4}){
        CHECK(loaded.holdsTitle(site,site) && loaded.place(site)==site);
        for(int i=0;i<loaded.size();++i) if(i!=site) CHECK(!loaded.siteRights(site,i));
    }
    CHECK(loaded.convene(2,Charter::JointSurvey,0,0));
    CHECK(loaded.council(0).groupPlan.civic && loaded.council(1).groupPlan.civic && !loaded.council(2).groupPlan.civic);
    CHECK(world.convene(2,Charter::JointSurvey,0,0));
    for(int tick=0;tick<6;++tick){world.step();loaded.step();}
    CHECK(world.snapshot()==loaded.snapshot() && loaded.hallRecognized(loaded.associations.front()));
    CHECK(loaded.restore(loaded.snapshot()) && !loaded.modelDecisions);
    return true;
}

static bool boundaries(){
    Storm world;
    CHECK(Civilization::threeTowns(world));
    const auto opening=world.snapshot();
    for(int condition=0;condition<7;++condition){
        CHECK(world.restore(opening));
        if(condition==0) world.people[0].consent=false;
        if(condition==1) world.people[2].consent=false;
        if(condition==2) world.people[2].pos={130,70};
        if(condition==3) world.council(1).charter.work=false;
        if(condition==4) world.council(0).charter.workUntil=world.time;
        if(condition==5) world.introductions.clear();
        if(condition==6) for(auto& row:world.introductions) if(row.observer==0) row.source=1;
        CHECK(!world.convene(0,Charter::Federate,0,2) && world.associations.empty());
    }
    CHECK(world.restore(opening));
    CHECK(world.convene(0,Charter::Federate,0,2));
    CHECK(world.associations.front().hall<0 && world.acknowledgements.empty());
    CHECK(world.convene(0,Charter::Recognize,0,2) && !world.hallRecognized(world.associations.front()));
    CHECK(world.restore(opening) && Civilization::townVote(world));
    auto agreed=world.snapshot();
    world.people[5].social=1;
    CHECK(world.convene(0,Charter::Federate,0,4) && world.associations.size()==2);
    CHECK(world.restore(world.snapshot()) && world.associations[1].citizen(4));
    CHECK(world.associations[1].hall<0 && !world.siteRights(0,4));
    for(int condition=0;condition<5;++condition){
        CHECK(world.restore(agreed));
        if(condition==0) world.people[0].consent=false;
        if(condition==1) world.people[2].consent=false;
        if(condition==2) world.people[0].work=179;
        if(condition==3) world.people[0].site={130,70};
        if(condition==4) world.titles[0].holders={1};
        CHECK(!world.hallRecognized(world.associations.front()) && !world.siteRights(0,2));
    }
    CHECK(world.restore(agreed));
    CHECK(world.convene(2,Charter::ContestWork));
    CHECK(!world.convene(0,Charter::JointSurvey,0,2) && !world.council(0).groupPlan.civic);
    CHECK(world.restore(agreed));
    for(int damage=0;damage<9;++damage){
        Storm broken;
        CHECK(broken.restore(agreed));
        auto& pact=broken.associations.front();
        if(damage==0) pact.terms=Charter::Work;
        if(damage==1) pact.partner.camp=0;
        if(damage==2) pact.partner.delegate=3;
        if(damage==3) pact.agreement=0;
        if(damage==4) pact.region.first++;
        if(damage==5) pact.hall=2;
        if(damage==6) broken.acknowledgements.clear();
        if(damage==7) broken.fact(pact.agreement)->outcome=-1;
        if(damage==8) broken.associations.push_back(pact);
        CHECK(!world.restore(broken.snapshot()) && world.snapshot()==agreed);
    }
    CHECK(world.restore(opening) && world.convene(0,Charter::Unite,0,2));
    CHECK(!world.convene(2,Charter::JointSurvey,0,0) && world.convene(0,Charter::JointSurvey,0,2));
    CHECK(world.restore(opening) && world.convene(0,Charter::Cooperate,0,2));
    CHECK(!world.associations.front().citizen(0) && world.convene(2,Charter::JointSurvey,0,0));
    CHECK(world.restore(world.snapshot()) && !world.associations.front().mayCall(0));
    CHECK(world.convene(0,Charter::Federate,0,2) && world.associations.size()==1);
    CHECK(world.associations.front().citizen(2) && world.restore(world.snapshot()));
    return true;
}

static bool replayVote(){
    Storm world;
    CHECK(Civilization::threeTowns(world));
    auto opening=world.snapshot();
    Replay log;
    log.out.open("Intermediate/AssociationReplay.txt");
    CHECK(log.out.good());
    for(int motion:{Charter::Recognize,Charter::Federate,Charter::JointSurvey}){
        CHECK(world.convene(0,motion,0,2));
        log.civic(world,0,motion,0,2);
    }
    for(int i=0;i<6;++i){log.step(world);world.step();}
    CHECK(log.finish(world));
    std::ifstream saved("Intermediate/AssociationReplay.txt");
    std::stringstream tape;
    tape<<"ClearingReplay 8 "<<std::quoted(opening)<<std::endl<<saved.rdbuf();
    Storm played;
    CHECK(Replay::play(tape,played) && played.snapshot()==world.snapshot());
    return true;
}

int main(){
    if(!federation() || !threeTowns() || !boundaries() || !replayVote()) return 1;
    std::puts("AssociationTest passed / voluntary federation, retained rights and reload");
}
