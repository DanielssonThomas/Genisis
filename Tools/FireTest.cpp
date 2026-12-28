#include "../Source/Genisis/Construction/ExtensionReview.h"
#include "../Source/Genisis/Storage/Replay.h"
#include <cassert>
#include <cstdio>

using namespace Clearing;

static Storm household(){
    Storm world;
    assert(Construction::fullHousehold(world));
    auto& p=world.people[0];
    auto& a=p.project;
    a.extension.work=180;
    a.extension.wood=6;
    world.start=world.time+180; // Keep dry controls independent of the scheduled shower.
    world.controlled.fill(true);
    world.beasts.clear();
    for(auto& q:world.people){
        q.pos=p.pos;
        q.task=Think;
    }
    assert(world.executeOffer(0,2,"invite"));
    for(int guest:{1,2}){
        world.people[guest].task=Sleep;
        world.people[guest].pos=p.sleepSite(guest);
    }
    p.pos=p.site;
    p.skills.reset(Farming);
    p.skills.set(Meal);
    p.furniture.set(Hearth);
    p.furniture.set(Rack);
    p.provisions=1;
    p.foodExpiry=world.time+120;
    p.sticks=1;
    p.packWood.add(Oak,1);
    p.rack.sticks=2;
    p.rack.packWood.add(Oak,2);
    a.walls.condition=.55;
    a.walls.moisture=0;
    Storm copy;
    assert(copy.restore(world.snapshot()));
    return world;
}

static bool reported(const Storm& world,const char* words){
    for(auto& e:world.events) if(e.text.find(words)!=std::string::npos) return true;
    return false;
}

static void prevention(){
    for(int scenario=0;scenario<6;++scenario){
        auto world=household();
        auto& p=world.people[0];
        if(scenario==1) p.project.walls.condition=1;
        if(scenario==2) p.project.walls.moisture=.95;
        if(scenario==3) p.rack={};
        if(scenario==5) world.stormNow();
        if(scenario!=0){
            assert(world.startMeal(p));
            if(scenario==4){
                p.pos.x+=15;
                world.advanceJob(0);
                assert(p.job.remaining==9);
                world.cancelJob(0);
            }
        }
        for(int tick=0;tick<10;++tick) world.step();
        assert(!reported(world,"Fire") && p.rack.sticks==(scenario==3?0:2));
    }
}

static Storm cooking(bool bucket){
    auto world=household();
    auto& p=world.people[0];
    p.skills.set(Bucket);
    if(bucket) p.receiveStock(Inventory::drink(Inventory::WaterSource::Rain));
    assert(world.startMeal(p));
    world.step();
    assert(p.rack.sticks==1 && p.rack.packWood.count[Oak]==1);
    assert(reported(world,"Fire") && reported(world,"hearth"));
    return world;
}

static void boiling(){
    auto world=household();
    auto& p=world.people[0];
    p.skills.set(Bucket);
    p.skills.set(Fire);
    p.receiveStock(Inventory::drink(Inventory::WaterSource::Contaminated));
    p.pos.x+=15;
    assert(!world.treatWater(0) && p.sticks==1 && p.rack.sticks==2);
    p.pos=p.site;
    p.collapse=4;
    world.supplyHome(0,true);
    assert(p.sticks && p.rack.sticks==2 && !reported(world,"Fire"));
    p.collapse=0;
    assert(world.treatWater(0));
    assert(!p.sticks && p.drinks.count[int(Inventory::WaterSource::Treated)]==1);
    assert(p.rack.sticks==1 && reported(world,"Fire #1") && reported(world,"boil"));
}

static void blocked(){
    auto held=household();
    auto& cook=held.people[0];
    cook.skills.set(Bucket);
    cook.receiveStock(Inventory::drink(Inventory::WaterSource::Protected));
    assert(held.offerStock(cook.id,{held.people[1].id},Storm::Good::Water,1));
    assert(held.startMeal(cook));
    auto late=cooking(false);
    for(int tick=0;tick<40;++tick){
        // A bucket reaches the scene only after the roof has caught.
        if(late.people[0].project.roof.condition<1 && !late.people[0].water)
            late.people[0].receiveStock(Inventory::drink(Inventory::WaterSource::Rain));
        held.step();
        late.step();
    }
    assert(cook.offer.goods.units==1 && cook.offer.goods.kind==Storm::Good::Water);
    assert(!cook.water && !reported(held,"suppressed"));
    assert(late.people[0].water && !reported(late,"suppressed"));
    assert(reported(late,"warn") && reported(late,"evacuat"));
    assert(late.people[0].project.extension.walls.condition<1);
}

static void neighbours(){
    auto world=cooking(false);
    auto& host=world.people[0];
    auto& helper=world.people[3];
    helper.skills.set(Bucket);
    helper.receiveStock(Inventory::drink(Inventory::WaterSource::Rain));
    helper.pos=host.project.entry(host.site);
    helper.consent=false;
    world.step();
    assert(helper.water && host.project.fire.active());
    helper.consent=true;
    helper.pos.x+=40;
    assert(!world.hears(0,3) && !world.sees(helper,host.site));
    world.step();
    assert(helper.water && host.project.fire.active());
    helper.pos=host.project.local(host.site,3.);
    assert(world.hears(0,3));
    world.step();
    assert(!helper.water && !host.project.fire.active());
    bool credited=false;
    for(auto& e:world.events) if(e.actor==0 && e.other==3 && e.text.find("suppressed")!=std::string::npos) credited=true;
    assert(credited);
    assert(reported(world,"Fire #1 / home 1 / suppressed"));
    assert(!world.hearthHazard(host)); // unresolved damage retains its original incident

    auto team=cooking(false);
    auto& carrier=team.people[0];
    auto& guest=team.people[1];
    carrier.partner=1;
    guest.partner=0;
    carrier.task=guest.task=Lift;
    carrier.source=0;
    team.trees[0].owner=0;
    carrier.until=team.time+60;
    team.step();
    assert(carrier.partner<0 && guest.partner<0 && team.trees[0].owner<0);
    for(int tick=0;tick<10;++tick) team.step();
    assert(carrier.pos.distance(carrier.site)>=Storm::houseRadius+.2);
    assert(guest.pos.distance(carrier.site)>=Storm::houseRadius+.2);
}

static void historical(){
    auto world=household();
    auto& p=world.people[0];
    assert(world.startMeal(p));
    std::stringstream tape;
    tape<<std::setprecision(17)<<"ClearingReplay 7 "<<std::quoted(world.snapshot(30))<<"\n";
    auto input=[&](char verb){
        tape<<verb<<" "<<world.time<<" "<<world.start<<" "<<world.end<<" "<<int(world.weather)
            <<" "<<world.intensity<<" "<<world.phaseIndex<<" "<<Replay::mask(world.controlled)<<" ";
    };
    input('S');
    tape<<"0 0 0\n";
    world.replayBeforeFire=true;
    world.step();
    input('E');
    tape<<std::quoted(world.snapshot(30));
    Storm migrated;
    assert(Replay::play(tape,migrated) && !migrated.replayBeforeFire);
    assert(!reported(migrated,"Fire") && migrated.people[0].rack.sticks==2);
}

static void response(){
    auto attended=cooking(true);
    auto unattended=cooking(false);
    Storm loaded;
    auto& incident=unattended.people[0].project.fire;
    incident.seconds=Storm::Blaze::roofAt;
    incident.phase=Storm::Blaze::Out;
    assert(!loaded.restore(unattended.snapshot()));
    incident.phase=Storm::Blaze::RoofFlame;
    incident.bayDamage=true;
    assert(!loaded.restore(unattended.snapshot()));
    incident.bayDamage=false;
    incident.seconds=0;
    incident.phase=Storm::Blaze::RackFlame;
    assert(loaded.restore(unattended.snapshot()));
    loaded.controlled=unattended.controlled;
    for(int tick=0;tick<40;++tick){
        attended.step();
        unattended.step();
        loaded.step();
    }
    assert(loaded.snapshot()==unattended.snapshot());
    auto& owner=unattended.people[0];
    auto& a=owner.project;
    assert(!attended.people[0].water && !attended.people[0].drinks.count[int(Inventory::WaterSource::Rain)]);
    assert(reported(attended,"suppressed"));
    assert(attended.people[0].project.roof.condition>a.roof.condition);
    assert(attended.people[0].project.extension.walls.condition>a.extension.walls.condition);
    assert(reported(unattended,"warn") && reported(unattended,"evacuat"));
    for(int i:{0,1,2}){
        auto& resident=unattended.people[i];
        assert(resident.pos.distance(owner.site)>=Storm::houseRadius+.2);
        assert(resident.pos.distance(a.bay(owner.site))>=Storm::houseRadius+.2);
        if(i) assert(resident.bed==0);
    }
    assert(unattended.place(0)<0 && unattended.place(2)<0);
    for(int stage=0;stage<4 && owner.patching();++stage){
        owner.sticks=a.plan().patch;
        owner.packWood.add(Oak,owner.sticks);
        owner.pos=a.entry(owner.workSite());
        owner.task=Build;
        const int ticks=a.effort();
        for(int tick=0;tick<ticks;++tick) unattended.advanceBuild(0);
        assert(!owner.sticks);
    }
    assert(!owner.patching() && unattended.place(0)==0 && unattended.place(2)==0);
    assert(reported(unattended,"Main room restored") && reported(unattended,"Bay restored"));
    assert(loaded.restore(unattended.snapshot()));
    assert(reported(loaded,"Fire #1") && reported(loaded,"hearth"));
    for(auto room:{"Main room restored","Bay restored"}){
        bool linked=false;
        for(auto& e:loaded.events)
            if(e.text.find(room)!=std::string::npos && e.text.find("Fire #1")!=std::string::npos) linked=true;
        assert(linked);
    }
    std::puts("Fire PASS: sourced ignition, warning, escape, paid suppression, spread, reload and restoration");
}

int main(){
    prevention();
    boiling();
    blocked();
    neighbours();
    historical();
    response();
}
