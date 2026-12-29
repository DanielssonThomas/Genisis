#include "../Source/Genisis/Storage/Replay.h"
#include <cassert>
#include <filesystem>
#include <iostream>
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
    owner.gatherFood(s.time);
    owner.foodExpiry=s.time+120;
    assert(s.offerStock(1,{2},Good::Food,1) && s.reserveStock(2,1));
    owner.gatherFood(s.time);
    assert(owner.provisions==4 && s.collectStock(2,1));
    assert(recipient.foodExpiry==s.time+120 && recipient.provisions==1);
    recipient.eatStored(s.time);
    owner.gatherFood(s.time);
    owner.foodExpiry=s.time+1;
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
    s.step();
    assert(owner.sticks==1 && stand.stock==5 && owner.packWood.count[Oak]==1);
    for(auto& p:s.people) p.pos={};
    owner.wood=1;
    owner.deliveries[0]=Birch;
    owner.project.design=Construction::Byre;
    owner.project.fitted=1;
    owner.project.fittings.add(Willow,1);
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

int main(){
    pendingGift();
    voluntaryGift();
    sharedPack();
    releaseStock();
    departure();
    timeoutReplay();
    carryingGear();
    std::cout<<"Shared pack inventory passed\n";
}
