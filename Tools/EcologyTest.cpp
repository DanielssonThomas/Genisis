#include "../Source/Genisis/Storm.h"
#include <cassert>
#include <fstream>
#include <iostream>
using namespace Clearing;

static void exposure(){
    ShelterSample full{1,1,1,1,1,2,2},partial{.4,.5,.5,.3,1,1,2},damaged=full;
    damaged.condition=.2;
    auto sample=[](ShelterSample room,double wet,double heat,double effort,bool sleep){
        return climateBalance.sample(6,1,1,wet,.48,effort,sleep,heat,room);
    };
    auto open=sample({},.8,0,0,false),roof=sample(full,.8,0,0,false);
    auto half=sample(partial,.8,0,0,false),leak=sample(damaged,.8,0,0,false);
    auto fire=sample({},.8,1,0,false),work=sample({},.8,0,1,false);
    auto dry=sample({},0,0,0,false);
    std::cout<<"Dry / work C "<<dry.felt<<" "<<work.felt<<" fatigue rest / work "<<open.fatigue<<" "<<work.fatigue
             <<" recovery exposed / roof "<<sample({},.8,0,0,true).recovery<<" "<<sample(full,.8,0,0,true).recovery<<"\n";
    assert(open.felt<dry.felt);
    assert(open.felt<leak.felt && half.felt<roof.felt);
    assert(roof.soaking==0 && half.soaking<open.soaking && leak.soaking>half.soaking);
    assert(fire.felt>open.felt && fire.drying>open.drying);
    assert(work.felt>open.felt && work.fatigue>open.fatigue);
    assert(sample(full,.8,0,0,true).recovery>sample({},.8,0,0,true).recovery);
    std::cout<<"Wet / damaged / partial / roof / fire C "<<open.felt<<" "<<leak.felt<<" "<<half.felt<<" "<<roof.felt<<" "<<fire.felt<<"\n";
    Storm camp(473,false,1);
    camp.settle();
    auto& p=camp.people.front();
    camp.time=81;
    p.pos={6,0};p.hunger=p.thirst=0;p.cold=.76;p.wet=.7;
    double night=camp.ambient({});
    camp.start=600;camp.end=710;camp.time=360;
    assert(camp.ambient({})>night);
    double noon=camp.ambient({});
    camp.time=450;
    assert(camp.ambient({})>noon);
    camp.stormNow();
    assert(camp.ambient({})<noon);
    camp.plan(0);
    assert(p.task==Rest);
    for(int j=0;j<90 && p.task==Rest;j++) camp.step();
    assert(p.cold<.38 && p.pos.distance({})<4);
    p.work=180;p.cold=.75;p.wet=.7;p.tired=.6;
    p.pos=p.site;
    camp.plan(0);
    assert(p.task==Sleep);
    for(int j=0;j<25;j++) camp.step();
    assert(p.tired<.4 && p.wet<.7);
}

static void migration(){
    Storm old(473,false,8,Forest,false,1),loaded;
    old.settle();
    Record out;
    out.data<<"Genisis 2 17 0 0 ";
    old.archive(out,17);
    auto save=out.data.str()+" EndOfCamp";
    std::ifstream input("Intermediate/Before17.txt");
    if(input){
        std::string before((std::istreambuf_iterator<char>(input)),{});
        assert(before==save);
        std::cout<<"Matched pre-change schema 17 bytes "<<before.size()<<"\n";
    }
    assert(loaded.restore(save) && loaded.snapshot()==old.snapshot());
    for(int k=0;k<60;k++){old.step();loaded.step();}
    assert(loaded.snapshot()==old.snapshot());
}

static size_t trunks(const Storm& world){
    size_t count=0;
    for(auto& [key,group]:world.woodland) for(auto p:group){
        assert(!world.corridor(p));
        ++count;
    }
    return count;
}

static void namedHarvest(){
    auto invalid=plantSpec(PlantSpecies::Blackberry);
    invalid.interval=0;
    assert(!invalid.valid());
    invalid=plantSpec(PlantSpecies::Embercap);
    invalid.flush=invalid.capacity+1;
    assert(!invalid.valid());
    invalid=plantSpec(PlantSpecies::CommonReed);
    invalid.seasonMask=0;
    assert(!invalid.valid());
    Storm world(473,false,8),loaded;
    world.settle();
    auto& fruit=world.harvest[Berries];
    auto& type=world.productSpec(Berries);
    assert(world.productSpecies(Berries)!=PlantSpecies::Unknown);
    assert(type.habitat==world.assessGround(world.productSite(Berries)).habitat);
    assert(world.productSpec(Reeds).habitat!=world.productSpec(Herbs).habitat);
    auto& picker=world.people[0];
    for(int k:{Herbs,Fungi}){
        auto& patch=world.harvest[k];
        picker.pos=world.productSite(k);
        picker.tired=picker.hunger=.7;
        world.gatherNearby(0);
        assert(patch.units==world.productSpec(k).capacity-1 && patch.ready==world.productSpec(k).interval);
    }
    world.time=Storm::yearSeconds/4;
    world.growPlants();
    assert(world.harvest[Herbs].units==world.productSpec(Herbs).capacity);
    assert(world.harvest[Fungi].units==world.productSpec(Fungi).capacity-1);
    world.time=Storm::yearSeconds/2;
    world.growPlants();
    assert(world.harvest[Fungi].units==world.productSpec(Fungi).capacity);
    assert(fruit.take(world.time,type.interval,type.capacity) && !fruit.take(world.time,type.interval));
    world.time=Storm::yearSeconds*3/4;
    world.growPlants();
    assert(!world.inSeason(Berries) && !fruit.units);
    world.time=Storm::yearSeconds;
    world.growPlants();
    assert(world.inSeason(Berries) && fruit.units==type.flush);
    assert(loaded.restore(world.snapshot()) && loaded.snapshot()==world.snapshot());
    auto original=world.productSpecies(Berries);
    for(auto bad:{PlantSpecies::Count,PlantSpecies::Yarrow,PlantSpecies(-1)}){
        world.plantIds[Berries]=bad;
        assert(!loaded.restore(world.snapshot()));
    }
    world.plantIds[Berries]=original;
    assert(loaded.snapshot()==world.snapshot());
    assert(loaded.restore(world.snapshot(50)));
    assert(loaded.productSpecies(Berries)==PlantSpecies::Unknown);
    assert(loaded.harvest[Berries].units==fruit.units);
    assert(world.restore(loaded.snapshot()) && world.productSpecies(Berries)==PlantSpecies::Unknown);
}

static void localSeasons(){
    Storm world(473,false,8),loaded;
    world.settle();
    constexpr int quarter=Storm::yearSeconds/4;
    world.start=quarter*3-100;
    world.end=world.start+240;
    world.weather=Shower;
    for(Point site:{Point{-260,180},Point{220,-280},Point{-215,-240}}){
        world.time=quarter*3;
        auto winter=world.climateAt(site);
        auto soil=world.assessGround(site);
        world.time-=quarter;
        world.start-=quarter;
        world.end-=quarter;
        auto autumn=world.climateAt(site);
        std::cout<<soil.zone()<<" altitude "<<soil.elevation<<" autumn / winter C "<<autumn.air<<"/"<<winter.air
                 <<" moisture "<<autumn.moisture(soil)<<"/"<<winter.moisture(soil)
                 <<" rain "<<autumn.rain<<"/"<<winter.rain<<" wind "<<autumn.wind<<"/"<<winter.wind<<"\n";
        assert(autumn.air>winter.air);
        assert(autumn.rain>winter.rain && autumn.wind<winter.wind);
        if(soil.habitat!=Habitat::Shore) assert(autumn.moisture(soil)>winter.moisture(soil));
        world.start+=quarter;
        world.end+=quarter;
    }
    // Match the same shower at a draining spring and a reed bed.
    Storm before=world;
    for(int date:{quarter*2,quarter*3}){
        world=before;
        world.time=date-1;
        world.start=date-100;
        world.end=world.start+240;
        world.spring={0,date};
        world.harvest[Reeds]={0,date};
        for(int steps=0;world.time<date && steps<100;++steps) world.step();
        assert(world.time==date);
        std::cout<<"Season boundary "<<date<<" spring "<<world.spring.units<<" reeds "<<world.harvest[Reeds].units<<"\n";
        assert(world.spring.units==(date==quarter*2?9:3));
        assert(world.harvest[Reeds].units==(date==quarter*2?1:0));
        assert(world.harvest[Reeds].ready==(date==quarter*2?date+world.productSpec(Reeds).interval/2:date));
    }
    world=before;
    world.time=quarter*3-1;
    auto& fruit=world.harvest[Berries];
    auto& type=world.productSpec(Berries);
    assert(fruit.take(world.time,type.interval,type.capacity));
    assert(loaded.restore(world.snapshot()));
    for(int boundary:{quarter*3,quarter*4}){
        // Discussions and tactical decisions can hold the world clock.
        for(int steps=0;world.time<boundary && steps<2*quarter;++steps){
            world.step();
            loaded.step();
        }
        assert(world.time==boundary);
        assert(world.snapshot()==loaded.snapshot());
        auto actual=world.climateAt(world.productSite(Berries));
        auto resumed=loaded.climateAt(loaded.productSite(Berries));
        assert(actual.air==resumed.air && actual.rain==resumed.rain && actual.wind==resumed.wind &&
               actual.frozen==resumed.frozen && world.spring.units==loaded.spring.units);
        assert(fruit.ready==loaded.harvest[Berries].ready && fruit.units==loaded.harvest[Berries].units);
        assert(world.inSeason(Berries)==(boundary==quarter*4));
        assert(fruit.units==(boundary==quarter*4?type.flush:0));
    }
}

static void woodlandTrial(){
    Storm forage(4,false,8,Forest,false,2);
    forage.settle();
    auto& gatherer=forage.people[0];
    gatherer.pos=forage.productSite(Fungi);
    gatherer.hunger=.7;
    assert(forage.productSpecies(Fungi)==PlantSpecies::Mossbell);
    forage.gatherNearby(0);
    assert(gatherer.hunger<.7 && !gatherer.triedWoodland);
    assert(!forage.startWoodlandMeal(0));
    Storm world(473,false,4);
    world.settle();
    auto& picker=world.people[0];
    picker.pos=world.people[3].pos=world.productSite(Fungi);
    world.people[1].pos={100,100};
    world.people[2].pos={100,100};
    picker.hunger=.7;
    const auto tired=picker.tired;
    const auto count=world.harvest[Fungi].units;
    world.gatherNearby(0);
    assert(picker.hunger==.7 && picker.tired>tired && picker.tired<=tired+.1);
    assert(world.harvest[Fungi].units==count-1);
    assert(!world.people[1].triedWoodland && world.people[3].triedWoodland);
    world.people[1].pos=picker.pos;
    assert(world.interact(1,0,Chat));
    Storm loaded;
    assert(loaded.restore(world.snapshot(54)) && !loaded.people[0].triedWoodland);
    assert(loaded.restore(world.snapshot()));
    assert(loaded.people[0].triedWoodland && loaded.people[1].triedWoodland && !loaded.people[2].triedWoodland);
    auto& stock=loaded.people[0];
    stock.receiveStock(Inventory::serving(Inventory::FoodGroup::Fungi,4,1,loaded.productSpecies(Fungi),0,Preparation::WoodlandFood));
    loaded.time=4;
    stock.tendStores(4,false);
    assert(stock.triedWoodland && !stock.provisions && stock.wastedFood==1);
    assert(loaded.viewData(0).find("observed bitter raw")!=std::string::npos);
    loaded.people[2].pos=loaded.productSite(Fungi);
    assert(loaded.viewData(2).find("observed bitter raw")==std::string::npos);
    for(int actor:{0,1,2}){
        auto& person=loaded.people[actor];
        person.pos=loaded.productSite(Fungi);
        person.hunger=.7;
        loaded.gatherNearby(actor);
        assert(loaded.harvest[Fungi].units==count-1-int(actor==2));
    }
}

static void woodlandMeal(){
    Storm world(473,false,1);
    world.settle();
    auto& cook=world.people[0];
    cook.pos=world.productSite(Fungi);
    cook.hunger=.7;
    cook.skills.set(Fire);
    cook.sticks=1;
    cook.packWood.add(Oak,1);
    world.gatherNearby(0);
    assert(cook.job.type<0 && cook.sticks==1);
    const int available=world.harvest[Fungi].units;
    world.gatherNearby(0);
    assert(cook.job.type<0 && cook.sticks==1 && world.harvest[Fungi].units==available);
    cook.discover(Meal);
    world.gatherNearby(0);
    assert(world.harvest[Fungi].units==available-1);
    assert(cook.job.type==80 && cook.sticks==0 && !cook.provisions);
    cook.pos={1,0};
    world.time=10;
    for(int tick=0;tick<4;++tick) world.advanceJob(0);
    Storm loaded;
    assert(world.snapshot(55).empty());
    const int deadline=cook.campInput.expiry;
    cook.campInput.expiry++;
    assert(!loaded.restore(world.snapshot()));
    cook.campInput.expiry=deadline;
    assert(loaded.restore(world.snapshot()));
    auto& saved=loaded.people[0];
    for(int tick=0;tick<6;++tick) loaded.advanceJob(0);
    assert(saved.job.type<0 && !saved.sticks && saved.provisions==1 && saved.hunger==.7);
    assert(saved.lots.size()==1 && saved.lots.front().plant==world.productSpecies(Fungi));
    assert(saved.lots.front().preparation==Preparation::FireCooked && saved.lots.front().harvested==0);
    assert(!saved.intake.grams(Inventory::FoodGroup::Fungi));
    assert(loaded.restore(loaded.snapshot()));
    loaded.people[0].eatStored(loaded.time);
    assert(!loaded.people[0].provisions && loaded.people[0].intake.grams(Inventory::FoodGroup::Fungi)==2);
    assert(loaded.restore(world.snapshot()));
    loaded.weather=Gale;
    loaded.start=loaded.time;
    loaded.end=loaded.time+10;
    loaded.advanceJob(0);
    assert(!loaded.people[0].cookingOutside() && !loaded.people[0].sticks);
    assert(!loaded.people[0].provisions && loaded.people[0].wastedFood==1);
    assert(loaded.restore(world.snapshot()));
    loaded.time=loaded.people[0].campInput.expiry;
    loaded.advanceJob(0);
    assert(!loaded.people[0].provisions && loaded.people[0].wastedFood==1 && !loaded.people[0].sticks);
    world.cancelJob(0);
    assert(loaded.restore(world.snapshot()));
    assert(!loaded.people[0].sticks && loaded.people[0].job.type<0);
    assert(loaded.people[0].intake.grams(Inventory::FoodGroup::Fungi)==0);
}

static void offlineCampfire(){
    Storm world(473,false,1);
    world.settle();
    auto& p=world.people[0];
    world.turns=0;
    world.time=1;
    p.pos=world.productSite(Fungi);
    p.skills.set(Masonry);
    p.discover(Fire);
    p.discover(Meal);
    p.sticks=1;
    p.packWood.add(Oak,1);
    p.hunger=.56;
    p.thirst=.05;
    p.tired=.05;
    world.gatherNearby(0);
    assert(p.triedWoodland && p.job.type<0 && p.sticks==1);
    const auto initial=world.harvest[Fungi].units;
    world.step();
    assert(p.cookingOutside() && !p.sticks && world.harvest[Fungi].units==initial-1);
    for(int tick=0;tick<80 && p.job.remaining==9;++tick) world.step();
    assert(p.cookingOutside() && p.job.remaining==8 && p.pos.distance({})<=1.55);
    Storm loaded;
    assert(loaded.restore(world.snapshot()));
    for(int tick=0;tick<8;++tick){
        loaded.step();
        world.step();
    }
    assert(world.snapshot()==loaded.snapshot());
    assert(p.provisions==1 && p.lots.front().preparation==Preparation::FireCooked);
    assert(p.lots.front().harvested==2 && !p.sticks && !p.cookingOutside());
    p.tendStores(p.foodExpiry,false);
    assert(!p.provisions && p.wastedFood==1 && !p.intake.grams(Inventory::FoodGroup::Fungi));
}

static void surplus(){
    Storm world(473,false,1);
    world.settle();
    auto& p=world.people[0];
    world.turns=0;
    world.time=1;
    p.pos={};
    p.skills.set(Masonry);
    p.discover(Fire);
    p.discover(Meal);
    p.sticks=1;
    p.packWood.add(Oak,1);
    p.receiveStock(Inventory::serving(Inventory::FoodGroup::Fruit,181,2,PlantSpecies::Blackberry,1));
    Storm old=world;
    old.replayInventory(57);
    assert(!old.planSurplus(0) && old.snapshot(57)==world.snapshot(57));
    Storm unknown=world;
    unknown.people[0].skills.reset(Meal);
    assert(!unknown.startPreservation(0,Storm::fruitRecipes[1]));
    Storm offline=world;
    offline.people[0].foodExpiry=offline.people[0].lots.front().expiry=110;
    offline.people[0].hunger=offline.people[0].thirst=offline.people[0].tired=.05;
    offline.step();
    assert(offline.people[0].job.type==Storm::fruitRecipes[1].job && !offline.modelDecisions);
    Storm resumed;
    assert(resumed.restore(offline.snapshot()));
    for(int tick=0;tick<12;++tick){
        offline.step();
        resumed.step();
    }
    assert(resumed.snapshot()==offline.snapshot() && !offline.modelDecisions);
    assert(offline.people[0].lots.back().preparation==Preparation::Smoked);
    auto choices=world.menu(0);
    assert(std::find(choices.begin(),choices.end(),Storm::Choice{"smoke-fruit"})!=choices.end() &&
           "A qualified settler needs a smoke recipe for surplus fruit");
    assert(world.commit(0,{"smoke-fruit"},world.options(0)));
    assert(!p.sticks && p.provisions==1 && p.job.remaining==12);
    auto tick=[](Storm& s){
        ++s.time;
        s.ageFood(s.people[0]);
        assert(s.advanceJob(0));
    };
    tick(world);
    Storm loaded;
    assert(world.snapshot(57).empty());
    assert(loaded.restore(world.snapshot()) && loaded.snapshot()==world.snapshot());
    Storm invalid=loaded;
    invalid.people[0].campInput.preparation=Preparation::Smoked;
    assert(!loaded.restore(invalid.snapshot()) && loaded.snapshot()==world.snapshot());
    Storm interrupted=loaded;
    interrupted.weather=Gale;
    interrupted.start=1;
    interrupted.end=160;
    tick(interrupted);
    auto& loser=interrupted.people[0];
    assert(loser.wastedFood==1 && !loser.sticks && loser.provisions==1 && !loser.cookingOutside());
    assert(loser.cooking==Inventory::FoodGroup::Unknown && loaded.restore(interrupted.snapshot()));
    assert(loaded.restore(world.snapshot()));
    for(int t=0;t<11;++t){
        tick(world);
        tick(loaded);
    }
    assert(world.snapshot()==loaded.snapshot());
    auto& cook=loaded.people[0];
    assert(cook.provisions==2 && !cook.sticks && cook.lots.front().expiry==181);
    assert(cook.lots.back().expiry==349 && cook.lots.back().preparation==Preparation::Smoked);
    assert(world.restore(loaded.snapshot()));
    cook.tendStores(181,false);
    assert(cook.wastedFood==1 && cook.provisions==1 && !loaded.planSurplus(0));
    cook.receiveStock(Inventory::serving(Inventory::FoodGroup::Fruit,390,1,PlantSpecies::Blackberry,13));
    assert(!loaded.startPreservation(0,Storm::fruitRecipes[0]));

    Storm dry(473,false,1);
    dry.settle();
    auto& worker=dry.people[0];
    dry.time=240;
    dry.turns=0;
    dry.start=600;
    dry.end=700;
    worker.pos={};
    worker.discover(Meal);
    auto fruit=Inventory::serving(Inventory::FoodGroup::Fruit,420,2,PlantSpecies::Blackberry,240);
    fruit.lots.front().mold=27;
    worker.receiveStock(fruit);
    assert(dry.commit(0,{"dry-fruit"},dry.options(0)));
    tick(dry);
    Storm wet=dry;
    wet.stormNow();
    tick(wet);
    assert(wet.people[0].wastedFood==1 && wet.people[0].provisions==1 && wet.people[0].foodExpiry==420);
    assert(loaded.restore(dry.snapshot()));
    for(int t=0;t<17;++t) tick(loaded);
    auto& result=loaded.people[0];
    assert(result.provisions==2 && !result.sticks && result.lots.back().expiry==501);
    assert(result.lots.back().mold==27 && result.lots.back().preparation==Preparation::Dried);
    assert(dry.restore(loaded.snapshot()));
    result.tendStores(501,false);
    assert(result.wastedFood==2 && !result.provisions);
    std::cout<<"Fruit raw 181 smoked 349 (12s one stick) / raw 420 dried 501 (18s no fuel) / interrupted loss 1\n";
}

int main(){
    surplus();
    offlineCampfire();
    woodlandMeal();
    woodlandTrial();
    localSeasons();
    migration();
    exposure();
    namedHarvest();
    Storm world(473,false,8);
    world.settle();
    Storm loaded;
    auto meadow=world.assessGround({220,-280}),rock=world.assessGround({-215,-240});
    auto shore=world.assessGround({-260,180}),wood=world.assessGround({20,-185});
    assert(meadow.habitat==Habitat::Meadow && wood.habitat==Habitat::Woodland);
    assert(shore.habitat==Habitat::Shore && rock.habitat==Habitat::Upland);
    assert(meadow.planting>rock.planting && rock.suitability>meadow.suitability && shore.flood>.8);
    assert(Storm::affinity(Storm::Bear,wood)>Storm::affinity(Storm::Bear,meadow));
    assert(Storm::affinity(Storm::Hare,meadow)>Storm::affinity(Storm::Hare,rock));
    assert(timber(Oak).effort>timber(Willow).effort && timber(Oak).renew>timber(Birch).renew);
    if(world.terrainVersion==1){
        std::ofstream("Intermediate/Before17.txt")<<world.snapshot();
        std::cerr<<"Missing ecology generation and fox habitat in a new camp\n";
        return 1;
    }
    assert(world.terrainVersion==2);
    auto& first=world.people[0];
    first.task=Eat;first.hunger=.9;first.thirst=.8;
    first.known.set(0);first.pos=world.resources[1];
    world.turns=0;
    world.harvest[Berries]={0,10};
    world.step();
    assert(first.task==Drink);
    first.task=Think;
    auto& collector=world.people[0];
    for(int k=0;k<Storm::Loose;++k) assert(world.takeStone(collector)==1);
    assert(world.needsPick() && !world.takeStone(collector));
    collector.tool=true;
    assert(world.takeStone(collector)==1);
    collector.tool=false;
    world.time=90;world.growPlants();
    assert(world.takeStone(collector)==1 && world.needsPick() && world.bankStone==8);
    assert(std::any_of(world.beasts.begin(),world.beasts.end(),[](auto& b){
        return std::string(b.species())=="Fox";
    }));
    assert(loaded.restore(world.snapshot()) && loaded.snapshot()==world.snapshot());
    Storm moving(473,false,8);
    moving.settle();
    int changes=0;
    for(int tick=0;tick<1600;++tick){
        if(tick%160==0) assert(loaded.restore(moving.snapshot()));
        moving.step();loaded.step();
        if(tick%160==1) assert(moving.snapshot()==loaded.snapshot());
        for(auto& b:moving.beasts) if(b.kind==Storm::Fox && b.activity!="Roaming") ++changes;
    }
    assert(changes && moving.roofs()>0);
    for(unsigned key:{731,473,882,97,1907}){
        Storm a(key,false,8),b(key,false,8);
        a.settle();b.settle();
        assert(a.snapshot()==b.snapshot());
        for(auto node:a.resources) assert(a.reachable(node));
        int zones[4]{},woods[4]{};
        for(int x=-490;x<=490;x+=10) for(int y=-490;y<=490;y+=10){
            auto g=a.assessGround({double(x),double(y)});
            ++zones[int(g.habitat)];
            for(double value:{g.moisture,g.flood,g.fertility,g.stability,g.slope,g.drainage,g.suitability,g.planting})
                assert(value>=0 && value<=1);
        }
        for(int count:zones) assert(count>0);
        auto shore=a.assessGround({15,a.channel(15)});
        assert(shore.flood>.6 && shore.suitability<.4);
        for(auto& tree:a.trees){
            assert(a.dryTreeSite(tree.pos) && !a.corridor(tree.pos));
            ++woods[tree.species];
        }
        b.density=.45;b.rebuild();
        auto sparse=trunks(b),normal=trunks(a);
        b.density=1.5;b.rebuild();
        auto dense=trunks(b);
        assert(sparse<normal && normal<dense);
        assert(loaded.restore(b.snapshot()) && loaded.snapshot()==b.snapshot() && trunks(loaded)==dense);
        std::cout<<key<<" zones";
        for(auto n:zones) std::cout<<" "<<n;
        std::cout<<" timber";
        for(auto n:woods) std::cout<<" "<<n;
        std::cout<<" trunks "<<sparse<<" "<<normal<<" "<<dense<<"\n";
        auto& tree=a.trees[0];
        a.extract(tree,tree.stock,a.people[0]);
        assert(!tree.stock && tree.ready>0);
        for(auto& c:a.harvest) assert(c.take(0,20));
        a.time=5*((tree.ready+4)/5);
        a.growPlants();
        assert(tree.stock==1);
        for(int k=0;k<ProductCount;++k) assert(a.harvest[k].units==crops[k].capacity);
        assert(loaded.restore(a.snapshot()) && loaded.snapshot()==a.snapshot());
    }
}
