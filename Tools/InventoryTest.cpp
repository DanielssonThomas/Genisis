#include "../Source/Genisis/Storage/Replay.h"
#include <cassert>
#include <filesystem>
#include <iostream>
using namespace Clearing;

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

template<class Camp> static void releaseStock(){
    using Good=typename Camp::Good;
    Camp s(97,false,3);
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

template<class Camp> static void timeoutReplay(){
    Camp s(97,false,3);
    s.settle();
    s.turns=0;
    s.beasts.clear();
    s.controlled.fill(true);
    s.people[0].fibre=1;
    assert(s.offerStock(1,{2,3},Camp::Good::Fibre,1));
    assert(s.reserveStock(3,1));
    auto active=s.snapshot();
    Camp malformed=s;
    malformed.people[0].offer.claimant=1;
    assert(!s.restore(malformed.snapshot()) && s.snapshot()==active);
    malformed.people[0].offer.claimant=2;
    malformed.people[0].offer.goods.species.add(Oak,1);
    assert(!s.restore(malformed.snapshot()) && s.snapshot()==active);

    Replay tape;
    const auto path=L"Intermediate/InventoryReplay.txt";
    tape.begin(path,s);
    assert(tape.out.is_open());
    for(int tick=0;tick<Camp::offerLifetime;++tick){
        tape.step(s);
        s.step();
    }
    assert(s.people[0].fibre==1 && !s.collectStock(3,1) && !s.revokeStock(1));
    assert(tape.finish(s));
    Camp copy;
    {
        std::ifstream input(path);
        assert(Replay::play(input,copy));
    }
    std::filesystem::remove(path);
    assert(copy.snapshot()==s.snapshot());
}

template<class Camp> static void sharedPack(){
    Camp s(97,false,4);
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
    Camp previous;
    assert(previous.restore(s.snapshot(Storm::CurrentSchema-1)) && previous.snapshot()==before);

    if constexpr(requires {typename Camp::Good;}){
        using Good=typename Camp::Good;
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
        assert(previous.restore(s.snapshot(Storm::CurrentSchema-1)) && previous.snapshot()==before);
        assert(!s.offerStock(1,{2},Good::Stick,1));
        assert(!s.reserveStock(3,1) && !s.collectStock(3,1));
        assert(!s.reserveStock(4,1) && !s.collectStock(4,1));
        assert(!s.collectStock(0,1) && !s.collectStock(2,99));
        assert(!s.reserveStock(2,1) && !s.collectStock(1,1));
        assert(s.snapshot()==held);

        Camp copy;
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
        releaseStock<Camp>();
        timeoutReplay<Camp>();
    } else {
        std::cerr<<"Missing inventory reservation for two actors offering one pack stick\n";
        std::exit(1);
    }
}

int main(){
    voluntaryGift();
    sharedPack<Storm>();
    std::cout<<"Shared pack inventory passed\n";
}
