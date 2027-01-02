#include "../Source/Genisis/Storage/Replay.h"
#include <cassert>
#include <filesystem>
#include <iostream>
#include <memory>
using namespace Clearing;
using Good=Storm::Good;

static void previousGift(Storm s){
    // Schema 24 recorded only the prompt. Reproduce its command and compare
    // the historical end checkpoint before continuing on current rules.
    std::stringstream tape;
    tape<<std::setprecision(17)<<"ClearingReplay 7 "<<std::quoted(s.snapshot(24))
        <<"\nC 0 "<<s.start<<' '<<s.end<<' '<<int(s.weather)<<' '<<s.intensity
        <<" 0 7 0 \"offer-food\" 2 \"meal\" \"\" 0 0 0 \"\" \"\"";
    s.observe(s.people[0]);
    s.replayBeforeStock=true;
    assert(s.commit(0,{"offer-food",2},s.options(0)));
    s.decision(0,"Local","meal");
    tape<<"\nE 0 "<<s.start<<' '<<s.end<<' '<<int(s.weather)<<' '<<s.intensity
        <<" 0 7 "<<std::quoted(s.snapshot(24))<<'\n';
    Storm copy;
    assert(Replay::play(tape,copy) && !copy.replayBeforeStock);
    assert(copy.people[0].provisions==1 && !copy.people[0].offer.goods.units);
    assert(copy.commit(1,{"accept",1},copy.options(1)) && copy.people[1].provisions==1);
}

static void pendingGift(){
    Storm s(731,false,3,Forest);
    for(int i=0;i<s.size();++i){
        s.people[i].pos={};
        s.controlled[i]=true;
        s.observe(s.people[i]);
    }
    auto& owner=s.people[0];
    owner.gatherFood(s.time);
    previousGift(s);
    assert(s.commit(0,{"offer-food",2},s.options(0)));
    assert(!owner.provisions && s.ownedStock(1,Good::Food)==1 && owner.offer.claimant==2);
    Storm copy;
    assert(copy.restore(s.snapshot()) && copy.snapshot()==s.snapshot());
    Storm displaced=copy;
    displaced.inbox[1]={2,displaced.time+20,{"invite",2}};
    displaced.tendOffer(displaced.people[0]);
    assert(displaced.people[0].provisions==1 && !displaced.people[0].offer.goods.units);
    assert(displaced.inbox[1].sender==2 && !displaced.collectStock(2,1));
    Storm invalid=copy;
    auto& permission=invalid.people[0].offer;
    permission.claimant=permission.permitted[0]=invalid.size()+1;
    auto original=s.snapshot();
    assert(!s.restore(invalid.snapshot()) && s.snapshot()==original);
    assert(!copy.collectStock(3,1) && !copy.interact(2,0,Gift));
    assert(copy.commit(1,{"accept",1},copy.options(1)));
    assert(!copy.collectStock(2,1) && !copy.ownedStock(1,Good::Food) && copy.people[1].provisions==1);
    assert(copy.agreements.back().kind==Gift && copy.agreements.back().outcome==1);
    auto stale=s.options(1);
    assert(s.revokeStock(1) && owner.provisions==1 && !s.awaitingAnswer(0));
    assert(!s.commit(1,{"accept",1},stale));
}

static void voluntaryGift(){
    Storm s(73,false,2);
    auto& donor=s.people[0];
    auto& recipient=s.people[1];
    donor.pos=recipient.pos={};
    donor.gatherFood(s.time);
    donor.consent=false;
    auto denied=s.snapshot();
    assert(!s.interact(1,0,Gift) && s.snapshot()==denied);
    donor.consent=true;
    assert(s.interact(1,0,Gift));
    assert(recipient.provisions==1 && recipient.foodExpiry==donor.foodExpiry && !donor.provisions);
    assert(s.agreements.back().kind==Gift && s.agreements.back().outcome==1);
    Storm next;
    assert(next.restore(s.snapshot()) && next.snapshot()==s.snapshot());
    next.people[1].eatStored(next.time);
    assert(!next.people[1].provisions && !next.people[0].provisions);
}

static void releaseStock(){
    Storm s(97,false,3);
    s.settle();
    s.turns=0;
    s.beasts.clear();
    auto& owner=s.people[0];
    auto& recipient=s.people[1];
    for(auto& p:s.people) p.pos={};
    owner.stone=1;
    assert(s.offerStock(1,{2,3},Good::Stone,1));
    assert(s.reserveStock(2,1) && s.revokeStock(1));
    assert(owner.stone==1 && !s.collectStock(2,1) && !s.revokeStock(1));

    owner.skills.set(Bucket);
    owner.water=2;
    assert(s.offerStock(1,{2},Good::Water,1) && s.reserveStock(2,1));
    assert(!s.collectStock(2,1) && !recipient.water);
    recipient.skills.set(Bucket);
    recipient.consent=false;
    auto refused=s.snapshot();
    assert(!s.collectStock(2,1) && refused==s.snapshot());
    recipient.consent=true;
    assert(s.collectStock(2,1) && owner.water==1 && recipient.water==1);

    owner.skills.set(Barrel);
    owner.barrel=true;
    owner.receiveStock(Inventory::serving(Inventory::FoodGroup::Fruit,s.time+120,5));
    assert(s.offerStock(1,{2},Good::Food,1) && s.reserveStock(2,1));
    assert(owner.provisions==4 && s.collectStock(2,1));
    assert(recipient.foodExpiry==s.time+120 && recipient.provisions==1);
    recipient.eatStored(s.time);
    owner.takeStock(Good::Food,4);
    owner.receiveStock(Inventory::serving(Inventory::FoodGroup::Roots,s.time+1,5));
    assert(s.offerStock(1,{2},Good::Food,5));
    assert(!s.interact(1,0,Gift) && !recipient.provisions);
    assert(s.reserveStock(2,1));
    s.step();
    assert(!s.collectStock(2,1) && !s.revokeStock(1));
    assert(!s.ownedStock(1,Good::Food) && !s.ownedStock(2,Good::Food));
}

static void departure(){
    Storm s(197,false,4);
    auto& owner=s.people[0];
    owner.fibre=2;
    owner.sticks=1;
    owner.packWood.add(Oak,1);
    assert(s.offerStock(1,{2,3},Good::Fibre,2));
    assert(s.reserveStock(2,1) && s.leave(1));
    assert(!s.collectStock(2,1) && s.reserveStock(3,1));
    assert(s.leave(2) && owner.fibre==2 && !s.revokeStock(1));
    assert(s.offerStock(1,{4},Good::Stick,1) && s.reserveStock(4,1));
    assert(s.leave(0) && owner.sticks==1 && owner.packWood.count[Oak]==1);
    assert(!s.collectStock(4,1));
    Storm copy;
    assert(copy.restoreRoster(s.snapshot()) && copy.snapshot()==s.snapshot());
}

static void timeoutReplay(){
    Storm s(97,false,3);
    s.settle();
    s.turns=0;
    s.beasts.clear();
    for(int i=0;i<s.size();i++) s.controlled[i]=true;
    s.people[0].fibre=1;
    assert(s.offerStock(1,{2,3},Good::Fibre,1));
    assert(s.reserveStock(3,1));
    auto active=s.snapshot();
    Storm malformed=s;
    malformed.people[0].offer.claimant=1;
    assert(!s.restore(malformed.snapshot()) && s.snapshot()==active);
    malformed.people[0].offer.claimant=2;
    malformed.people[0].offer.goods.species.add(Oak,1);
    assert(!s.restore(malformed.snapshot()) && s.snapshot()==active);

    Replay tape;
    const auto path=L"Intermediate/InventoryReplay.txt";
    tape.begin(path,s);
    assert(tape.out.is_open());
    for(int tick=0;tick<Storm::offerLifetime;++tick){
        tape.step(s);
        s.step();
    }
    assert(s.people[0].fibre==1 && !s.collectStock(3,1) && !s.revokeStock(1));
    assert(tape.finish(s));
    Storm copy;
    {
        std::ifstream input(path);
        assert(Replay::play(input,copy));
    }
    std::filesystem::remove(path);
    assert(copy.snapshot()==s.snapshot());
}

static void sharedPack(){
    Storm s(97,false,4);
    s.settle();
    s.turns=0;
    s.beasts.clear();
    for(auto& p:s.people) p.pos={};
    auto& owner=s.people[0];
    owner.skills.set(Branches);
    auto& stand=s.trees[0];
    stand={Point{10,0},6,-1,Oak,0};
    s.rebuild();
    owner.pos=stand.pos;
    s.observe(owner);
    assert(s.study(0,4,0));
    // This step can also reserve a lot. Schema 24 predates the new rooms.
    s.historicalRooms=true;
    s.step();
    s.historicalRooms=false;
    for(auto& actor:s.people) assert(!actor.project.spacious);
    assert(owner.sticks==1 && stand.stock==5 && owner.packWood.count[Oak]==1);
    for(auto& p:s.people) p.pos={};
    owner.wood=1;
    owner.deliveries[0]=Birch;
    owner.project.design=Construction::Byre;
    owner.project.fitted=1;
    owner.project.fittings.add(Willow,1);
    // This fixture represents schema 24, before species were recorded.
    for(auto& id:s.plantIds) id=PlantSpecies::Unknown;
    auto before=s.snapshot();
    Storm previous;
    assert(previous.restore(s.snapshot(24)) && previous.snapshot()==before);

    auto mass=owner.mass(),space=owner.spaceLeft();
    assert(!s.offerStock(1,{2,3},Good::Stick,2));
    assert(s.snapshot()==before);
    assert(s.offerStock(1,{2,3},Good::Stick,1));
    assert(owner.mass()==mass && owner.spaceLeft()==space);
    assert(!owner.sticks && !owner.ready(Timber) && s.ownedStock(1,Good::Stick)==1);
    auto protectedStock=s.snapshot();
    owner.consume(Timber);
    assert(s.snapshot()==protectedStock);
    assert(s.reserveStock(2,1));
    auto held=s.snapshot();
    assert(previous.restore(s.snapshot(24)) && previous.snapshot()==before);
    assert(previous.restore(s.snapshot(25)) && previous.snapshot()==held);
    assert(!s.offerStock(1,{2},Good::Stick,1));
    assert(!s.reserveStock(3,1) && !s.collectStock(3,1));
    assert(!s.reserveStock(4,1) && !s.collectStock(4,1));
    assert(!s.collectStock(0,1) && !s.collectStock(2,99));
    assert(!s.reserveStock(2,1) && !s.collectStock(1,1));
    assert(s.snapshot()==held);

    Storm copy;
    assert(copy.restore(held) && copy.snapshot()==held);
    auto& recipient=copy.people[1];
    recipient.stone=25;
    auto full=copy.snapshot();
    assert(!copy.collectStock(2,1) && copy.snapshot()==full);
    recipient.stone=0;
    recipient.pos={60,60};
    assert(!copy.collectStock(2,1));
    recipient.pos={};
    assert(copy.collectStock(2,1));
    assert(copy.ownedStock(1,Good::Stick)==0 && copy.ownedStock(2,Good::Stick)==1);
    assert(recipient.packWood.count[Oak]==1);
    assert(copy.people[0].deliveries[0]==Birch && copy.people[0].project.fittings.count[Willow]==1);
    assert(s.restore(copy.snapshot()) && !s.collectStock(2,1));
    assert(!s.reserveStock(3,1));
    assert(s.people[1].id==2);
    assert(s.people[1].ready(Timber));
    s.people[1].consume(Timber);
    assert(!s.ownedStock(2,Good::Stick) && !s.people[1].packWood.count[Oak]);
    assert(copy.restore(s.snapshot()) && !copy.ownedStock(2,Good::Stick));
    for(int tick=0;tick<45;++tick){s.step();copy.step();}
    assert(copy.snapshot()==s.snapshot());
}

static void carryingGear(){
    Storm world(97,false,3);
    auto& learner=world.people[0];
    const double empty=learner.mass();
    learner.discover(Pack,2);
    assert(learner.skills[Pack] && learner.teacher[Pack]==2);
    assert(!learner.pack && learner.mass()==empty);
    assert(std::abs(learner.spaceLeft()-4.)<1e-8);
    learner.dressedStone=1;
    assert(std::abs(learner.mass()-empty-3.)<1e-8);
    assert(std::abs(learner.volume()-1.2)<1e-8);

    // Saved knowledge and physical gear were independent fields in format 45.
    auto& carrier=world.people[1];
    carrier.skills.set(Pack);
    carrier.pack=true;
    carrier.stone=25;
    const auto loaded=carrier.mass();
    assert(carrier.spaceLeft()==0 && std::abs(carrier.volume()-15.)<1e-8);
    Storm migrated;
    assert(migrated.restore(world.snapshot(45)));
    assert(migrated.people[0].skills[Pack] && !migrated.people[0].pack);
    assert(migrated.people[1].pack && migrated.people[1].stone==25);
    assert(migrated.people[1].mass()==loaded);

    // Compare identical cargo on the same route, changing only the equipment.
    carrier.pos={};
    Storm overloaded=world;
    auto& walker=overloaded.people[1];
    walker.pack=false;
    assert(std::abs(loaded-walker.mass()-1.2)<1e-8);
    assert(!world.travel(carrier,{10,0},1.));
    assert(!overloaded.travel(walker,{10,0},1.));
    assert(walker.pos.x>0 && walker.pos.x<carrier.pos.x);
    assert(walker.stone==25 && walker.volume()==carrier.volume());
    Storm& resumed=migrated;
    assert(resumed.restore(overloaded.snapshot()));
    assert(resumed.snapshot()==overloaded.snapshot());
    assert(!resumed.people[1].pack && resumed.people[1].stone==25);
}

// Match seed, route and carrier. Only the seventh stone exceeds pocket space.
static void stockStrain(){
    int hurt=0;
    for(unsigned seed=97;seed<113;++seed){
        Storm world(seed,false,1);
        auto& walker=world.people[0];
        world.controlled[0]=true;
        walker.pos={-24,12};
        world.destination[0]={24,12};
        walker.task=Walk;
        walker.stone=7;
        assert(!walker.load && walker.overloaded() && !walker.injury);
        const auto checkpoint=world.snapshot();
        auto trip=[&](Storm& camp,bool stationary=false){
            auto& carrier=camp.people[0];
            const int stones=carrier.stone;
            const int injury=carrier.injury;
            const auto start=carrier.pos;
            for(int tick=0;tick<24;++tick){
                const auto before=carrier.pos;
                if(stationary) camp.destination[0]=before;
                carrier.task=Walk;
                camp.step();
                assert(carrier.stone==stones && !carrier.load);
                assert(carrier.injury>=injury);
                if(stationary) assert(carrier.pos.distance(before)==0);
                if(carrier.injury>injury){
                    assert(carrier.pos.distance(before)>0);
                    return tick;
                }
            }
            assert(stationary || carrier.pos.distance(start)>0);
            return -1;
        };
        auto copy=std::make_unique<Storm>();
        auto reload=[&](){
            assert(copy->restore(checkpoint));
            copy->controlled[0]=true;
            return &copy->people[0];
        };
        reload()->stone=6;
        assert(!copy->people[0].overloaded() && trip(*copy)==-1);
        reload();
        assert(trip(*copy,true)==-1);
        reload();
        copy->replayBeforeGear.active=true;
        assert(trip(*copy)==-1);
        reload()->injury=20;
        trip(*copy);

        // Repeated path calls without a clock tick must not buy extra rolls.
        const auto origin=walker.pos;
        for(int attempt=0;attempt<32;++attempt){
            world.travel(walker,world.destination[0],.01);
            assert(!walker.injury && walker.stone==7);
        }
        walker.pos=origin;
        reload();
        const int observed=trip(world);
        assert(observed==trip(*copy));
        hurt+=observed>=0;
    }
    assert(hurt>0 && "Overloaded stone walkers never suffered strain");
}

static void knownPackTrial(){
    Storm world(97,false,3);
    auto& maker=world.people[0];
    maker.skills.set(Rope);
    maker.discover(Pack,1);
    maker.work=180;
    maker.nextTalk=world.time+40;
    maker.hunger=maker.thirst=0;
    maker.fibre=2;
    assert(!maker.pack && maker.ready(Pack));
    assert(world.canTry(maker,Pack) && "Knowing Pack must allow crafting a missing pack");
    assert(world.pursue(0) && maker.job.skill==Pack && maker.fibre==0);
}

// Basket knowledge is independent of historical technique indices.
// Keep this fixture buildable before the portable gear operations arrive.
template<class World>
static void craftedGear(World world){
    auto& maker=world.people[0];
    if constexpr(requires { maker.gear(); }){
        using Gear=decltype(maker.gear());
        const auto basket=Gear::Basket;
        const double empty=maker.mass();
        maker.fibre=1;

        maker.skills.reset(Rope);
        assert(!world.canTryGear(maker,basket));
        maker.skills.set(Rope);
        assert(world.canTryGear(maker,basket));
        // Select a failing first roll using the simulation's own odds.
        bool found=false;
        auto roll=world.trialsRng;
        for(int draw=0;draw<1000;++draw){
            if(int(roll()%100)>=world.trialOdds(maker)){
                found=true;
                break;
            }
            (void)world.trialsRng();
            roll=world.trialsRng;
        }
        assert(found);
        assert(world.startGearTrial(maker,basket));
        assert(!maker.fibre && maker.job.remaining==12);
        for(int tick=0;tick<12;++tick) assert(world.advanceJob(0));
        assert(!maker.fibre && !maker.knowsGear(basket));
        assert(!maker.gearCount(Gear::Basket) && !world.canTryGear(maker,basket));
        maker.fibre=1;
        assert(world.startGearTrial(maker,basket));
        for(int tick=0;tick<12;++tick) assert(world.advanceJob(0));
        assert(maker.knowsGear(basket) && !maker.fibre && maker.gearCount(Gear::Basket)==1);
        assert(world.equipGear(1,Gear::Basket));
        assert(maker.capacityLitres()==9 && std::abs(maker.mass()-empty-.6)<1e-8);

        maker.discover(Pack,1);
        assert(maker.skills[Pack] && !maker.gearCount(Gear::Pack));
        maker.fibre=1;
        assert(!world.canTry(maker,Pack));
        maker.fibre=2;
        assert(world.canTry(maker,Pack));
        maker.trials[Pack]=1; // The repeat attempt has guaranteed success.
        world.startTrial(maker,Pack);
        assert(!maker.fibre && maker.job.remaining==20);
        for(int tick=0;tick<20;++tick) assert(world.advanceJob(0));
        assert(maker.gearCount(Gear::Pack)==1 && maker.gearCount(Gear::Basket)==1);
        assert(world.equipGear(1,Gear::Pack));
        assert(maker.capacityLitres()==15 && std::abs(maker.mass()-empty-1.2)<1e-8);

        // Compare equal cargo with the same walker and route.
        maker.stone=10;
        maker.tired=0;
        world.legacy=false;
        auto trip=[&](Gear gear){
            World copy=world;
            auto& walker=copy.people[0];
            walker.pos={};
            if(walker.gear()!=gear) assert(copy.equipGear(1,gear));
            copy.legacyExposure(walker,true);
            assert(!copy.travel(walker,{10,0},1.));
            assert(walker.stone==10);
            return walker;
        };
        auto pockets=trip(Gear::Pockets);
        auto basketTrip=trip(Gear::Basket);
        auto packTrip=trip(Gear::Pack);
        assert(pockets.pos.x>0 && pockets.pos.x<.75*basketTrip.pos.x);
        assert(basketTrip.pos.x==packTrip.pos.x);
        assert(pockets.tired<basketTrip.tired && basketTrip.tired<packTrip.tired);
        assert(pockets.risk(0,0,false)>basketTrip.risk(0,0,false));

        for(auto& person:world.people) person.pos={};
        maker.stone=25;
        assert(world.offerStock(1,{2},Good::Stone,1));
        assert(world.reserveStock(2,1));
        assert(world.equipGear(1,Gear::Pockets));
        assert(maker.overloaded() && maker.stone==24 && world.ownedStock(1,Good::Stone)==25);
        assert(!world.dropStock(1,Good::Stone,25));
        assert(maker.offer.claimant==2 && maker.stone==24);
        auto& receiver=world.people[1];
        receiver.stone=6;
        assert(!world.collectStock(2,1));
        assert(!world.collectStock(3,1,true));
        assert(receiver.stone==6 && maker.offer.claimant==2);
        assert(world.collectStock(2,1,true));
        assert(receiver.overloaded() && receiver.stone==7 && !maker.offer.goods.units);
        assert(world.ownedStock(1,Good::Stone)==24);
        assert(!world.travel(receiver,{10,0},1.));
        assert(receiver.pos.x>0 && receiver.pos.x<.75 && receiver.stone==7);
        assert(world.dropStock(2,Good::Stone,1));
        assert(receiver.stone==6 && !receiver.overloaded() && world.placedStock(2,Good::Stone)==1);

        // Keep the extension-only check alongside the public checkpoint.
        Record writer;
        world.recordGear(writer);
        assert(writer.data && !writer.data.str().empty());
        World restored;
        assert(restored.restore(world.snapshot(45)));
        Record reader(writer.data.str());
        restored.recordGear(reader);
        assert(reader.data && restored.placedStock(2,Good::Stone)==1);
        const auto checkpoint=world.snapshot();
        assert(world.snapshot(47).starts_with("Genisis 2 47 0 0 "));
        assert(world.snapshot(48).starts_with("Genisis 2 48 0 0 "));
        assert(world.snapshot(49).starts_with("Genisis 2 49 0 0 "));
        assert(world.snapshot(50).starts_with("Genisis 2 50 0 0 "));
        assert(world.snapshot(68).starts_with("Genisis 2 68 0 0 "));
        assert(world.snapshot(69).starts_with("Genisis 2 69 0 0 "));
        assert(world.snapshot(70).starts_with("Genisis 2 70 0 0 "));
        assert(world.snapshot(71).starts_with("Genisis 2 71 0 0 "));
        assert(world.snapshot(72).starts_with("Genisis 2 72 0 0 "));
        assert(world.snapshot(73).starts_with("Genisis 2 73 0 0 "));
        assert(world.snapshot(78).starts_with("Genisis 2 78 0 0 "));
        assert(world.snapshot(79).starts_with("Genisis 2 79 0 0 "));
        assert(checkpoint.starts_with("Genisis 2 80 0 0 "));
        World loaded;
        assert(loaded.restore(checkpoint) && loaded.snapshot()==checkpoint);
        assert(loaded.placedStock(2,Good::Stone)==1 && loaded.people[0].equipment.size()==2);
        auto& owner=restored.people[0];
        assert(owner.gear()==Gear::Pockets && owner.stone==24 && owner.overloaded());
        assert(owner.gearCount(Gear::Basket)==1 && owner.gearCount(Gear::Pack)==1);
        auto placement=restored.people[1].pos;
        restored.people[1].pos={60,60};
        assert(!restored.pickUpStock(2,Good::Stone,1,true));
        restored.people[1].pos=placement;
        assert(restored.people[1].stone==6 && restored.pickUpStock(2,Good::Stone,1,true));
        assert(restored.people[1].stone==7 && !restored.placedStock(2,Good::Stone));
    }else{
        assert(false && "Missing portable carrying gear operations");
    }
}

static void gearReplay(int schema){
    Storm world(97,false,3);
    auto& p=world.people[0];
    p.skills.set(Pack);
    p.pack=true;
    p.stone=25;
    world.replayBeforeGear.active=schema<47;
    std::stringstream tape;
    tape<<std::setprecision(17)<<"ClearingReplay 8 "<<std::quoted(world.snapshot(schema));
    auto frame=[&](char kind){
        tape<<'\n'<<kind<<' '<<world.time<<' '<<world.start<<' '<<world.end<<' '<<int(world.weather)
            <<' '<<world.intensity<<' '<<world.phaseIndex<<' '<<Replay::mask(world.controlled)<<' ';
    };
    if(schema>=47){
        for(Storm::Choice choice:{Storm::Choice{"unequip"},Storm::Choice{"drop",int(Good::Stone)}}){
            frame('C');
            tape<<"0 "<<std::quoted(choice.action)<<' '<<choice.target<<R"( "" "" 0 0 0 "" "")";
            world.observe(p);
            assert(world.commit(0,choice,world.options(0)));
            world.recordReflection(0,choice.action,"");
            world.decision(0,"Local","");
        }
    }
    frame('S');
    tape<<Replay::mask(world.waiting)<<' '<<Replay::mask(world.fallback)<<" 0";
    world.step();
    frame('E');
    tape<<std::quoted(world.snapshot(schema))<<'\n';
    Storm copy;
    assert(Replay::play(tape,copy) && !copy.replayBeforeGear);
    assert(copy.snapshot(schema)==world.snapshot(schema));
    assert(copy.people[0].pack==(schema<47));
    assert(copy.placedStock(1,Good::Stone)==(schema<47?0:1));
}

static void carrierCheckpoint(Storm& trial){
    auto& carrier=trial.people[1];
    carrier.basket=true;
    carrier.equipment.push_back({Storm::Gear::Pack,carrier.pos});
    carrier.stone=4;
    assert(trial.dropStock(2,Good::Stone,1));
    assert(trial.offerStock(2,{3},Good::Stone,1) && trial.reserveStock(3,2));
    const auto saved=trial.snapshot();
    Storm loaded;
    assert(loaded.restore(saved) && loaded.snapshot()==saved);
    assert(loaded.people[0].job.remaining==11 && loaded.people[1].offer.claimant==3);
    assert(loaded.people[1].basket && loaded.placedStock(2,Good::Stone)==1);
    auto malformed=saved;
    // Earlier schemas can also change the width of fields before gear.
    Storm copy=trial;
    Record writer;
    copy.recordGear(writer);
    const auto gear=writer.data.str();
    assert(writer.data && gear.starts_with("3 1 0 0 1 "));
    const auto offset=saved.find(gear);
    assert(offset!=std::string::npos && saved.find(gear,offset+1)==std::string::npos);
    malformed[offset+2]='2';
    assert(!loaded.restore(malformed) && loaded.snapshot()==saved);
    for(int damage=0;damage<3;++damage){
        Storm bad=trial;
        if(!damage) bad.people[1].pack=true;
        if(damage==1) bad.people[0].job.remaining=13;
        if(damage==2) bad.people[0].basketTrials=0;
        assert(!loaded.restore(bad.snapshot()) && loaded.snapshot()==saved);
    }
    assert(!loaded.restore(trial.snapshot(46)) && loaded.snapshot()==saved);
}

template<class World>
static void gearChoices(World world){
    if constexpr(requires { world.gearMenuActive(); }){
        using Gear=typename World::Gear;
        using Choice=typename World::Choice;
        for(auto& p:world.people) p.pos={};
        auto listed=[](const World& s,int actor,Choice action){
            auto choices=s.menu(actor);
            return std::find(choices.begin(),choices.end(),action)!=choices.end();
        };
        auto choose=[&](int actor,Choice action){
            assert(listed(world,actor,action));
            assert(world.commit(actor,action,world.options(actor)));
        };
        auto& maker=world.people[0];
        maker.fibre=1;
        maker.skills.set(Rope);
        const Choice weave{"weave-basket"};
        assert(world.gearMenuActive() && listed(world,0,weave));
        maker.skills.reset(Rope);
        assert(!listed(world,0,weave));
        maker.skills.set(Rope);
        World historical=world;
        historical.replayBeforeGear.active=true;
        assert(!listed(historical,0,weave));
        assert(!historical.commit(0,weave,historical.options(0)));
        assert(historical.people[0].fibre==1);
        World trial=world;
        assert(listed(trial,0,weave) && trial.commit(0,weave,trial.options(0)));
        auto& worker=trial.people[0];
        assert(worker.job.type==78 && worker.job.remaining==12 && !worker.fibre);
        assert(trial.advanceJob(0));
        carrierCheckpoint(trial);
        trial.cancelJob(0);
        assert(worker.job.type<0 && !worker.fibre && !worker.gearCount(Gear::Basket));

        auto& carrier=world.people[1];
        carrier.equipment={{Gear::Basket,{3,0}},{Gear::Pack,{4,0}}};
        choose(1,{"equip-basket"});
        assert(carrier.gear()==Gear::Basket && !listed(world,1,{"equip-pack"}));
        carrier.pos={1,0};
        choose(1,{"equip-pack"});
        assert(carrier.gear()==Gear::Pack && carrier.gearCount(Gear::Basket)==1);
        carrier.stone=6;
        maker.stone=1;
        assert(world.offerStock(1,{2},Good::Stone,1) && world.reserveStock(2,1));
        choose(1,{"unequip"});
        assert(carrier.gear()==Gear::Pockets && carrier.stone==6);
        const Choice accept{"accept-overload",1};
        World refused=world;
        assert(refused.commit(1,{"refuse-stock",1},refused.options(1)));
        assert(refused.people[1].stone==6 && refused.ownedStock(1,Good::Stone)==1);
        assert(!refused.people[0].offer.claimant && !listed(world,2,accept));
        const auto safeRisk=carrier.risk(0,0,false);
        choose(1,accept);
        assert(carrier.stone==7 && carrier.overloaded() && !world.ownedStock(1,Good::Stone));
        assert(carrier.risk(0,0,false)>safeRisk+.1);
        assert(world.offerStock(2,{3},Good::Stone,1) && world.reserveStock(3,2));
        const int stone=int(Good::Stone);
        choose(1,{"drop",stone});
        assert(carrier.stone==5 && carrier.offer.claimant==3 && carrier.offer.goods.units==1);
        assert(world.placedStock(2,Good::Stone)==1 && !carrier.overloaded());
        carrier.pos={60,60};
        assert(!listed(world,1,{"pickup-overload",stone}));
        carrier.pos={1,0};
        choose(1,{"pickup-overload",stone});
        assert(carrier.stone==6 && carrier.overloaded() && !world.placedStock(2,Good::Stone));
        assert(carrier.offer.claimant==3 && carrier.offer.goods.units==1);
    }else{
        assert(false && "Missing carrying choices");
    }
}

static void floodedSupplyTrip(){
    Storm world(731,false,30,Marsh);
    world.time=world.start;
    world.legacy=false;
    auto& p=world.people[0];
    p.pos={-14,3};
    p.task=Eat;
    Point goal{8,-10};
    assert(world.flooded({0,-5.27}));
    assert(!world.navigate(p,goal,1.) && p.divert && p.pos.y>3);
}

int main(){
    floodedSupplyTrip();
    pendingGift();
    voluntaryGift();
    sharedPack();
    releaseStock();
    departure();
    timeoutReplay();
    carryingGear();
    gearReplay(45);
    gearReplay(46);
    gearReplay(47);
    stockStrain();
    knownPackTrial();
    craftedGear(Storm(97,false,3));
    gearChoices(Storm(97,false,3));
    std::cout<<"Shared pack inventory passed\n";
}
