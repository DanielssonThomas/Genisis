#include "../Source/Genisis/Plans/ResidenceReview.h"
#include <iostream>

using namespace Clearing;
using Move=Storm::Residence;

// Fail without an assertion window in the unattended Windows suite.
#define CHECK(condition) do { if(!(condition)){ \
    std::cerr<<"SatelliteTest "<<__LINE__<<": "<<#condition<<"\n";return false; \
} } while(false)

static bool compareTrips(){
    Storm world;
    CHECK(Plans::workOpening(world,false));
    auto& host=world.people[0];
    auto& guest=world.people[2];
    host.consent=false;
    const auto old=world.snapshot(73);
    CHECK(!old.empty());
    Storm earlier;
    CHECK(earlier.restore(old) && earlier.residences.empty());
    earlier.replayInventory(73);
    earlier.step();
    CHECK(earlier.residences.empty());

    world.step();
    CHECK(guest.reason.find("commute")!=std::string::npos);
    CHECK(world.residence(2) && world.residence(2)->choice==Move::Commute);
    CHECK(world.household(2) && !host.consent && world.place(2)==0);
    CHECK(world.residence(2)->travel==world.compareHaul(guest,host.site,world.deposits[0].pos,9,{}).walk.labour());
    const auto shortTrip=world.residence(2)->travel;
    for(int tick=0;tick<45 && !guest.copper;++tick) world.step();
    CHECK(guest.copper==1 && world.deposits[0].units+1==earlier.deposits[0].units);
    for(int tick=0;tick<70 && guest.pos.distance(host.site)>4;++tick) world.step();
    CHECK(world.place(2)==0 && guest.pos.distance(host.site)<=4 && guest.copper==1);

    Storm local;
    CHECK(Plans::workOpening(local,false,false));
    local.people[2].pos=local.people[0].pos;
    local.observe(local.people[2]);
    local.step();
    CHECK(local.people[0].extending() && local.residence(2));
    CHECK(local.residence(2)->choice==Move::Expand && local.campCount()==1);
    CHECK(local.waitingForBay(2) && !local.people[2].project.claimed());

    Storm away;
    CHECK(Plans::workOpening(away,true));
    auto& worker=away.people[2];
    worker.skills.reset(Branches);
    away.step();
    CHECK(away.residence(2) && away.residence(2)->choice==Move::Camp);
    CHECK(away.residence(2)->travel>shortTrip && away.place(2)==0 && !worker.project.claimed());
    for(int n=0;n<6;++n) away.step();
    Storm loaded;
    CHECK(loaded.restore(away.snapshot()));
    for(int n=0;n<96;++n) loaded.step();
    CHECK(loaded.people[2].copper==3 && loaded.place(2)==0);
    CHECK(loaded.people[2].pos.distance(loaded.people[0].site)<10);
    CHECK(loaded.deposits[0].units+3==earlier.deposits[0].units);
    return true;
}

static bool refusal(){
    Storm s;
    CHECK(Plans::workOpening(s,true));
    auto& actor=s.people[2];
    actor.consent=false;
    s.step();
    CHECK(s.residence(2) && s.residence(2)->choice==Move::Stay);
    CHECK(s.place(2)==0 && !actor.project.claimed());
    Storm next;
    CHECK(next.restore(s.snapshot()) && next.snapshot()==s.snapshot());
    CHECK(next.household(0)==next.household(2) && next.place(2)==0 && !next.people[2].consent);
    CHECK(next.residence(2)->choice==Move::Stay && !next.separateHome(2));
    return true;
}

static bool splitHousehold(){
    Storm s;
    CHECK(Plans::workOpening(s,true));
    auto& mover=s.people[2];
    const auto start=mover.pos;
    const auto home=s.household(2)->id;
    const auto residents=s.population();
    const auto camp=s.campOf(2);
    const auto name=mover.fullName();
    const auto id=mover.id;
    const auto gift=s.household(2)->care;
    const auto site=s.people[0].site;
    const auto originalStock=s.deposits[0].units;
    const auto partnerId=s.people[0].id;
    s.people[0].consent=false;
    s.step();
    CHECK(s.separateHome(2) && s.residence(2)->choice==Move::Village);
    CHECK(s.place(2)<0 && s.place(0)==0 && s.place(1)==0 && s.people[2].bed<0);
    CHECK(s.people[0].site.distance(site)==0 && !s.people[0].consent);
    CHECK(s.people[0].project.extension.guest<0 && !s.holdsTitle(0,2));
    CHECK(mover.site.distance(s.deposits[0].pos)<=Storm::sightRange && mover.pos.distance(start)<3);
    CHECK(!s.renameVillage(0,"Compulsory") && !s.renameVillage(2,"Invalid#") && s.renameVillage(2,"Beacon"));
    CHECK(s.villageName(2)=="Beacon" && s.residence(2)->founder==id);
    CHECK(s.campOf(2)==camp && s.campCount()==1 && s.population()==residents);
    CHECK(s.deposits[0].units==originalStock && !mover.wood && !mover.work);
    CHECK(s.snapshot(73).empty());

    Storm next;
    const auto state=s.snapshot();
    std::cout<<"Village / roster "<<s.size()<<" / move #"<<id<<" / commute "
             <<s.residence(2)->travel<<" s / snapshot "<<state.size()<<" bytes / provider calls "<<s.modelDecisions<<"\n";
    CHECK(!state.empty());
    auto corrupt=state;
    auto offset=corrupt.rfind("Beacon");
    CHECK(offset!=std::string::npos);
    corrupt[offset]='#';
    CHECK(!next.restore(corrupt) && next.residences.empty());
    CHECK(next.restore(state) && next.snapshot()==state);
    CHECK(next.people[2].id==id && next.people[2].fullName()==name && next.people[0].id==partnerId);
    CHECK(next.household(2)==next.household(0) && next.household(2)->id==home && next.household(2)->care==gift);
    CHECK(next.villageName(2)=="Beacon" && next.campOf(2)==camp && next.population()==residents);
    CHECK(next.people[2].water==mover.water && next.people[2].provisions==mover.provisions);
    CHECK(!next.people[0].consent && !next.controlledBirths && next.publicRoster());
    for(int tick=0;tick<120;++tick){
        next.step();
        s.step();
    }
    CHECK(next.snapshot()==s.snapshot());
    CHECK(next.people[2].pos.distance(start)>3 && next.people[2].work>0 && next.people[2].wood>0);
    CHECK(next.household(2) && next.people[0].site.distance(site)==0 && next.place(0)==0);
    CHECK(next.campCount()==1 && next.population()==residents && next.people[2].bed<0);
    CHECK(next.restore(next.snapshot()) && next.villageName(2)=="Beacon");
    return true;
}

static bool alternatives(){
    Storm s;
    CHECK(Plans::workOpening(s,true));
    auto& p=s.people[2];
    p.social=.15;
    s.step();
    CHECK(s.separateHome(2) && s.residence(2)->choice==Move::Relocate);
    CHECK(s.villageName(2).empty());
    Storm shortSupply;
    CHECK(Plans::workOpening(shortSupply,true));
    auto& miner=shortSupply.people[2];
    miner.water=0;
    shortSupply.step();
    CHECK(shortSupply.residence(2) && !shortSupply.residence(2)->supplied && shortSupply.place(2)==0);
    Storm unseen;
    CHECK(Plans::workOpening(unseen,true));
    unseen.people[2].pos=unseen.people[0].pos;
    CHECK(!unseen.knowsSeam(unseen.people[2],0));
    unseen.step();
    CHECK(!unseen.residence(2) && unseen.place(2)==0);
    CHECK(!unseen.compareResidence(2,0,0,0).travel);
    Storm denied;
    CHECK(Plans::workOpening(denied,true));
    denied.controlled[2]=true;
    denied.step();
    CHECK(!denied.residence(2) && denied.place(2)==0);
    Storm scarce;
    CHECK(Plans::workOpening(scarce,true));
    auto& scout=scarce.people[2];
    for(auto& tree:scarce.trees) if(tree.pos.distance(scout.pos)<=Storm::sightRange) tree.stock=0;
    CHECK(scarce.planResidence(2));
    CHECK(scarce.residence(2) && scarce.residence(2)->choice==Move::Camp && !scarce.residence(2)->timber);
    CHECK(scarce.place(2)==0 && !scout.project.claimed());
    return true;
}

static bool neighbouringWorkers(){
    Storm world;
    CHECK(Plans::workOpening(world,true));
    auto& host=world.people[1];
    auto& worker=world.people[3];
    host.gatherFood(world.time);
    world.facing[3]=3.14;
    CHECK(world.interact(3,1,Gift) && world.askHousehold(1,3));
    worker.discover(StoneAxe);
    worker.discover(Branches);
    worker.completeTrial(Pack);
    worker.discover(Bucket);
    worker.gatherFood(world.time);
    worker.water=1;
    worker.social=1;
    worker.pos={12,7.9};
    world.facing[3]=-1.57;
    world.observe(worker);
    world.facing[2]=0;
    world.step();
    CHECK(world.separateHome(2) && world.separateHome(3));
    CHECK(world.residence(2)->founder==world.residence(3)->founder);
    CHECK(world.people[2].site.distance(worker.site)>2*Storm::houseRadius);
    CHECK(world.renameVillage(2,"Beacon") && world.villageName(3)=="Beacon");
    CHECK(world.campCount()==1 && world.campOf(2)==world.campOf(3) && world.council(0).groupPlan.members.empty());
    CHECK(!world.renameVillage(3,"Imposed"));
    CHECK(world.restore(world.snapshot()) && world.villageName(3)=="Beacon");

    // Finish both ordinary builds before testing a voluntary mining shift.
    for(int tick=0;tick<1200 && (world.people[2].work<180 || world.people[3].work<180);++tick)
        world.step();
    CHECK(world.people[2].work==180 && world.people[3].work==180);
    for(int actor:{2,3}){
        auto& p=world.people[actor];
        world.release(actor);
        p.task=Think;
        p.job={};
        p.hunger=p.thirst=p.tired=.1;
        p.pos={12.+double(actor-2),6};
        p.consent=true;
        world.facing[actor]=actor==2?0.:3.14;
        world.observe(p);
    }
    auto& peer=world.people[3];
    Storm declined=world;
    declined.people[3].consent=false;
    CHECK(declined.villageShift(2,*declined.residence(2)) && declined.people[3].job.type<0);
    CHECK(world.villageShift(2,*world.residence(2)) && peer.job.type==Storm::MineCopper);
    CHECK(!world.scheduled(2) && !world.scheduled(3));
    CHECK(world.restore(world.snapshot()) && world.villageName(2)==world.villageName(3));
    return true;
}

int main(){
    if(!compareTrips() || !refusal() || !splitHousehold() || !alternatives() || !neighbouringWorkers()) return 1;
    std::cout<<"SatelliteTest passed / local expansion, commute, camp, move, village, refusal and reload\n";
}
