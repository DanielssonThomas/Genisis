#include "../Source/Genisis/Storage/Replay.h"
#include <cassert>
#include <iostream>

using namespace Clearing;
using Inventory::Good;
using Inventory::FoodGroup;
using Inventory::WaterSource;

static void limitedSupplies(){
    Storm world(731,false,1);
    world.turns=0;
    auto& p=world.people[0];
    p.pos=world.resources[1];
    p.task=Eat;
    p.skills.set(Barrel);
    p.barrel=true;
    world.harvest[Berries]={3,0};
    world.step();
    assert(!world.harvest[Berries].units && p.provisions==2);
    assert(p.intake.grams(FoodGroup::Fruit)==1);
    p.task=Eat;
    world.step();
    assert(p.provisions==1 && p.intake.grams(FoodGroup::Fruit)==2);
    assert(!world.harvest[Berries].units);

    p.pos=world.resources[0];
    p.skills.set(Bucket);
    p.task=Drink;
    p.thirst=.7;
    world.spring={2,0};
    world.step();
    assert(!world.spring.units && p.water==1 && p.intake.safeDrinks==1);
    p.task=Drink;
    world.step();
    assert(!p.water && p.intake.safeDrinks==2);
    p.thirst=.7;
    p.task=Drink;
    world.step();
    assert(p.thirst>.7 && !p.water && p.intake.safeDrinks==2);
    int due=world.spring.ready;
    assert(due>world.time && world.harvest[Berries].ready>0);
    while(world.time<due-1) world.step();
    assert(!world.spring.units);
    p.task=Rest;
    p.thirst=.05;
    for(int tick=0;tick<5;++tick) world.step();
    assert(world.spring.units>0 && world.harvest[Berries].units>0);
}

static void crowdedSpring(){
    Storm world(882,false,30);
    world.turns=0;
    world.spring={0,10};
    for(auto& p:world.people){
        p.pos=world.resources[0];
        p.skills.set(Bucket);
        p.task=Drink;
        p.thirst=.8;
        p.hunger=p.tired=.1;
    }
    for(int tick=0;tick<60 && world.time<50;++tick){
        world.step();
        for(auto& p:world.people) assert(!p.collapse);
    }
    for(auto& p:world.people) assert(p.riverTrips==1 && p.intake.safeDrinks==1);
    assert(!world.spring.units);
}

static void waterSafety(){
    Storm world(731,false,2);
    auto& owner=world.people[0];
    auto& guest=world.people[1];
    owner.pos=guest.pos=guest.site;
    guest.skills.set(Bucket);
    owner.skills.set(Bucket);
    owner.receiveStock(Inventory::drink(WaterSource::Contaminated));
    assert(world.offerStock(owner.id,{guest.id},Good::Water,1));
    assert(world.reserveStock(guest.id,owner.id));
    assert(world.collectStock(guest.id,owner.id));
    assert(!guest.intake.safeDrinks && !owner.water);
    Storm loaded;
    assert(loaded.restore(world.snapshot()));
    auto& recipient=loaded.people[1];
    assert(!loaded.treatWater(1));
    recipient.work=180;
    recipient.wood=6;
    recipient.house=Hut;
    recipient.furniture.set(Hearth);
    recipient.skills.set(Fire);
    recipient.sticks=1;
    recipient.packWood.add(Oak,1);
    assert(loaded.treatWater(1));
    assert(!recipient.sticks && recipient.water==1 && !recipient.intake.safeDrinks);
    recipient.task=Drink;
    loaded.turns=0;
    loaded.step();
    assert(recipient.intake.safeDrinks==1 && !recipient.water);
    assert(!loaded.treatWater(1));
    world.springWaste=true;
    assert(world.springSource()==WaterSource::Contaminated);
    world.springWaste=false;
    assert(world.springSource()==WaterSource::Protected);
    world.biome=Marsh;
    world.resources[0]={0,0};
    world.stormNow();
    assert(world.flooded(world.resources[0]) && world.springSource()==WaterSource::Contaminated);
}

static void diet(){
    Person varied,plain,weak;
    auto feed=[](Person& p,FoodGroup group){
        p.receiveStock(Inventory::serving(group,600));
        p.eatStored(1);
    };
    feed(varied,FoodGroup::Pulses);
    feed(varied,FoodGroup::Fruit);
    feed(plain,FoodGroup::Pulses);
    feed(plain,FoodGroup::Pulses);
    feed(weak,FoodGroup::Fungi);
    feed(weak,FoodGroup::Fruit);
    assert(varied.intake.protein()==14 && varied.intake.varied());
    assert(plain.intake.protein()==26 && !plain.intake.varied());
    assert(weak.intake.protein()==3 && !weak.intake.varied());
    feed(weak,FoodGroup::Fungi);
    feed(weak,FoodGroup::Fungi);
    feed(weak,FoodGroup::Fruit);
    assert(weak.intake.protein()==8 && !weak.intake.varied());
    feed(weak,FoodGroup::Fungi);
    assert(weak.intake.grams(FoodGroup::Fungi)==8 && weak.intake.varied());
    Person old;
    old.provisions=1;
    old.hunger=.7;
    old.eatStored(1);
    assert(!old.hunger && !old.intake.protein() && !old.intake.varied());
}

static void sharedMeal(){
    Storm camp(731,false,2);
    auto& donor=camp.people[0];
    auto& cook=camp.people[1];
    donor.pos=cook.pos=cook.site;
    donor.receiveStock(Inventory::serving(FoodGroup::Pulses,600));
    assert(camp.offerStock(donor.id,{cook.id},Good::Food,1));
    assert(camp.reserveStock(cook.id,donor.id));
    assert(!donor.provisions && !donor.intake.protein());
    Storm copy;
    assert(copy.restore(camp.snapshot()) && copy.snapshot()==camp.snapshot());
    assert(copy.collectStock(cook.id,donor.id));
    assert(!copy.collectStock(cook.id,donor.id));
    auto& recipient=copy.people[1];
    assert(!recipient.intake.protein());
    recipient.work=180;
    recipient.wood=6;
    recipient.house=Hut;
    recipient.furniture.set(Hearth);
    recipient.skills.set(Meal);
    recipient.sticks=1;
    recipient.packWood.add(Oak,1);
    assert(copy.startMeal(recipient));
    assert(!recipient.provisions && !recipient.intake.protein());
    Storm resumed;
    assert(resumed.restore(copy.snapshot()) && resumed.snapshot()==copy.snapshot());
    for(int t=0;t<10;++t) resumed.advanceJob(1);
    assert(resumed.people[1].intake.grams(FoodGroup::Pulses)==13);
    assert(!resumed.people[0].intake.protein());
    auto& interrupted=copy.people[1];
    copy.cancelJob(1);
    assert(!interrupted.intake.protein() && interrupted.cooking==FoodGroup::Unknown);
}

static void coverage(){
    Storm camp(731,false,10);
    camp.turns=0;
    camp.time=210;
    assert(camp.join()==10 && camp.people[10].intake.firstDay==1);
    auto supply=[&](int missed){
        for(int i=0;i<camp.size();++i){
            auto& p=camp.people[i];
            p.hunger=p.thirst=.2;
            if(i==missed) continue;
            p.intake.eat(FoodGroup::Pulses);
            p.intake.eat(FoodGroup::Roots);
            p.intake.drink(WaterSource::Rain);
        }
    };
    supply(0);
    camp.time=720;
    camp.closeSupplyDay();
    assert(camp.coverage.eligible==10 && camp.coverage.covered==9 && camp.coverage.streak==1);
    assert(!camp.people[1].intake.protein());
    Storm reload;
    assert(reload.restore(camp.snapshot()) && reload.snapshot()==camp.snapshot());
    camp=reload;
    supply(0);
    camp.time=1440;
    camp.closeSupplyDay();
    assert(camp.coverage.covered==10 && camp.coverage.repeatedMiss && !camp.coverage.streak);
    supply(1);
    camp.people[2].thirst=.96;
    camp.time=2160;
    camp.closeSupplyDay();
    assert(camp.coverage.covered==9 && !camp.coverage.repeatedMiss && !camp.coverage.streak);
    supply(0);
    camp.people[3].hunger=.96;
    camp.time=2880;
    camp.closeSupplyDay();
    assert(camp.coverage.covered==9 && !camp.coverage.streak);
    for(int day=5;day<=8;++day){
        supply(day%2);
        camp.time=day*720;
        camp.closeSupplyDay();
    }
    assert(camp.coverage.streak==4);
    assert(camp.join()==11 && camp.people[11].intake.firstDay==8);
    camp.people[1].supplies.surplusDays=2;
    camp.time=9*720;
    camp.closeSupplyDay();
    assert(!camp.coverage.streak && !camp.people[1].supplies.surplusDays);
}

static void previousRecording(){
    Storm original(731,false,1);
    original.turns=0;
    auto& p=original.people[0];
    p.skills.set(Bucket);
    p.task=Drink;
    p.pos=original.resources[0];
    original.springWaste=true;
    std::stringstream tape;
    tape<<std::setprecision(17)<<"ClearingReplay 7 "<<std::quoted(original.snapshot(29))<<"\n";
    auto input=[&](char verb){
        tape<<verb<<" "<<original.time<<" "<<original.start<<" "<<original.end<<" "<<int(original.weather)
            <<" "<<original.intensity<<" "<<original.phaseIndex<<" 0 ";
    };
    input('S');
    tape<<"0 0 0\n";
    original.replayBeforeNutrition=true;
    original.step();
    input('E');
    tape<<std::quoted(original.snapshot(29));
    Storm resumed;
    assert(Replay::play(tape,resumed) && !resumed.replayBeforeNutrition);
    assert(resumed.people[0].water==2 && !resumed.people[0].intake.safeDrinks);
    Storm migrated;
    assert(original.time==1 && migrated.restore(original.snapshot(29)));
    assert(migrated.people[0].intake.firstDay==0 && !migrated.people[0].intake.safeDrinks);
    original.time=210;
    assert(migrated.restore(original.snapshot(29)) && migrated.people[0].intake.firstDay==1);
    assert(migrated.people[0].drinks.first()==WaterSource::Unknown);
    migrated.people[0].drinks.add(WaterSource::Rain,3);
    auto before=resumed.snapshot();
    assert(!resumed.restore(migrated.snapshot()) && resumed.snapshot()==before);
}

static void offlineSurplus(){
    Storm gathered(731,false,1,Marsh);
    auto& worker=gathered.people[0];
    worker.pos=worker.site;
    worker.work=180;
    worker.wood=6;
    worker.house=Hut;
    worker.skills.set(Bucket);
    worker.skills.set(Barrel);
    worker.barrel=true;
    worker.known.set();
    gathered.turns=0;
    Storm farmed=gathered;
    farmed.people[0].skills.set(Farming);
    Storm loaded;
    for(int tick=0;tick<2880;++tick){
        if(tick==1600) assert(loaded.restore(farmed.snapshot()));
        gathered.step();
        farmed.step();
        if(tick==2158 || tick==2878){
            auto& farmer=farmed.people[0];
            auto& day=farmer.supplies;
            assert(day.grown>day.eaten && day.collected>day.drunk);
            assert(farmer.intake.varied() && farmer.intake.safeDrinks);
            assert(farmer.water && farmer.provisions);
        }
        if(tick>=1600) loaded.step();
    }
    assert(farmed.snapshot()==loaded.snapshot());
    auto& baseline=gathered.people[0].supplies;
    auto& garden=farmed.people[0].supplies;
    std::cout<<"Food and water work seconds, gathering "<<baseline.work
             <<", farming and rain "<<garden.work<<", surplus days "<<garden.surplusDays<<"\n";
    assert(garden.surplusDays>=2 && garden.work<baseline.work);
    assert(!farmed.people[0].collapse && !gathered.people[0].collapse);
}

static void independentHarvests(){
    Storm world(731,false,2);
    auto& owner=world.people[0];
    auto& receiver=world.people[1];
    owner.pos=receiver.pos={};
    const int expiry=world.time+20;
    owner.receiveStock(Inventory::serving(FoodGroup::Fruit,expiry+300,2));
    owner.receiveStock(Inventory::serving(FoodGroup::Roots,expiry,2));
    assert(world.offerStock(1,{2},Good::Food,3) && world.reserveStock(2,1));
    Storm loaded;
    assert(loaded.restore(world.snapshot()));
    assert(loaded.collectStock(2,1));
    Storm again;
    assert(again.restore(loaded.snapshot()) && !again.collectStock(2,1));
    auto& recipient=again.people[1];
    recipient.receiveStock(again.people[0].takeStock(Good::Food,1));
    recipient.tendStores(expiry,false);
    assert(recipient.provisions==2 && recipient.foodExpiry==expiry+300);
    assert(recipient.food.first()==FoodGroup::Fruit);
    auto& fruit=world.people[0].offer.goods.lots.back();
    fruit.plant=world.productSpecies(Berries);
    fruit.harvested=world.time;
    fruit.preparation=Preparation::Fresh;
    assert(fruit.plant!=PlantSpecies::Unknown);
    assert(loaded.restore(world.snapshot()));
    assert(loaded.people[0].offer.goods.lots.back().plant==fruit.plant);
    loaded.time=expiry;
    loaded.tendOffer(loaded.people[0]);
    assert(!loaded.people[0].offer.goods.units && loaded.people[0].provisions==2);
    assert(loaded.people[0].foodExpiry==expiry+300);
    assert(loaded.people[0].lots.back().plant==fruit.plant);
    assert(loaded.dropStock(1,Good::Food,2) && loaded.pickUpStock(1,Good::Food,1));
    assert(loaded.people[0].deposits[0].goods.lots[0].plant==fruit.plant);
    auto& placed=loaded.people[0].deposits[0].goods.lots[0];
    assert(placed.harvested==world.time && placed.preparation==Preparation::Fresh);
    Storm migrated;
    assert(migrated.restore(world.snapshot(51)));
    assert(migrated.people[0].provisions==1 && migrated.people[0].offer.goods.units==3);
    assert(migrated.people[0].offer.goods.expiry==expiry);
    assert(migrated.people[0].lots.front().harvested==-1);
    assert(migrated.restore(migrated.snapshot()) && migrated.ownedStock(1,Good::Food)==4);
    receiver.skills.set(Barrel);
    receiver.gatherFood(world.time);
    assert(receiver.provisions==1);
}

int main(){
    independentHarvests();
    limitedSupplies();
    crowdedSpring();
    waterSafety();
    diet();
    sharedMeal();
    coverage();
    previousRecording();
    offlineSurplus();
}
