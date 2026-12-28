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
    soft.people[0].furniture.set(Roll);
    plain.step();
    soft.step();
    assert(plain.people[0].tired<.8);
    assert(soft.people[0].tired<plain.people[0].tired);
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
    p.project.design=Construction::Lodge;
    camp.retireSite(0,true);
    assert(p.stone==7 && !p.rack.stone && !p.furniture[Rack]);
    assert(!camp.moveStock(0,Good::Stone,false));
}

int main(){
    compareSleep();
    interruptMeal();
    rackTransfers();
    rackCapacity();
    puts("Furnishing checks passed");
}
