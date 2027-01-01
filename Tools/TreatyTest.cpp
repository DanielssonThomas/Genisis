#include "../Source/Genisis/Civilization/TreatyReview.h"
#include "../Source/Genisis/Storage/Replay.h"
#include <cstdio>
using namespace Clearing;

#define CHECK(test) do { if(!(test)){ \
    std::fprintf(stderr,"TreatyTest line %d: %s\n",__LINE__,#test);return false; \
} } while(false)

static bool bargain(){
    Storm world;
    CHECK(Civilization::mineMeeting(world));
    auto act=[&](int actor,const char* verb,int target){
        return world.commit(actor,{verb,target+1},world.options(actor));
    };
    CHECK(!act(0,"offer-crossing",2));
    CHECK(Civilization::confirmDelegates(world));
    auto refusal=world.snapshot();
    Storm reluctant;
    CHECK(reluctant.restore(refusal));
    reluctant.controlled.fill(false);
    reluctant.people[2].trust=0;
    reluctant.people[2].ties[0].trust=-.4;
    CHECK(!reluctant.tryOfflineTreaty(0) && reluctant.treaties.empty());
    auto& host=world.people[0];
    auto& visitor=world.people[2];
    host.consent=false;
    CHECK(!act(0,"offer-crossing",2));
    host.consent=true;
    auto contact=world.introductions;
    for(auto& row:world.introductions) if(row.observer==0 && row.visitor==2){
        row.claim=world.campOf(0);
        row.corrected=false;
    }
    CHECK(!act(0,"offer-crossing",2));
    world.introductions=contact;
    CHECK(!act(0,"offer-silver",2));
    auto where=visitor.pos;
    visitor.pos={44,42};
    CHECK(!act(0,"offer-crossing",2));
    visitor.pos=where;
    CHECK(act(0,"offer-crossing",2));
    CHECK(act(2,"decline",0));
    visitor.job={};
    CHECK(world.treaties.empty() && !world.permits(0,2,Storm::Pass));
    CHECK(act(0,"offer-crossing",2));
    CHECK(!world.permits(0,2,Storm::Pass));
    auto& law=world.councilFor(2).charter;
    law.work=false;
    CHECK(!act(2,"accept",0));
    law.work=true;
    CHECK(act(2,"accept",0));
    world.people[2].job={};
    CHECK(world.permits(0,2,Storm::Pass) && !world.permits(0,2,Storm::Extract));
    law.stock=false;
    CHECK(!act(0,"offer-silver",2));
    law.stock=true;
    visitor.consent=false;
    CHECK(!act(0,"offer-silver",2));
    visitor.consent=true;
    CHECK(act(0,"offer-silver",2));
    CHECK(act(2,"decline",0));
    world.people[2].job={};
    CHECK(world.permits(0,2,Storm::Pass) && !world.permits(0,2,Storm::Extract));
    CHECK(act(0,"offer-silver",2));
    CHECK(act(2,"accept",0));
    world.people[2].job={};
    CHECK(world.treaties.size()==1 && world.treaties.front().mining>0);
    const int deal=world.treaties.front().mining;
    CHECK(world.fact(deal) && !world.fact(deal)->outcome && world.snapshot(75).empty());
    Storm loaded;
    CHECK(loaded.restore(world.snapshot()));
    loaded.controlled.fill(true);
    auto& miner=loaded.people[2];
    CHECK(loaded.commit(2,{"mine-silver"},loaded.options(2)));
    while(miner.job.type>=0 && miner.job.remaining>1) loaded.advanceJob(2);
    const auto pending=loaded.snapshot();
    CHECK(!pending.empty());
    for(int condition=0;condition<7;++condition){
        Storm paused;
        CHECK(paused.restore(pending));
        if(condition==0) paused.people[0].pos={33,31};
        if(condition==1) paused.people[0].consent=false;
        if(condition==2) paused.councilFor(2).charter.stockUntil=paused.time;
        if(condition==3) paused.titles.at(0).grants.clear();
        if(condition==4) paused.time=paused.treaties.front().until;
        if(condition==5) paused.councilFor(0).charter.stock=false;
        if(condition==6) paused.people[0].stone=100;
        paused.advanceJob(2);
        CHECK(paused.people[0].silver==0 && paused.people[2].silver==0 && paused.silverLeft==Storm::SilverReserve);
        paused.reviewShifts();
        if(condition>0 && condition<6) CHECK(paused.fact(deal)->outcome==-1 && !paused.treaties.front().mining);
    }
    for(int defect=0;defect<7;++defect){
        Storm damaged;
        CHECK(damaged.restore(pending));
        if(defect==0) damaged.people[0].silver++;
        if(defect==1) damaged.treaties.push_back(damaged.treaties.front());
        if(defect==2) damaged.treaties.front().guest.camp=0;
        if(defect==3) damaged.treaties.front().mining=0;
        if(defect==4) damaged.treaties.front().delivered=1;
        if(defect==5) damaged.people[2].job.skill=damaged.size();
        if(defect==6) damaged.fact(deal)->to=1;
        CHECK(!loaded.restore(damaged.snapshot()) && loaded.snapshot()==pending);
    }
    Storm resumed;
    CHECK(resumed.restore(loaded.snapshot()));
    resumed.controlled.fill(true);
    loaded.advanceJob(2);
    resumed.advanceJob(2);
    CHECK(loaded.snapshot()==resumed.snapshot());
    CHECK(resumed.restore(resumed.snapshot()));
    CHECK(resumed.options(0).find("Silver 1")!=std::string::npos);
    CHECK(resumed.options(2).find("Silver 1")!=std::string::npos);
    CHECK(resumed.fact(deal)->outcome==1 && resumed.treaties.front().delivered==1);
    CHECK(!resumed.treaties.front().mining && resumed.incidents.empty());
    CHECK(resumed.silverLeft==Storm::SilverReserve-2 && resumed.people[2].silver==1 && resumed.people[0].silver==1);
    CHECK(!resumed.treatyOffer(0,2,true));
    CHECK(resumed.deposits[0].units==world.deposits[0].units && resumed.deposits[1].units==world.deposits[1].units);
    CHECK(resumed.silverShiftsPaid(2)==1 && !resumed.silverShiftsPaid(3) && resumed.treatyText(3).empty());
    // Unlicensed work can exhaust the rest. No further signed payment is due.
    resumed.controlled.fill(true);
    for(int n=0;n<Storm::SilverReserve-2;++n){
        CHECK(resumed.startSilver(2));
        for(int tick=0;tick<10 && resumed.people[2].job.type==Storm::MineSilver;++tick) resumed.advanceJob(2);
        CHECK(resumed.silverLeft==Storm::SilverReserve-3-n);
    }
    CHECK(!resumed.startSilver(2) && resumed.people[2].silver+resumed.people[0].silver==Storm::SilverReserve);
    CHECK(resumed.restore(resumed.snapshot()) && resumed.silverLeft==0);
    CHECK(resumed.people[0].silver==1 && resumed.silverShiftsPaid(0)==1);
    return true;
}

static bool accessAndEvidence(){
    Storm world;
    CHECK(Civilization::mineMeeting(world) && Civilization::confirmDelegates(world));
    auto& guest=world.people[2];
    auto& owner=world.people[0];
    CHECK(world.commit(0,{"offer-crossing",3},world.options(0)));
    CHECK(world.commit(2,{"accept",1},world.options(2)));
    guest.job={};
    // The delegate walks back in from outside the claimed resource cell.
    auto edge=world.silverSite();
    edge.y=-2;
    owner.pos.y+=.8;
    world.people[1].pos=world.people[3].pos={40,42};
    guest.pos=edge;
    CHECK(world.claimCell(edge)!=world.claimCell(world.silverSite()));
    CHECK(world.commit(2,{"cross-silver"},world.options(2)));
    world.controlled[2]=false;
    double initial=guest.pos.distance(world.silverSite());
    world.step();
    CHECK(guest.pos.distance(edge)>0 && guest.pos.distance(edge)<2 && initial>3);
    CHECK(!world.commit(0,{"offer-silver",3},world.options(0)));
    for(int tick=0;tick<60 && guest.pos.distance(world.silverSite())>Storm::SilverReach;++tick) world.step();
    CHECK(guest.pos.distance(world.silverSite())<=Storm::SilverReach && world.incidents.empty());
    CHECK(world.silverLeft==Storm::SilverReserve && world.permits(0,2,Storm::Pass));
    world.controlled.fill(true);
    for(int tick=0;tick<40 && guest.task==Walk;++tick) world.step();
    CHECK(guest.task==Think);
    world.facing[0]=std::atan2(guest.pos.y-owner.pos.y,guest.pos.x-owner.pos.x);
    CHECK(world.sees(owner,guest.pos) && world.sees(owner,world.silverSite()));
    CHECK(world.commit(2,{"mine-silver"},world.options(2)));
    for(int tick=0;tick<12 && guest.job.type>=0;++tick) world.advanceJob(2);
    CHECK(guest.silver==1 && !owner.silver && world.silverLeft==Storm::SilverReserve-1);
    CHECK(world.incidents.size()==1 && world.incidents.front().knows(0));
    CHECK(world.incidents.front().challenger<0 && !world.incidents.front().knows(3));
    CHECK(world.commit(0,{"challenge-use",3},world.options(0)));
    owner.job={};
    CHECK(world.incidents.front().challenger==0);
    if(guest.sticks) guest.takeStock(Storm::Good::Stick,guest.sticks);
    CHECK(!world.commit(2,{"make-amends",1},world.options(2)));
    guest.receiveStock({Storm::Good::Stick,1});
    auto before=owner.sticks;
    CHECK(world.commit(2,{"make-amends",1},world.options(2)));
    CHECK(world.incidents.empty() && owner.sticks==before+1 && !guest.sticks);
    guest.job={};
    CHECK(!world.commit(2,{"make-amends",1},world.options(2)));
    CHECK(world.restore(world.snapshot()) && world.incidents.empty());
    return true;
}

static bool regionalMine(){
    Storm world(44,false,8,Forest,false,Storm::ContinentalTerrain);
    world.settle(2);
    world.turns=0;
    CHECK(world.regionalYields && world.deposits.size()==4 && world.silverSeam()==2);
    auto prior=world.snapshot(75);
    Storm migrated;
    CHECK(!prior.empty() && migrated.restore(prior) && migrated.silverLeft==Storm::SilverReserve && migrated.treaties.empty());
    CHECK(migrated.snapshot(75)==prior);
    auto seam=world.silverSite();
    CHECK(seam.distance({})>800 && world.deposits[2].kind==Storm::Good::Copper);
    auto& host=world.people[0];
    CHECK(!host.knowsSeam(2) && world.options(0).find("visit-silver")==std::string::npos);
    host.pos=host.site=seam;
    world.time+=5;
    world.observe(host);
    CHECK(host.knowsSeam(2) && !world.people[2].knowsSeam(2));
    host.skills[Branches]=host.skills[Timber]=host.skills[Rope]=true;
    host.sticks=world.kit[Hut].wood;
    host.fibre=world.kit[Hut].fibre;
    host.tool=true;
    host.strength=60;
    host.hunger=host.thirst=host.tired=0;
    host.task=Think;
    host.consent=true;
    world.observe(host);
    auto lot=world.survey(0);
    // Survey from a visible timber stand on the seam's side of a cell
    // boundary. Timber availability matters to the ordinary builder.
    for(auto& tree:world.trees){
        if(!world.availableTimber(tree) || tree.pos.distance(seam)>48) continue;
        host.pos=host.site=tree.pos;
        host.pos.x+=1.2;
        world.observe(host);
        if(world.nearestWood(0)<0) continue;
        auto candidate=world.survey(0);
        if(candidate.project.claimed() && Storm::claimCell(candidate.location)==Storm::claimCell(seam)){
            lot=candidate;
            break;
        }
    }
    CHECK(lot.project.claimed() && Storm::claimCell(lot.location)==Storm::claimCell(seam));
    host.site=lot.location;
    host.project=lot.project;
    host.project.design=Construction::Lodge;
    CHECK(world.stageKit(host));
    host.work=180;
    host.wood=6;
    host.house=Hut;
    CHECK(host.site.distance({})>800);
    Storm loaded;
    CHECK(loaded.restore(world.snapshot()));
    CHECK(loaded.people[0].site.distance(host.site)==0 && loaded.silverSite().distance(seam)==0);
    CHECK(world.snapshot(75).empty());
    auto invalid=world.snapshot();
    host.site={99999,0};
    CHECK(!loaded.restore(world.snapshot()) && loaded.snapshot()==invalid);
    CHECK(loaded.people[0].knowsSeam(2) && !loaded.people[2].knowsSeam(2));
    return true;
}

static bool ordinary(){
    Storm world;
    CHECK(Civilization::offlineShift(world));
    Replay recorder;
    auto opening=world.snapshot();
    recorder.out.open("Intermediate/TreatyReplay.txt");
    CHECK(recorder.out.good());
    Storm resumed;
    CHECK(resumed.restore(world.snapshot()));
    for(int tick=0;tick<3;++tick){
        recorder.step(world);
        world.step();
        resumed.step();
    }
    CHECK(world.snapshot()==resumed.snapshot() && !world.modelDecisions);
    CHECK(world.silverShiftsPaid(0)==1 && world.silverShiftsPaid(2)==1);
    CHECK(recorder.finish(world));
    std::ifstream saved("Intermediate/TreatyReplay.txt");
    std::stringstream tape;
    tape<<"ClearingReplay 8 "<<std::quoted(opening)<<std::endl<<saved.rdbuf();
    Storm played;
    CHECK(Replay::play(tape,played) && played.snapshot()==world.snapshot());
    CHECK(world.people[0].silver==1 && world.people[2].silver==1 && world.silverLeft==Storm::SilverReserve-2);
    return true;
}

int main(){
    if(!bargain() || !ordinary() || !accessAndEvidence() || !regionalMine()) return 1;
    std::puts("TreatyTest passed / separate passage, rejection, mining share and reload");
}
