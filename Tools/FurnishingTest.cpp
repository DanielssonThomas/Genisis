#include "../Source/Genisis/Storage/Replay.h"
#include <algorithm>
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

static void kitchenStew(){
    using namespace Inventory;
    Storm camp(731,false,2);
    furnish(camp);
    auto& p=camp.people[0];
    p.task=Think;
    p.skills.set(Meal);
    p.furniture.set(Hearth);
    p.metalworking=true;
    p.bronze=10;
    ++p.smelts;
    ++camp.freshBatches;
    camp.history.batches.push_back({camp.time,0});
    camp.deposits[0].units-=9;
    --camp.deposits[1].units;
    p.sticks=1;
    p.packWood.add(Oak,1);
    p.thirst=p.tired=.1;
    p.hunger=.7;
    p.receiveStock(serving(FoodGroup::Roots,110,1,PlantSpecies::Turnip,0));
    p.receiveStock(serving(FoodGroup::Pulses,180,1,PlantSpecies::Pea,0));
    Storm old;
    assert(old.loadRoster(camp.snapshot(66),nullptr,PublicPopulation,true) && old.startMeal(old.people[0]) && !old.people[0].simmering);
    Storm learner=camp;
    learner.people[0].skills.reset(Meal);
    assert(!learner.startMeal(learner.people[0]));
    Storm untrained=camp;
    untrained.people[0].metalworking=false;
    assert(untrained.startMeal(untrained.people[0]) && !untrained.people[0].simmering);
    Storm noMetal=camp;
    noMetal.people[0].bronze=0;
    assert(noMetal.startMeal(noMetal.people[0]) && !noMetal.people[0].simmering);
    assert(camp.pursue(0) && !camp.modelDecisions);
    assert(p.simmering && p.reason=="Simmer roots and pulses");
    Storm interrupted=camp;
    auto& owner=interrupted.people[0];
    owner.furniture.reset(Hearth);
    interrupted.advanceJob(0);
    assert(!owner.simmering && owner.job.type<0 && owner.provisions==2 && owner.sticks==1);
    assert(owner.bronze==10 && !owner.bronzePot && !owner.intake.kcal);
    camp.advanceJob(0);
    Storm loaded;
    assert(loaded.restore(camp.snapshot()));
    auto& cook=loaded.people[0];
    for(int tick=0;tick<10;++tick) loaded.advanceJob(0);
    assert(cook.bronze==9 && cook.bronzePot && !cook.sticks && cook.provisions==1 && cook.supplies.eaten==1);
    assert(cook.intake.kcal==136 && cook.intake.protein()==7.5 && cook.intake.recent.back().stale);
    assert(cook.intake.recent.back().preparation==Preparation::Stewed && cook.intake.recent.back().hot);
    assert(std::abs(cook.hunger-.35)<1.e-8);
    assert(cook.lots.front().expiry==110);
    assert(cook.lots.front().plant==PlantSpecies::Unknown && cook.lots.front().harvested==0);
    assert(cook.lots.front().preparation==Preparation::Stewed && cook.lots.front().group==FoodGroup::Stew);
    assert(cook.food.count[int(FoodGroup::Stew)]==1 && !cook.food.count[int(FoodGroup::Roots)] &&
           !cook.food.count[int(FoodGroup::Pulses)]);
    assert(cook.intake.grams(FoodGroup::Roots)==1 && cook.intake.grams(FoodGroup::Pulses)==6.5);
    assert(!cook.intake.varied() && loaded.snapshot(66).empty());
    auto reheated=loaded;
    auto& diner=reheated.people[0];
    diner.sticks=1;
    diner.packWood.add(Oak,1);
    assert(reheated.startMeal(diner) && !diner.simmering);
    for(int tick=0;tick<9;++tick) reheated.advanceJob(0);
    assert(diner.intake.kcal==272 && diner.intake.recent.back().preparation==Preparation::Stewed);
    auto shared=loaded;
    auto& guest=shared.people[1];
    guest.receiveStock(shared.people[0].takeStock(Good::Food,1));
    Storm dinerWorld;
    assert(dinerWorld.restore(shared.snapshot()));
    auto& recipient=dinerWorld.people[1];
    recipient.eatStored(dinerWorld.time);
    assert(recipient.intake.kcal==136 && recipient.intake.protein()==7.5);
    assert(recipient.intake.grams(FoodGroup::Pulses)==6.5 && recipient.intake.grams(FoodGroup::Roots)==1);
    assert(!recipient.intake.varied() && !recipient.bronzePot && dinerWorld.people[0].bronzePot);
    assert(dinerWorld.people[0].intake.kcal==136 && !dinerWorld.people[0].provisions);
    Storm finished;
    assert(finished.restore(loaded.snapshot()) && finished.snapshot()==loaded.snapshot());
    assert(finished.people[0].bronzePot);
    auto inconsistent=finished;
    inconsistent.people[0].food.count[int(FoodGroup::Roots)]=1;
    assert(!inconsistent.restore(inconsistent.snapshot()));
    finished.people[0].bronzePot=false;
    assert(!loaded.restore(finished.snapshot()));
    assert(loaded.people[0].bronzePot && loaded.people[0].provisions==1);
    cook.eatStored(loaded.time);
    assert(cook.intake.kcal==272 && cook.intake.protein()==15 && !cook.provisions);
    assert(cook.intake.grams(FoodGroup::Pulses)==13 && cook.intake.grams(FoodGroup::Roots)==2);
    assert(cook.supplies.eaten==2 && cook.intake.recent.size()==2 && cook.intake.varied());
    cook.receiveStock(serving(FoodGroup::Roots,210,2,PlantSpecies::Turnip,0));
    cook.receiveStock(serving(FoodGroup::Pulses,240,2,PlantSpecies::Pea,0));
    cook.sticks=1;
    cook.packWood.add(Oak,1);
    cook.mealAt=0;
    cook.hunger=.6;
    cook.tired=.1;
    cook.nextTalk=loaded.time+10;
    assert(loaded.pursue(0) && cook.simmering && !loaded.modelDecisions);
    for(int tick=0;tick<9;++tick) loaded.advanceJob(0);
    assert(cook.bronze==9 && cook.provisions==3 && cook.lots.size()==3);
    assert(cook.food.count[int(FoodGroup::Roots)]==1 && cook.food.count[int(FoodGroup::Pulses)]==1);
    assert(std::count_if(cook.lots.begin(),cook.lots.end(),[](auto& lot){
        return lot.preparation==Preparation::Stewed && lot.units==1;
    })==1);
    assert(finished.restore(loaded.snapshot()));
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
    cook.foodExpiry=camp.time+1;
    ++camp.time;
    assert(!camp.startMeal(cook) && cook.sticks==2 && cook.provisions==2);
    cook.foodExpiry=0;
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

static void sharedGranary(){
    using Inventory::Good;
    Storm camp(731,false,3);
    furnish(camp);
    auto& host=camp.people[0];
    auto& farmer=camp.people[1];
    host.task=farmer.task=Think;
    host.furniture.set(Rack);
    farmer.pos=host.site;
    farmer.receiveStock(Inventory::serving(Inventory::FoodGroup::Roots,400,2));
    const auto legacy=camp.snapshot(57);
    Storm loaded;
    assert(loaded.restore(legacy) && loaded.snapshot(57)==legacy);
    loaded.replayInventory(57);
    assert(loaded.grantSite(0,0,{1},Storm::UseSite|Storm::Extract));
    assert(!loaded.moveHarvest(1,0,true));
    loaded.replayInventory(Storm::CurrentSchema);
    assert(loaded.moveHarvest(1,0,true));
    auto offered=[&](const char* action){
        auto choices=camp.menu(1);
        return std::find(choices.begin(),choices.end(),Storm::Choice{action,1})!=choices.end();
    };
    assert(!offered("deposit-harvest"));
    camp.people[2].pos=host.site;
    camp.controlled.fill(true);
    assert(camp.commit(0,{"grant-use",2},camp.options(0)));
    assert(camp.commit(1,{"accept",1},camp.options(1)));
    for(int tick=0;tick<4;++tick) camp.advanceJob(1);
    assert(offered("deposit-harvest"));
    assert(camp.commit(1,{"deposit-harvest",1},camp.options(1)));
    assert(camp.commit(1,{"deposit-harvest",1},camp.options(1)));
    assert(host.granary.size()==1 && host.granary.front().goods.lots.size()==1);
    auto& neighbour=camp.people[2];
    neighbour.task=Think;
    neighbour.pos=host.site;
    neighbour.receiveStock(Inventory::serving(Inventory::FoodGroup::Fruit,390));
    assert(camp.grantSite(0,0,{2},Storm::UseSite|Storm::Extract));
    assert(camp.commit(2,{"deposit-harvest",1},camp.options(2)));
    assert(host.granary.size()==2 && camp.freeRack(host)==3);
    assert(!farmer.provisions && !host.rack.provisions && !offered("retrieve-harvest"));
    host.rack.stone=3;
    host.receiveStock(Inventory::serving(Inventory::FoodGroup::Fruit,500));
    assert(!camp.moveMeal(0,0,true) && !camp.moveMeal(0,0,false));
    assert(camp.commit(0,{"grant-extraction",2},camp.options(0)));
    assert(camp.commit(1,{"accept",1},camp.options(1)));
    for(int tick=0;tick<4;++tick) camp.advanceJob(1);
    assert(offered("retrieve-harvest"));
    // Record the same menu commands the decision layer journals. The stale
    // withdrawal itself must not appear as a successful decision on tape.
    {
        Storm replay,source=camp;
        std::stringstream tape;
        tape<<std::setprecision(17)<<"ClearingReplay 8 "<<std::quoted(source.snapshot())<<'\n';
        auto header=[&](char verb){
            tape<<verb<<' '<<source.time<<' '<<source.start<<' '<<source.end<<' '<<int(source.weather)
                <<' '<<source.intensity<<' '<<source.phaseIndex<<' '<<Replay::mask(source.controlled)<<' ';
        };
        auto act=[&](int actor,Storm::Choice choice){
            header('C');
            tape<<actor<<' '<<std::quoted(choice.action)<<' '<<choice.target<<" \"Granary\" \"\" 0 0 0 \"\" \"\"\n";
            source.observe(source.people[actor]);
            assert(source.commit(actor,choice,source.options(actor)));
            source.recordReflection(actor,choice.action,"");
            source.decision(actor,"Local","Granary");
        };
        act(2,{"retrieve-harvest",1});
        act(0,{"revoke-extraction",2});
        act(1,{"dispute-extraction",1});
        header('E');
        tape<<std::quoted(source.snapshot());
        assert(Replay::play(tape,replay));
        assert(replay.snapshot()==source.snapshot() && replay.granaryUnits(1,0)==2 && replay.people[2].provisions==1);
    }
    const auto pending=camp.options(1);
    const auto checkpoint=camp.snapshot();
    assert(loaded.restore(checkpoint) && loaded.snapshot()==checkpoint);
    for(auto* world:{&camp,&loaded}){
        assert(world->commit(0,{"revoke-extraction",2},world->options(0)));
        assert(world->permits(0,1,Storm::UseSite) && !world->permits(0,1,Storm::Extract));
        assert(!world->commit(1,{"retrieve-harvest",1},pending));
        assert(!world->moveHarvest(1,0,false));
        assert(world->commit(1,{"dispute-extraction",1},world->options(1)));
        assert(world->events.back().topic==Storm::Refused && world->events.back().actor==1);
        assert(world->granaryUnits(1,0)==2 && world->granaryUnits(2,0)==1);
        assert(!world->people[1].provisions && world->people[0].provisions==1);
        assert(world->grantSite(0,0,{1},Storm::Extract));
        const auto approved=world->options(1);
        assert(world->commit(1,{"retrieve-harvest",1},approved));
        assert(!world->commit(1,{"retrieve-harvest",1},approved));
        assert(world->people[1].provisions==1 && world->people[1].foodExpiry==400);
        assert(world->people[0].rack.stone==3 && world->granaryUnits(1,0)==1);
        assert(world->moveHarvest(2,0,false) && world->people[2].foodExpiry==390);
        assert(!world->moveHarvest(2,0,false) && world->granaryUnits(1,0)==1);
    }
    assert(camp.snapshot()==loaded.snapshot());
    assert(!camp.snapshot().empty() && camp.snapshot(57).empty());
    Storm malformed=loaded;
    malformed.people[0].granary.front().owner=malformed.size();
    assert(!loaded.restore(malformed.snapshot()) && loaded.snapshot()==camp.snapshot());
    malformed=loaded;
    malformed.people[0].rack.stone=6;
    assert(!loaded.restore(malformed.snapshot()) && loaded.snapshot()==camp.snapshot());
    assert(loaded.leave(0));
    assert(!loaded.moveHarvest(1,0,false));
    loaded.time=400;
    loaded.step();
    assert(!loaded.granaryUnits(1,0) && loaded.people[1].wastedFood>=1);
    host.project.design=Construction::Lodge;
    camp.retireSite(0,false);
    assert(host.granary.empty() && farmer.provisions==1 && host.provisions==1);
    assert(camp.pickUpStock(2,Good::Food,1) && farmer.provisions==2);
}

static void granaryPlan(){
    Storm camp(731,false,2);
    camp.settle();
    furnish(camp);
    camp.turns=0;
    camp.leader=0;
    camp.controlled.fill(true);
    auto& host=camp.people[0];
    auto& farmer=camp.people[1];
    host.furniture.set(Rack);
    farmer.pos=host.pos=host.site;
    host.task=farmer.task=Think;
    farmer.trust=1;
    farmer.hunger=farmer.thirst=farmer.tired=0;
    host.tired=0;
    farmer.receiveStock(Inventory::serving(Inventory::FoodGroup::Fruit,600,2));
    assert(camp.grantSite(0,0,{1},Storm::UseSite|Storm::Extract));
    auto choices=camp.menu(0);
    auto plan=std::find_if(choices.begin(),choices.end(),[](auto& c){return c.action.starts_with("party-granary-");});
    assert(plan!=choices.end() && camp.commit(0,*plan,camp.options(0)));
    assert(camp.scheduled(1) && farmer.task==Walk);
    camp.controlled.fill(false);
    auto before=camp.snapshot();
    Storm loaded;
    assert(loaded.restore(before) && loaded.snapshot()==before);
    Storm interrupted=loaded;
    interrupted.titles.at(0).grants.front().until=interrupted.time+1;
    interrupted.step();
    assert(!interrupted.granaryUnits(1,0) && interrupted.people[1].provisions==2);
    for(auto* world:{&camp,&loaded}){
        world->step();
        assert(world->granaryUnits(1,0)==1 && world->people[1].provisions==1 && !world->scheduled(1));
        world->step();
        assert(world->granaryUnits(1,0)==1);
    }
    assert(camp.snapshot()==loaded.snapshot());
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

static Storm openLodge(int residents=1){
    Storm camp(97,false,residents);
    camp.settle();
    camp.turns=0;
    camp.beasts.clear();
    auto& p=camp.people[0];
    p.task=Think;
    p.thirst=p.hunger=p.wet=p.tired=p.cold=0;
    p.consent=true;
    p.skills.set(Branches);
    p.skills.set(Rope);
    p.skills.set(Timber);
    p.site={8,8};
    p.project.design=Construction::Lodge;
    p.pos=p.project.entry(p.site);
    p.sticks=camp.kit[Hut].wood;
    p.packWood.add(Oak,p.sticks);
    p.fibre=camp.kit[Hut].fibre;
    assert(camp.stageKit(p));
    p.work=180;
    p.wood=6;
    p.house=Hut;
    p.sticks=2;
    p.packWood.add(Willow,2);
    p.fibre=1;
    camp.rebuild();
    assert(camp.boundary(0) && camp.shelter(0).capacity);
    return camp;
}

static bool offered(const Storm& camp,const char* action){
    for(auto& choice:camp.menu(0)) if(choice.action==action) return true;
    return false;
}

static void entranceChoices(){
    auto camp=openLodge();
    auto& p=camp.people[0];
    // The existing screen costs the same as the panel and adds protection.
    assert(offered(camp,"make-screen"));
    auto before=camp.snapshot();
    assert(offered(camp,"make-flap"));
    assert(offered(camp,"make-door"));
    assert(camp.snapshot()==before);
    p.skills.reset(Timber);
    assert(offered(camp,"make-flap") && !offered(camp,"make-door"));
    p.skills.reset(Rope);
    assert(!offered(camp,"make-flap") && !offered(camp,"make-door"));
    p.skills.set(Timber);
    p.skills.set(Rope);
    p.fibre=0;
    assert(!offered(camp,"make-flap") && !offered(camp,"make-door"));
    p.fibre=1;
    auto menu=camp.menu(0);
    auto door=std::find_if(menu.begin(),menu.end(),[](const auto& c){return c.action=="make-door";});
    assert(door!=menu.end());
    auto authorized=camp.options(0);
    p.consent=false;
    assert(!camp.commit(0,*door,authorized));
    assert(!offered(camp,"make-flap") && !offered(camp,"make-door"));
    p.consent=true;
    p.project.condition=.1;
    assert(!offered(camp,"make-flap") && !offered(camp,"make-door"));
    assert(!camp.commit(0,*door,camp.options(0)));
    assert(p.job.type<0 && p.sticks==2 && p.fibre==1 && p.packWood.count[Willow]==2);
}

static void fitEntrance(const char* action,int wood,int ticks,bool bronze){
    auto camp=openLodge();
    auto& p=camp.people[0];
    if(bronze){
        Storm loaded;
        assert(loaded.restore(camp.snapshot()));
        p.bronzeAxes=1;
        assert(!camp.validBronze(Storm::CurrentSchema));
        assert(!loaded.restore(camp.snapshot()));

        // One earlier smelt yielded ten bronze. Five went into the carried axe.
        camp.deposits[0].units-=9;
        --camp.deposits[1].units;
        camp.freshBatches=1;
        camp.history.batches.push_back({camp.time,0});
        p.metalworking=true;
        p.smelts=1;
        p.axesMade=1;
        p.bronze=5;
        assert(camp.validBronze(Storm::CurrentSchema));
        assert(loaded.restore(camp.snapshot()));
        assert(loaded.people[0].bronzeAxes==1 && loaded.people[0].bronze==5);
    }
    const auto protection=camp.shelter(0).protection;
    const int fitted=p.project.fitted,cord=p.project.cord;
    auto choices=camp.menu(0);
    auto selected=std::find_if(choices.begin(),choices.end(),[&](const auto& c){return c.action==action;});
    assert(selected!=choices.end());
    assert(camp.commit(0,*selected,camp.options(0)));
    assert(!p.fibre && p.sticks==2-wood && p.jobWood.count[Willow]==wood);
    assert(!camp.commit(0,*selected,camp.options(0)));

    camp.advanceJob(0);
    Storm resumed;
    assert(resumed.restore(camp.snapshot()));
    Storm interrupted=resumed;
    auto& owner=interrupted.people[0];
    owner.project.condition=.1;
    interrupted.advanceJob(0);
    interrupted.cancelJob(0);
    assert(owner.job.type<0 && owner.fibre==1 && owner.sticks==2 && owner.packWood.count[Willow]==2);
    assert(owner.project.fitted==fitted && owner.project.cord==cord && !owner.jobWood.count[Willow]);

    for(int tick=1;tick<ticks;++tick){
        assert(p.job.type>=0 && p.project.cord==cord && p.project.fitted==fitted);
        camp.advanceJob(0);
        resumed.advanceJob(0);
    }
    assert(p.job.type<0 && p.project.fitted==fitted+wood && p.project.cord==cord+1);
    assert(p.project.fittings.count[Willow]==wood && !p.jobWood.count[Willow]);
    assert(!p.fibre && p.sticks==2-wood && camp.shelter(0).protection==protection);
    assert(camp.snapshot()==resumed.snapshot());
    // Replenish the pack so scarcity cannot mask a duplicate or replacement.
    p.fibre=1;
    p.sticks+=wood;
    p.packWood.add(Willow,wood);
    p.task=Think;
    assert(camp.boundary(0) && offered(camp,"make-screen"));
    assert(!offered(camp,"make-flap") && !offered(camp,"make-door"));
    camp.retireSite(0,false);
    assert(p.fibre==1+int((cord+1)*Construction::plans[Construction::Lodge].salvage));
}

static void offlineEntrance(){
    auto camp=openLodge();
    auto& p=camp.people[0];
    // One fibre left. The screen and privy both need timber.
    p.sticks=0;
    p.packWood={};
    p.skills.reset(Meal);
    p.nextStudy=camp.time+60;
    auto old=camp.snapshot(45);
    Storm migrated;
    assert(!old.empty() && migrated.restore(old) && migrated.snapshot(45)==old);
    auto& resident=migrated.people[0];
    assert(!resident.furniture[WovenFlap] && !resident.furniture[PivotDoor]);
    assert(resident.job.type<0 && resident.fibre==1 && resident.project.cord==2);
    assert(offered(migrated,"make-flap") && !offered(migrated,"make-door"));
    {
        auto declined=migrated;
        declined.people[0].consent=false;
        declined.plan(0);
        assert(declined.people[0].job.type<0 && declined.people[0].fibre==1);
        assert(!declined.people[0].furniture[WovenFlap] && declined.people[0].project.cord==2);
    }

    // Schema 45 has a shorter furniture bitset. Exercise an actual rules tick
    // with an eligible builder and the historical checkpoint projection.
    Replay legacy;
    legacy.out.open("Intermediate/Entrance45.txt");
    assert(legacy.out.is_open());
    legacy.out<<std::setprecision(17)<<"ClearingReplay 8 "<<std::quoted(old)<<'\n';
    legacy.step(camp);
    camp.replayBeforeEntrances=true;
    camp.step();
    assert(p.job.type<0 && p.fibre==1 && p.project.cord==2);
    legacy.input(camp,'E');
    legacy.out<<std::quoted(camp.snapshot(45))<<'\n';
    legacy.out.close();
    assert(legacy.out.good());
    camp.replayBeforeEntrances=false;
    std::ifstream prior("Intermediate/Entrance45.txt");
    Storm playback;
    assert(Replay::play(prior,playback) && !playback.replayBeforeEntrances);
    assert(playback.snapshot(45)==camp.snapshot(45));

    // Current offline policy may spend that fibre on a voluntary fitting.
    Replay tape;
    tape.begin(L"Intermediate/EntranceOffline.txt",migrated);
    assert(tape.out.is_open());
    // Reuse the now idle historical world as the mid-job reload destination.
    bool checkpoint=false;
    for(int tick=0;tick<32 && !resident.furniture[WovenFlap];++tick){
        tape.step(migrated);
        migrated.step();
        if(resident.job.type==100+WovenFlap && resident.job.remaining==8){
            assert(!checkpoint);
            checkpoint=true;
            assert(!resident.fibre && resident.project.cord==2);
            assert(camp.restore(migrated.snapshot()));
        }else if(checkpoint) camp.step();
    }
    assert(checkpoint && resident.furniture[WovenFlap] && resident.job.type<0);
    assert(!resident.fibre && resident.project.cord==3 && resident.project.fitted==3);
    assert(camp.snapshot()==migrated.snapshot() && tape.finish(migrated));
    std::ifstream current("Intermediate/EntranceOffline.txt");
    assert(Replay::play(current,playback) && playback.snapshot()==migrated.snapshot());
}

static void offlinePackTrial(){
    auto camp=openLodge();
    auto& p=camp.people[0];
    p.sticks=0;
    p.packWood={};
    p.fibre=2;
    p.skills.reset(Meal);
    p.clues.set(Pack);
    p.nextStudy=camp.time;
    assert(p.consent && camp.canTry(p,Pack) && offered(camp,"make-flap"));
    assert(!camp.hasEntrance(p) && p.job.type<0);

    // Both choices need the same fibre. Compare against the offline planner
    // before fittings existed, with the same clue and the same supplies.
    auto prior=camp;
    prior.replayBeforeEntrances=true;
    prior.plan(0);
    const auto& builder=prior.people[0];
    assert(builder.job.type==77 && builder.job.skill==Pack);
    assert(builder.trials[Pack]==1 && !builder.fibre);

    camp.plan(0);
    assert(p.job.type==builder.job.type && p.job.skill==builder.job.skill);
    assert(p.job.remaining==builder.job.remaining && p.trials[Pack]==builder.trials[Pack]);
    assert(p.fibre==builder.fibre && p.project.cord==builder.project.cord && !camp.hasEntrance(p));
}

static void deferredPackTrial(){
    // A short study cooldown or a need can delay the trial after gathering.
    enum Delay { Cooldown, Thirst, Hunger, Replacement };
    for(auto delay:{Cooldown,Thirst,Hunger,Replacement}){
        auto camp=openLodge();
        auto& p=camp.people[0];
        p.sticks=0;
        p.packWood={};
        p.fibre=2;
        p.skills.reset(Meal);
        p.clues.set(Pack);
        p.nextStudy=camp.time;
        if(delay==Replacement){
            p.clues.reset(Pack);
            p.skills.set(Pack);
            p.nextStudy+=3;
        }
        if(delay==Cooldown) p.nextStudy+=3;
        if(delay==Thirst) p.thirst=.5;
        if(delay==Hunger) p.hunger=.5;
        assert(p.consent && !camp.urgent(p) && camp.canTry(p,Pack));
        assert(offered(camp,"make-flap") && !camp.hasEntrance(p) && p.job.type<0);

        camp.plan(0);
        assert(p.fibre==2 && camp.canTry(p,Pack));
        assert(!p.trials[Pack] && !Storm::hasEntranceWork(p) && !camp.hasEntrance(p));
    }
}

static void householdWithdrawal(){
    auto camp=openLodge(2);
    auto& p=camp.people[0];
    auto& peer=camp.people[1];
    peer.consent=true;
    camp.promise(0,1,Gift);
    camp.agreements.back().outcome=1;
    camp.agreements.back().finished=camp.time;
    camp.controlled.fill(true);
    assert(camp.formHousehold(0,1));
    camp.controlled.fill(false);
    assert(camp.household(0) && camp.household(0)==camp.household(1));
    {
        auto privateHome=camp;
        auto& host=privateHome.people[0];
        auto& depositor=privateHome.people[1];
        host.furniture.set(Rack);
        host.pos=depositor.pos=host.site;
        depositor.receiveStock(Inventory::serving(Inventory::FoodGroup::Fruit,600));
        assert(privateHome.grantSite(0,0,{1},Storm::UseSite|Storm::Extract));
        assert(privateHome.moveHarvest(1,0,true));
        assert(privateHome.shareMeals(0,1,true));
        assert(!privateHome.moveMeal(0,0,false));
        depositor.hunger=.7;
        depositor.task=Think;
        assert(privateHome.supplyHome(*privateHome.fact(privateHome.household(1)->id),1,0,false));
        assert(depositor.provisions==1 && privateHome.granaryUnits(1,0)==0);
    }
    assert(offered(camp,"make-door"));
    auto options=camp.options(0);
    {
        auto delegated=camp;
        delegated.titles[0].holders={1};
        auto& builder=delegated.people[0];
        assert(delegated.entranceAgreement(0) && !delegated.permits(0,0,Storm::Alter));
        assert(!offered(delegated,"make-door") && !offered(delegated,"make-flap"));
        assert(!delegated.commit(0,{"make-door",PivotDoor},options));
        assert(builder.sticks==2 && builder.fibre==1 && builder.job.type<0);
        assert(delegated.grantSite(0,1,{0},Storm::Alter,delegated.time+20));
        for(int schema:{46,47,48}){
            const auto prior=delegated.snapshot(schema);
            Storm restored;
            assert(!prior.empty() && restored.restore(prior) && restored.snapshot(schema)==prior);
            assert(!restored.hasEntrance(restored.people[0]) && restored.people[0].job.type<0);
            if(schema==48){
                assert(restored.holdsTitle(0,1) && !restored.holdsTitle(0,0));
                assert(restored.permits(0,0,Storm::Alter) && !restored.permits(0,0,Storm::Transfer));
                restored.time+=20;
                assert(!restored.permits(0,0,Storm::Alter));
            }
        }
        assert(delegated.commit(0,{"make-door",PivotDoor},delegated.options(0)));
        for(int tick=0;tick<19;++tick) delegated.advanceJob(0);
        assert(builder.job.remaining==1 && builder.jobWood.count[Willow]==2);
        delegated.time+=20;
        Storm expired;
        assert(expired.restore(delegated.snapshot()));
        assert(expired.entranceAgreement(0) && !expired.permits(0,0,Storm::Alter));
        expired.advanceJob(0);
        assert(expired.people[0].job.type<0);
        expired.cancelJob(0);
        auto& refunded=expired.people[0];
        assert(expired.holdsTitle(0,1) && refunded.job.type<0 && !expired.hasEntrance(refunded));
        assert(refunded.sticks==2 && refunded.fibre==1 && refunded.packWood.count[Willow]==2);
        assert(!refunded.jobWood.count[Willow] && refunded.project.cord==2 && refunded.project.fitted==3);
        assert(!delegated.entranceReady(0,PivotDoor) && !delegated.entranceReady(0,WovenFlap));
    }
    peer.consent=false;
    assert(!camp.commit(0,{"make-door",PivotDoor},options));
    assert(!offered(camp,"make-flap") && !offered(camp,"make-door"));
    assert(p.sticks==2 && p.packWood.count[Willow]==2 && p.fibre==1);
    peer.consent=true;
    assert(camp.commit(0,{"make-door",PivotDoor},camp.options(0)));
    for(int tick=0;tick<19;++tick) camp.advanceJob(0);
    assert(p.job.remaining==1 && p.jobWood.count[Willow]==2 && !p.fibre && !p.sticks);
    peer.consent=false;
    Storm resumed;
    assert(resumed.restore(camp.snapshot()));
    assert(resumed.household(0) && !resumed.people[1].consent && resumed.people[0].job.remaining==1);
    resumed.advanceJob(0);
    assert(resumed.people[0].job.type<0 && resumed.people[0].fibre==1 && resumed.people[0].sticks==2);
    resumed.cancelJob(0);
    resumed.cancelJob(0);
    auto& owner=resumed.people[0];
    assert(owner.job.type<0 && !owner.furniture[PivotDoor] && !owner.furniture[WovenFlap]);
    assert(owner.project.fitted==3 && owner.project.cord==2 && !owner.project.fittings.count[Willow]);
    assert(owner.sticks==2 && owner.packWood.count[Willow]==2 && owner.fibre==1 && !owner.jobWood.count[Willow]);
}

static void rejectEntranceStates(){
    auto camp=openLodge();
    Storm target;
    std::string original;
    auto reject=[&](){
        auto invalid=camp.snapshot();
        assert(!invalid.empty() && !target.restore(invalid) && target.snapshot()==original);
    };
    auto& p=camp.people[0];
    assert(camp.commit(0,{"make-door",PivotDoor},camp.options(0)));
    for(int schema:{45,46,47,48}) assert(camp.snapshot(schema).empty());
    assert(target.restore(camp.snapshot()));
    original=target.snapshot();
    p.job.remaining=21;
    reject();
    p.job.remaining=20;
    p.furniture.set(WovenFlap);
    reject();
    p.furniture.reset(WovenFlap);
    for(int tick=0;tick<20;++tick) camp.advanceJob(0);
    assert(p.furniture[PivotDoor] && camp.snapshot(45).empty());
    assert(target.restore(camp.snapshot()));
    original=target.snapshot();
    p.furniture.set(WovenFlap);
    reject();
    p.furniture.reset(WovenFlap);
    p.project.cord=0;
    reject();
}

static void repairAndRecover(){
    auto camp=openLodge();
    auto& p=camp.people[0];
    assert(camp.commit(0,{"make-door",PivotDoor},camp.options(0)));
    for(int tick=0;tick<20;++tick) camp.advanceJob(0);
    assert(p.furniture[PivotDoor] && p.project.fitted==5 && p.project.cord==3);
    p.project.condition=.5;
    p.sticks=1;
    p.packWood.add(Oak,1);
    p.pos=p.project.entry(p.site);
    p.task=Build;
    for(int tick=0;tick<24;++tick) camp.advanceBuild(0);
    assert(p.project.repaired && !p.patching() && p.furniture[PivotDoor]);
    assert(!p.sticks && !p.fibre && p.project.fitted==6 && p.project.cord==3);
    assert(p.project.fittings.count[Oak]==4 && p.project.fittings.count[Willow]==2);
    // Lodge salvage pools the six installed boards and six fitting sticks
    // separately at 72%. Oak is reclaimed first, including the repair brace.
    const auto first=camp.trees.size();
    camp.retireSite(0,false);
    int oak=0,total=0;
    for(auto j=first;j<camp.trees.size();++j){
        auto& pile=camp.trees[j];
        total+=pile.stock;
        if(pile.species==Oak) oak+=pile.stock;
        assert(pile.species!=Willow);
    }
    assert(total==8 && oak==4 && p.fibre==2 && !p.sticks);
    const auto retired=camp.snapshot();
    camp.retireSite(0,false);
    assert(!retired.empty() && camp.snapshot()==retired);
}

int main(){
    offlineEntrance();
    householdWithdrawal();
    rejectEntranceStates();
    repairAndRecover();
    compareSleep();
    guestSleep();
    returnFittings();
    kitchenStew();
    interruptMeal();
    sharedGranary();
    granaryPlan();
    rackTransfers();
    rackCapacity();
    reservedStick();
    entranceChoices();
    fitEntrance("make-flap",0,12,false);
    fitEntrance("make-door",2,20,false);
    fitEntrance("make-door",2,16,true);
    offlinePackTrial();
    deferredPackTrial();
    puts("Furnishing checks passed");
}
