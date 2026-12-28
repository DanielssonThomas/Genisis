#include "../Source/Genisis/Storage/Replay.h"
#include <cassert>
#include <cstdio>
using namespace Clearing;

static void furnish(Storm& camp){
    auto& owner=camp.people[0];
    owner.work=180;
    owner.wood=6;
    owner.house=Hut;
    owner.pos=owner.site;
    owner.hunger=owner.thirst=.2;
    owner.tired=.8;
    owner.task=Sleep;
    assert(camp.covered(0));
}

static void compareSleep(){
    Storm plain(731,false,1);
    furnish(plain);
    Storm soft=plain;
    auto& builder=soft.people[0];
    builder.skills.set(Rope);
    builder.fibre=soft.kit[Roll].fibre;
    assert(soft.upgrade(0,Roll));
    for(int tick=0;tick<12;++tick) soft.advanceJob(0);
    assert(builder.furniture[Roll] && !builder.fibre);
    builder.task=Sleep;
    plain.step();
    soft.step();
    assert(plain.people[0].tired<.8);
    assert(soft.people[0].tired<plain.people[0].tired);
}

static void guestSleep(){
    Storm camp(731,false,2);
    furnish(camp);
    auto& host=camp.people[0];
    auto& guest=camp.people[1];
    host.guest=1;
    guest.bed=0;
    guest.pos=host.site;
    guest.task=Sleep;
    assert(camp.place(1)==0 && camp.covered(1));
    auto basic=camp.sleepRecovery(1,0);
    guest.furniture[Roll]=true;
    assert(camp.sleepRecovery(1,0)==basic);
    host.furniture[Roll]=true;
    assert(camp.sleepRecovery(1,0)>basic);
    camp.replayBeforeFurnishings=true;
    assert(camp.sleepRecovery(1,0)==basic);
}

static void returnFittings(){
    Storm camp(731,false,1);
    furnish(camp);
    auto& p=camp.people[0];
    p.skills.set(Fire);
    p.sticks=camp.kit[Hearth].wood;
    p.stone=camp.kit[Hearth].stone;
    p.packWood.add(Oak,p.sticks);
    assert(camp.upgrade(0,Hearth) && !p.sticks && !p.stone);
    p.project.condition=.1;
    camp.advanceJob(0);
    assert(!p.furniture[Hearth] && p.job.type<0);
    assert(p.sticks==camp.kit[Hearth].wood && p.packWood.count[Oak]==p.sticks);
    assert(p.stone==camp.kit[Hearth].stone);
    camp.cancelJob(0);
    assert(p.sticks==camp.kit[Hearth].wood && p.stone==camp.kit[Hearth].stone);
}

static void interruptMeal(){
    Storm camp(731,false,1);
    furnish(camp);
    auto& cook=camp.people[0];
    cook.task=Think;
    cook.skills.set(Meal);
    cook.sticks=cook.provisions=2;
    cook.hunger=.6;
    assert(!camp.canCook(cook));
    cook.furniture.set(Hearth);
    assert(camp.canCook(cook));
    cook.pos.x+=14;
    assert(camp.startMeal(cook));
    assert(!camp.startMeal(cook));
    camp.advanceJob(0);
    assert(cook.job.remaining==9);
    cook.pos=cook.site;
    camp.advanceJob(0);
    cook.furniture.reset(Hearth);
    assert(!camp.canCook(cook));
    for(int tick=0;tick<10;++tick) camp.advanceJob(0);
    assert(cook.job.type<0 && cook.hunger==.6);
    assert(cook.sticks==1 && cook.provisions==1);
}

static void rackTransfers(){
    using Inventory::Good;
    Storm camp(731,false,1);
    furnish(camp);
    auto& owner=camp.people[0];
    owner.task=Think;
    owner.sticks=1;
    owner.packWood.add(Oak,1);
    assert(!camp.moveStock(0,Good::Stick,true));
    owner.furniture.set(Rack);
    owner.pos.x+=10;
    assert(!camp.moveStock(0,Good::Stick,true));
    owner.pos=owner.site;
    assert(camp.commit(0,{"store",int(Good::Stick)},camp.options(0)));
    assert(!owner.sticks && owner.rack.packWood.count[Oak]==1);
    Storm loaded;
    auto old=camp.snapshot(25);
    assert(loaded.restore(old) && loaded.snapshot(25)==old && !loaded.people[0].rack.sticks);
    assert(loaded.restore(camp.snapshot()));
    auto& resident=loaded.people[0];
    for(int tick=0;tick<4;++tick) loaded.advanceJob(0);
    resident.project.condition=.1;
    assert(!loaded.moveStock(0,Good::Stick,false));
    resident.project.condition=1.;
    assert(loaded.commit(0,{"withdraw",int(Good::Stick)},loaded.options(0)));
    assert(!loaded.moveStock(0,Good::Stick,false));
    assert(resident.sticks==1 && resident.packWood.count[Oak]==1);
    assert(!resident.rack.sticks);
    Storm empty;
    assert(empty.restore(loaded.snapshot()));
    assert(!empty.moveStock(0,Good::Stick,false));
    resident.rack.fibre=7;
    auto before=empty.snapshot();
    assert(!empty.restore(loaded.snapshot()) && before==empty.snapshot());
}

static void rackCapacity(){
    using Inventory::Good;
    Storm camp(731,false,1);
    furnish(camp);
    auto& p=camp.people[0];
    p.furniture[Rack]=true;
    p.pack=true;
    p.stone=7;
    for(int k=0;k<6;++k) assert(camp.moveStock(0,Good::Stone,true));
    assert(!camp.moveStock(0,Good::Stone,true) && p.stone==1);
    p.pack=false;
    p.fibre=5;
    p.sticks=1;
    assert(!camp.moveStock(0,Good::Stone,false) && p.rack.stone==6);
    auto before=camp.snapshot();
    assert(!camp.moveStock(0,Good::Food,false) && camp.snapshot()==before);
    p.project.design=Construction::Lodge;
    camp.retireSite(0,true);
    assert(p.stone==7 && !p.rack.stone && !p.furniture[Rack]);
    assert(!p.canCarry(Good::Stone,1));
    Storm recovered;
    assert(recovered.restore(camp.snapshot()) && recovered.people[0].stone==7);
    assert(!camp.moveStock(0,Good::Stone,false));
}

static void reservedStick(){
    using Inventory::Good;
    Storm camp(731,false,2);
    furnish(camp);
    auto& p=camp.people[0];
    p.task=Think;
    p.consent=true;
    p.furniture[Rack]=true;
    p.sticks=1;
    assert(camp.offerStock(p.id,{camp.people[1].id},Good::Stick,1));
    assert(!camp.moveStock(0,Good::Stick,true));
    Storm beforeRacks;
    auto old=camp.snapshot(25);
    assert(beforeRacks.restore(old) && beforeRacks.snapshot(25)==old);
    assert(beforeRacks.people[0].offer.goods.units==1 && !beforeRacks.moveStock(0,Good::Stick,true));
    assert(camp.revokeStock(p.id));
    assert(camp.moveStock(0,Good::Stick,true));
    assert(!camp.moveStock(1,Good::Stick,false));
}

int main(){
    compareSleep();
    guestSleep();
    returnFittings();
    interruptMeal();
    rackTransfers();
    rackCapacity();
    reservedStick();
    puts("Furnishing checks passed");
}
