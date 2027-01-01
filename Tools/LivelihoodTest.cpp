#include "../Source/Genisis/Environment/FishingReview.h"
#include "../Source/Genisis/Environment/HuntingReview.h"
#include "../Source/Genisis/Inventory/ProfessionReview.h"
#include "../Source/Genisis/Storage/Replay.h"
#include <cassert>
#include <iostream>

using namespace Clearing;
using Inventory::FoodGroup;
using Inventory::Good;

// Compare direct production effort. Travel, eating, storage and other work
// stay in the denominator. The intake counter closes at the day boundary.
static void observeWork(const char* setting,Storm& camp){
    auto& p=camp.people[0];
    assert(!camp.controlled[0]);
    const int initialAttempts=p.huntAttempts,initialCatches=p.huntCatches;
    int catches=0;
    int fishing=0,hunting=0,gathering=0,farming=0,harvest=0;
    int meals[int(FoodGroup::Unknown)]={};
    const int elapsed=3*720-1;
    for(int tick=0;tick<elapsed;++tick){
        bool rod=p.rod;
        auto berries=camp.harvest[Berries].units;
        int previous=p.provisions;
        auto work=p.supplies.work, grown=p.supplies.grown;
        int casts=p.casts, attempts=p.huntAttempts, labor=p.garden.labor;
        camp.step();
        if(!rod && p.rod) ++fishing;
        bool caught=!previous && p.provisions && !p.lots.empty() && p.lots.front().fish>=0;
        if(p.casts!=casts || caught){
            ++fishing;
            if(caught) ++catches;
        }
        if(p.huntAttempts!=attempts || camp.hunting()) ++hunting;
        if(p.supplies.grown>grown){
            ++farming;
            harvest+=p.supplies.grown-grown;
        }else if(p.garden.labor>labor) ++farming;
        if(p.supplies.work>work && camp.harvest[Berries].units<berries) ++gathering;
        if(camp.time%720==719)
            for(int k=0;k<int(FoodGroup::Unknown);++k) meals[k]+=p.intake.consumed.count[k];
    }
    const int actions=fishing+hunting+gathering+farming;
    std::cout<<setting<<" | ticks rod/game/berries/plot "<<fishing<<"/"<<hunting<<"/"<<gathering<<"/"<<farming
        <<" | direct share "<<100.*actions/elapsed<<"% | catches "<<catches
        <<" | hunts "<<p.huntCatches-initialCatches<<"/"<<p.huntAttempts-initialAttempts
        <<" | harvest "<<harvest<<" | carried "<<p.provisions<<" | meals";
    for(int k=0;k<int(FoodGroup::Unknown);++k) if(meals[k])
        std::cout<<" "<<Inventory::portions[k].name<<" "<<meals[k];
    std::cout<<std::endl;
    assert(actions && camp.member(0) && !p.collapse);
    if(camp.continental()) assert(catches>0 && meals[int(FoodGroup::Fish)]);
    if(initialAttempts) assert(hunting && p.huntCatches>initialCatches && meals[int(FoodGroup::Meat)] && gathering);
    if(p.skills[Farming]) assert(farming && gathering && (meals[int(FoodGroup::Roots)] || meals[int(FoodGroup::Pulses)]) && harvest>p.provisions);
}

static void demand(Storm& farm){
    auto camp=professionClearing();
    auto& buyer=camp.people[0];
    auto& maker=camp.people[1];
    // Meet immediately after the next dawn, once the morning loose rock is gone.
    while(farm.time%720!=1) farm.step();
    camp.time=farm.time;
    // Carry the grower's real surplus into the established market fixture.
    auto& farmer=farm.people[0];
    assert(farmer.provisions>=2 && !farmer.lots.empty() && farmer.lots.front().plant!=PlantSpecies::Unknown);
    buyer.takeStock(Good::Food,buyer.provisions);
    auto goods=farmer.takeStock(Good::Food,farmer.provisions);
    buyer.receiveStock(goods);
    const auto lot=buyer.lots.front();
    const int stock=buyer.provisions;
    auto supplied=camp;
    supplied.people[0].tool=true;
    Replay tape;
    const auto path=L"Intermediate/LivelihoodReplay.txt";
    tape.begin(path,camp);
    Storm loaded;
    const auto& axe=recipes[StoneAxe];
    for(int tick=0;tick<axe.seconds;++tick){
        tape.step(camp);
        camp.step();
        supplied.step();
        if(tick==0){
            std::cout<<camp.time<<" Order reason: "<<maker.reason<<" / alternative: "<<supplied.people[0].reason<<"\n";
            assert(maker.job.type==Storm::MakeAxe && buyer.offer.goods.units==1 && !maker.provisions);
            assert(supplied.people[1].job.type!=Storm::MakeAxe && supplied.people[0].sticks==1);
        }
        if(tick==axe.seconds/2){
            assert(loaded.restore(camp.snapshot()));
            // Controller selection is session input. Keep the third party idle.
            loaded.controlled=camp.controlled;
        }
        if(tick>axe.seconds/2) loaded.step();
    }
    assert(tape.finish(camp));
    Storm played;
    std::ifstream input(path);
    assert(Replay::play(input,played) && played.snapshot()==camp.snapshot());
    assert(loaded.snapshot()==camp.snapshot());
    assert(buyer.tool && !buyer.sticks && buyer.provisions==stock-1 && !buyer.offer.goods.units);
    assert(maker.provisions==1 && maker.lots.front().plant==lot.plant);
    assert(maker.lots.front().expiry==lot.expiry && maker.lots.front().harvested==lot.harvested);
    assert(supplied.people[1].lots.front().plant==lot.plant && supplied.people[1].lots.front().harvested==lot.harvested);
    assert(maker.sticks==axe.sticks && maker.stone==axe.stone && maker.fibre==axe.fibre);
    assert(supplied.people[0].provisions==stock-1 && supplied.people[1].provisions==1);
    assert(supplied.people[1].sticks==2*axe.sticks-1 && supplied.people[1].stone==2*axe.stone);
    std::cout<<stock<<" servings, harvested "<<lot.harvested<<", expiry "<<lot.expiry<<", "<<lot.name()<<" for one axe or one stick / reload and replay\n";
}

int main(){
    assert(std::size(fishKinds)==3);
    auto coast=FishingReview::opening(coastBank);
    assert(coast.region(coast.fishingBank(coastBank))==Coast);
    assert(coast.fishingSite(coast.people[0])==coastBank);
    for(int tick=0;tick<=fishKinds[coastBank].practice;++tick) assert(FishingReview::cast(coast));
    assert(FishingReview::storeAndReload(coast,coastBank));
    assert(coast.shoals[0].units==fishKinds[0].capacity && coast.shoals[1].units==fishKinds[1].capacity);
    Storm migrated;
    auto old=FishingReview::opening(coastBank).snapshot(67);
    assert(migrated.restore(old) && migrated.snapshot(67)==old);
    migrated.replayInventory(67);
    assert(migrated.fishingSite(migrated.people[0])<0);
    migrated.replayInventory(Storm::CurrentSchema);
    assert(migrated.fishingSite(migrated.people[0])==coastBank);
    assert(coast.shoals[coastBank].ready>coast.time);
    assert(!FishingReview::opening(0).openWater(coastBank));
    auto unseen=FishingReview::opening(coastBank);
    unseen.people[0].pos={100,0};
    assert(unseen.fishingSite(unseen.people[0])<0);

    auto woods=HuntingReview::opening();
    woods.controlled[0]=false;
    auto& hunter=woods.people[0];
    hunter.tool=true;
    hunter.task=Think;
    hunter.hunger=.7;
    hunter.known.set();
    observeWork("Forest",woods);

    Storm field(731,false,1,Marsh);
    field.settle();
    field.leader=-1;
    auto& p=field.people[0];
    p.pos=p.site;
    p.work=180;
    p.wood=6;
    p.house=Hut;
    p.skills.set(Bucket);
    p.skills.set(Barrel);
    p.skills.set(Farming);
    p.barrel=true;
    p.known.set();
    field.turns=0;
    observeWork("Field",field);
    demand(field);

    auto shore=FishingReview::opening(coastBank);
    auto& visitor=shore.people[0];
    shore.resources[0]={visitor.pos.x-2,visitor.pos.y};
    shore.resources[1]={visitor.pos.x-7,visitor.pos.y};
    visitor.known[0]=visitor.known[1]=true;
    // Same settler, seed, hunger, knowledge, rod materials and positions.
    // Only the local shoal varies. Let the ordinary planner make both calls.
    auto low=shore;
    auto& stock=low.shoals[coastBank];
    assert(stock.take(low.time,fishKinds[coastBank].interval,stock.units));
    auto full=shore;
    full.step();
    low.step();
    auto& angler=full.people[0];
    auto& gatherer=low.people[0];
    std::cout<<"Visible stock / "<<angler.reason<<" vs empty bank / "<<gatherer.reason<<std::endl;
    assert(angler.rod && !gatherer.rod && angler.reason!=gatherer.reason);
    for(int tick=1;tick<18;++tick){
        full.step();
        low.step();
    }
    assert(!gatherer.rod && gatherer.intake.grams(FoodGroup::Fruit)>0);
    assert(angler.intake.grams(FoodGroup::Fish)>0);
    assert(full.shoals[coastBank].units==fishKinds[coastBank].capacity-1);
    observeWork("Coast",shore);
}
