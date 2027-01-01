#include "../Source/Genisis/Storage/Replay.h"
#include "../Source/Genisis/Environment/FishingReview.h"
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

static void equalPortions(){
    Person fruit,pulses;
    fruit.hunger=pulses.hunger=1.35;
    fruit.receiveStock(Inventory::serving(FoodGroup::Fruit,600));
    pulses.receiveStock(Inventory::serving(FoodGroup::Pulses,600));
    fruit.eatStored(1);
    pulses.eatStored(1);
    assert(fruit.hunger>pulses.hunger);
    assert(fruit.intake.kcal==27 && pulses.intake.kcal==170);
    Person dried;
    dried.hunger=1.35;
    dried.receiveStock(Inventory::serving(FoodGroup::Fruit,600,1,PlantSpecies::Blackberry,0,Preparation::Dried));
    dried.eatStored(1);
    assert(dried.intake.kcal==24 && dried.intake.protein()==1 && dried.hunger>fruit.hunger);
    Person guest;
    guest.hunger=1.35;
    guest.eatFrom(dried,1);
    assert(guest.intake.recent.empty() && guest.hunger==1.35);
    assert(fruit.intake.protein()==1 && pulses.intake.protein()==13);

    Storm camp(731,false,2);
    camp.turns=0;
    for(auto& diner:camp.people){
        diner.hunger=.9;
        diner.thirst=diner.tired=.1;
        diner.task=Eat;
    }
    auto& berries=camp.people[0];
    auto& fungi=camp.people[1];
    berries.receiveStock(Inventory::serving(FoodGroup::Fruit,600));
    fungi.receiveStock(Inventory::serving(FoodGroup::Fungi,600));
    camp.step();
    assert(!berries.hunger && fungi.hunger>.56 && fungi.hunger<.59);
    assert(berries.intake.kcal==27 && berries.intake.protein()==1);
    assert(fungi.intake.kcal==12 && fungi.intake.protein()==2);
    assert(berries.supplies.eaten==1 && fungi.supplies.eaten==1);
}

static void seasoning(){
    Storm world(731,false,1);
    world.settle();
    auto& p=world.people[0];
    p.discover(Meal);
    p.pos=world.productSite(Herbs);
    p.task=Think;
    world.harvest[Herbs]={1,0};
    auto plain=world;
    auto tired=p.tired;
    assert(world.commit(0,{"season"},world.options(0)));
    assert(p.seasoning && !world.harvest[Herbs].units && !world.canSeason(0));
    assert(tired==p.tired && p.intake.recent.empty() && !p.intake.kcal);
    Storm loaded;
    assert(loaded.restore(world.snapshot()));
    auto& seasoned=loaded.people[0];
    auto& control=plain.people[0];
    for(auto* eater:{&seasoned,&control}){
        eater->mood=.3;
        eater->hunger=1.1;
        eater->consumeFood(FoodGroup::Fungi,Preparation::FireCooked);
    }
    assert(!seasoned.seasoning && seasoned.intake.recent.back().seasoned);
    assert(seasoned.mood>control.mood && seasoned.intake.morale()>control.intake.morale());
    assert(seasoned.intake.kcal==control.intake.kcal && seasoned.intake.protein()==control.intake.protein());
    assert(seasoned.hunger==control.hunger && seasoned.supplies.eaten==1);
    for(int i=0;i<4;++i) seasoned.consumeFood(FoodGroup::Fungi,Preparation::FireCooked);
    assert(!seasoned.intake.varied() && seasoned.intake.protein()==10 && seasoned.intake.recent.size()==4);
    for(auto& meal:seasoned.intake.recent) assert(!meal.seasoned);
    seasoned.consumeFood(FoodGroup::Fruit);
    assert(seasoned.intake.varied());
    Storm copy;
    assert(copy.restore(loaded.snapshot()) && copy.snapshot()==loaded.snapshot());
    assert(copy.people[0].intake.varied() && copy.people[0].intake.kcal==82);
    auto before=copy.snapshot();
    loaded.people[0].intake.recent.back().seasoned=true;
    assert(!copy.restore(loaded.snapshot()) && copy.snapshot()==before);
    copy.time=720;
    copy.closeSupplyDay();
    assert(!copy.people[0].intake.kcal && copy.people[0].intake.recent.empty());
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
    assert(resumed.people[1].intake.kcal==162 && resumed.people[1].supplies.eaten==1);
    assert(resumed.people[1].intake.recent.back().hot);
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

static void tendedPlots(){
    Storm world(731,false,1,Forest);
    world.settle();
    world.time=420;
    world.explored.set();
    world.end=world.start;
    auto& p=world.people[0];
    p.skills.set(Farming);
    p.skills.set(Barrel);
    p.barrel=true;
    p.receiveStock(Inventory::drink(WaterSource::Protected,2));
    // Two seed-731 plots on the same clear spring afternoon.
    Point dry{469,391},wet{469,469};
    assert(world.cropFits(Crop::Peas,dry) && !world.cropFits(Crop::Taro,dry));
    assert(dry.distance(wet)>0 && world.cropFits(Crop::Peas,dry));
    assert(!world.cropFits(Crop::Peas,wet) && world.cropFits(Crop::Taro,wet));
    world.time=Storm::yearSeconds*3/4;
    assert(!world.cropFits(Crop::Peas,dry) && !world.cropFits(Crop::Taro,wet));
    world.time=420;
    p.site={dry.x-2,dry.y};
    p.pos=p.site;
    p.wood=6;
    p.house=Hut;
    p.work=180;
    p.skills.set(Bucket);
    p.known.set();
    p.skills.reset(Farming);
    assert(!world.tendGarden(0) && p.water==2);
    p.skills.set(Farming);
    // Idle farming is routine home work, including between provider decisions.
    auto routine=world;
    routine.controlled[0]=true;
    routine.people[0].task=Think;
    routine.turns=0;
    auto classic=routine;
    classic.terrainVersion=1;
    assert(!classic.ecology() && routine.shelter(0).capacity && classic.shelter(0).capacity);
    auto pending=routine;
    pending.waiting[0]=true;
    pending.step();
    assert(!pending.people[0].garden.labor && pending.people[0].water==2);
    const bool dispatched=routine.boundary(0);
    routine.step();
    classic.step();
    const bool planted=routine.people[0].garden.labor==1 && routine.people[0].water==1;
    const bool harvested=classic.people[0].provisions && classic.people[0].water==1;
    if(!planted || !harvested)
        std::cerr<<"Provider planted "<<planted<<", classic harvested "<<harvested<<std::endl;
    assert(planted && harvested);
    assert(!dispatched);
    for(int tick=0;tick<7 && !routine.people[0].garden.ripeAt;++tick){
        assert(!routine.boundary(0) && routine.people[0].garden.labor<7);
        routine.step();
    }
    assert(routine.people[0].garden.ripeAt && routine.boundary(0));
    routine.time=routine.people[0].garden.ripeAt;
    assert(!routine.boundary(0));
    routine.step();
    assert(routine.people[0].supplies.grown && routine.people[0].water==1);
    auto alternative=world;
    auto& grower=alternative.people[0];
    grower.site=grower.pos={wet.x-2,wet.y};
    assert(alternative.tendGarden(0) && grower.garden.crop==Crop::Taro);
    auto denied=world;
    denied.titles[0].holders.clear();
    assert(!denied.tendGarden(0) && denied.people[0].water==2);
    assert(world.tendGarden(0) && p.water==1 && !p.provisions && p.garden.labor==1);
    const int manual=p.garden.required;
    p.garden.practice=4;
    assert(world.chooseGarden(p).required<manual);
    p.garden={};
    p.receiveStock(Inventory::drink(WaterSource::Protected));
    p.sticks=1;
    p.packWood.add(Oak,1);
    assert(world.tendGarden(0) && !p.sticks && p.garden.required<manual);
    while(!p.garden.ripeAt){
        ++world.time;
        assert(world.tendGarden(0));
    }
    assert(!p.provisions && p.garden.practice && p.supplies.work==p.garden.labor+1);
    world.time+=50;
    Storm resumed;
    assert(resumed.restore(world.snapshot()) && resumed.snapshot()==world.snapshot());
    Storm migrated;
    assert(migrated.restore(world.snapshot(54)) && !migrated.people[0].garden.ripeAt);
    migrated.replayInventory(54);
    migrated.supplyHome(0,true);
    assert(migrated.people[0].provisions==5 && !migrated.people[0].garden.ripeAt);
    auto& copy=resumed.people[0];
    assert(!resumed.tendGarden(0) && !copy.provisions && copy.water==1);
    world.time=resumed.time=copy.garden.ripeAt;
    assert(world.tendGarden(0) && resumed.tendGarden(0));
    assert(copy.provisions>0 && copy.provisions<=5 && !copy.garden.ripeAt);
    assert(copy.lots.front().harvested==resumed.time && copy.supplies.grown==copy.provisions);
    assert(copy.lots.front().plant==PlantSpecies::Pea && copy.lots.back().plant==PlantSpecies::Turnip);
    assert(migrated.restore(resumed.snapshot()) && migrated.snapshot()==resumed.snapshot());
    auto saved=resumed.snapshot();
    assert(saved==world.snapshot() && !resumed.tendGarden(0) && resumed.snapshot()==saved);
    copy.garden.practice=-1;
    assert(!world.restore(resumed.snapshot()) && world.snapshot()==saved);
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

static void earlierMealReplay(){
    Storm world(731,false,1);
    world.turns=0;
    auto& p=world.people[0];
    p.hunger=1.09;
    p.thirst=p.tired=.1;
    p.task=Eat;
    p.receiveStock(Inventory::serving(FoodGroup::Fruit,600));
    std::stringstream tape;
    tape<<std::setprecision(17)<<"ClearingReplay 8 "<<std::quoted(world.snapshot(61))<<"\n";
    auto frame=[&](char verb){
        tape<<verb<<" "<<world.time<<" "<<world.start<<" "<<world.end<<" "<<int(world.weather)
            <<" "<<world.intensity<<" "<<world.phaseIndex<<" 0 ";
    };
    frame('S');
    tape<<"0 0 0\n";
    world.replayInventory(61);
    world.step();
    assert(!p.hunger && p.intake.protein()==1 && !p.intake.kcal);
    frame('E');
    tape<<std::quoted(world.snapshot(61));
    Storm resumed;
    assert(Replay::play(tape,resumed) && !resumed.people[0].historicalMeals);
    auto& migrated=resumed.people[0];
    assert(migrated.intake.protein()==1 && migrated.intake.recent.empty());
    migrated.consumeFood(FoodGroup::Pulses);
    assert(migrated.intake.varied() && migrated.intake.kcal==170);
}

static void shoreCatch(){
    for(int k=0;k<2;++k){
        auto camp=FishingReview::opening(k);
        auto& hungry=camp.people[0];
        hungry.pos.y-=3;
        camp.facing[0]=1.57;
        hungry.hunger=.93;
        assert(camp.fishingSite(hungry)==k);
        for(int tick=0;tick<18 && !hungry.intake.grams(FoodGroup::Fish);++tick) camp.step();
        assert(hungry.rod && hungry.intake.grams(FoodGroup::Fish)==18 && hungry.hunger<.9);
        assert(camp.shoals[k].units==fishKinds[k].capacity-1 && !hungry.collapse);
        auto review=FishingReview::opening(k);
        for(int tick=0;tick<=fishKinds[k].practice;++tick) assert(FishingReview::cast(review));
        assert(FishingReview::storeAndReload(review,k));
    }
    for(int seed:{731,473,882,97,1907}){
        Storm valley(seed,false,1,Forest,false,Storm::ContinentalTerrain);
        auto bank=valley.fishingBank(1);
        assert(valley.reachable(bank) && valley.terrain().riverDistance(bank.x,bank.y)>2.8);
        assert(valley.terrain().riverDistance(bank.x,bank.y+1)<2.8);
        assert(valley.lakeBank(valley.fishingBank(0))>0 && valley.lakeBank(valley.fishingBank(0))<1);
    }
    Storm world(731,false,1);
    world.turns=0;
    auto& p=world.people[0];
    world.settle();
    p.pos=world.fishingBank(0);
    p.task=Eat;
    p.discover(Rope);
    p.sticks=p.fibre=1;
    p.hunger=.7;
    world.step();
    assert(p.rod && !p.sticks && !p.fibre && !p.casts && !p.provisions);
    assert(world.shoals[0].units==fishKinds[0].capacity);
    auto far=world;
    auto& scout=far.people[0];
    scout.pos={100,100};
    assert(far.fishingSite(scout)<0 && far.viewData(0).find("rising fish")==std::string::npos);
    far.die(0,Person::OldAge);
    assert(scout.rod && !scout.sticks);
    Storm earlier;
    assert(earlier.restore(world.snapshot(64)) && !earlier.people[0].rod);
    world.replayInventory(64);
    assert(world.fishingSite(p)<0);
    world.replayInventory(Storm::CurrentSchema);

    for(int k=0;k<2;++k){
        auto site=world;
        auto& angler=site.people[0];
        angler.pos=site.fishingBank(k);
        angler.task=Eat;
        angler.casts=fishKinds[k].practice-1;
        auto novice=site,missing=site;
        novice.people[0].casts=0;
        missing.people[0].rod=false;
        assert(missing.fishingSite(missing.people[0])<0);
        novice.step();
        assert(novice.people[0].casts==1 && !novice.people[0].provisions);
        assert(novice.shoals[k].units==fishKinds[k].capacity);
        site.step();
        assert(angler.provisions==1 && angler.lots.size()==1);
        auto caught=angler.lots.front();
        assert(caught.group==FoodGroup::Fish && caught.fish==k && caught.harvested==site.time);
        assert(std::string(caught.name())==(k?"Brown trout":"Lake perch"));
        assert(site.shoals[k].units==fishKinds[k].capacity-1);
        assert(site.shoals[1-k].units==fishKinds[1-k].capacity);
        assert(site.dropStock(1,Good::Food,1));
        Storm loaded;
        assert(loaded.restore(site.snapshot()));
        auto& owner=loaded.people[0];
        assert(owner.rod && owner.casts==angler.casts && !owner.provisions);
        assert(loaded.shoals[k].ready==site.shoals[k].ready);
        assert(loaded.pickUpStock(1,Good::Food,1));
        assert(owner.lots.front().fish==k && owner.lots.front().expiry==caught.expiry);
        owner.task=Eat;
        loaded.step();
        assert(!owner.provisions && owner.intake.grams(FoodGroup::Fish)==18);
        assert(loaded.shoals[k].units==fishKinds[k].capacity-1);
        angler.pos={};
        site.castLine(0,k);
        assert(!angler.provisions && angler.casts==fishKinds[k].practice);
        angler.pos=site.fishingBank(k);
        site.shoals[k].units=0;
        site.castLine(0,k);
        assert(!angler.provisions);
        site.time=Storm::yearSeconds*3/4;
        site.renewFish();
        assert(!site.shoals[k].units);
        site.shoals[k].units=1;
        site.castLine(0,k);
        assert(!angler.provisions && site.shoals[k].units==1);
        site.time=Storm::yearSeconds+300;
        site.renewFish();
        site.renewFish();
        assert(site.shoals[k].units==2);
    }
}

int main(){
    shoreCatch();
    earlierMealReplay();
    tendedPlots();
    independentHarvests();
    limitedSupplies();
    crowdedSpring();
    waterSafety();
    diet();
    equalPortions();
    seasoning();
    sharedMeal();
    coverage();
    previousRecording();
    offlineSurplus();
}
