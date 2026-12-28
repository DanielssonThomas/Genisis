#include "../Source/Genisis/Inventory/BarterReview.h"
#include "../Source/Genisis/Storage/Replay.h"
#include <cassert>
#include <iostream>

using namespace Clearing;
using Good=Storm::Good;

static void exchange(){
    auto s=barterClearing();
    auto& seller=s.people[1];
    seller.sticks=1;
    seller.packWood.add(Oak,1);
    auto expiry=s.people[0].foodExpiry;
    assert(s.commit(0,{"barter-timber",2},s.options(0)));
    assert(!s.people[0].provisions && s.ownedStock(1,Good::Food)==1);
    assert(!s.collectStock(2,1) && !s.collectStock(3,1));
    Storm copy;
    assert(copy.restore(s.snapshot()) && copy.snapshot()==s.snapshot());
    auto reply=copy.options(1);
    assert(copy.commit(1,{"accept",1},reply));
    assert(!copy.commit(1,{"accept",1},reply));
    assert(!copy.ownedStock(1,Good::Food) && !copy.ownedStock(2,Good::Stick));
    assert(copy.people[0].sticks==1 && copy.people[0].packWood.count[Oak]==1);
    assert(copy.people[1].provisions==1 && copy.people[1].foodExpiry==expiry);

    assert(s.commit(1,{"decline",1},s.options(1)));
    assert(!s.commit(1,{"accept",1},reply));
    assert(s.people[0].provisions==1 && s.people[0].foodExpiry==expiry);
    assert(!s.people[0].offer.goods.units && !s.people[0].sticks);
    assert(seller.sticks==1 && seller.packWood.count[Oak]==1 && !seller.provisions);
}

static void paidWork(){
    auto s=barterClearing();
    assert(s.commit(0,{"hire-wood",2},s.options(0)));
    assert(s.commit(1,{"accept",1},s.options(1)));
    assert(!s.people[1].provisions && s.ownedStock(1,Good::Food)==1);
    assert(!s.collectStock(2,1));
    Storm interrupted;
    assert(interrupted.restore(s.snapshot()) && interrupted.snapshot()==s.snapshot());
    interrupted.controlled[0]=interrupted.controlled[1]=true;
    interrupted.release(1);
    interrupted.step();
    assert(interrupted.people[0].provisions==1 && !interrupted.people[1].provisions);
    assert(!interrupted.people[0].sticks && interrupted.trees[0].stock==6);

    s.step();
    assert(s.trees[0].stock==5 && s.people[0].packWood.count[Oak]==1);
    assert(s.people[0].sticks==1 && !s.people[1].sticks);
    assert(!s.ownedStock(1,Good::Food) && s.people[1].provisions==1);
    Storm settled;
    assert(settled.restore(s.snapshot()));
    settled.controlled[0]=settled.controlled[1]=true;
    settled.step();
    assert(!settled.collectStock(2,1) && settled.people[1].provisions==1);
    assert(settled.people[0].sticks==1 && settled.trees[0].stock==5);
}

static void expiryAndDistance(){
    auto s=barterClearing();
    assert(s.commit(0,{"hire-wood",2},s.options(0)));
    auto offer=s.snapshot();
    s.time=s.people[0].offer.deadline;
    s.tendOffer(s.people[0]);
    assert(s.people[0].provisions==1 && !s.people[1].provisions && s.inbox[1].sender<0);
    assert(!s.commit(1,{"accept",1},s.options(1)));

    assert(s.restore(offer));
    s.controlled[0]=s.controlled[1]=true;
    assert(s.commit(1,{"accept",1},s.options(1)));
    Storm expired=s;
    expired.time=expired.people[0].offer.deadline;
    expired.tendOffer(expired.people[0]);
    assert(expired.people[0].provisions==1 && !expired.people[1].provisions);
    assert(expired.trees[0].owner<0 && expired.trees[0].stock==6 && !expired.people[1].payer);

    s.people[0].pos={-10,0};
    s.step();
    assert(s.people[0].provisions==1 && !s.people[1].provisions);
    assert(!s.people[0].sticks && s.trees[0].stock==6 && s.trees[0].owner<0);
}

static void offline(){
    auto s=barterClearing();
    s.controlled[0]=s.controlled[1]=false;
    s.people[1].hunger=.48;
    s.people[1].sticks=1;
    s.people[1].packWood.add(Oak,1);
    s.step();
    assert(s.people[0].sticks==1 && !s.people[1].sticks && s.people[1].provisions==1);
}

static void replay(){
    auto s=barterClearing();
    Replay tape;
    const wchar_t* path=L"Intermediate/BarterReplay.txt";
    tape.begin(path,s);
    auto choose=[&](int i,Storm::Choice choice){
        s.observe(s.people[i]);
        assert(s.commit(i,choice,s.options(i)));
        tape.validated(s,i,choice,"trade");
        s.recordReflection(i,choice.action,"");
        s.decision(i,"Local","trade");
    };
    choose(0,{"hire-wood",2});
    choose(1,{"accept",1});
    tape.step(s);
    s.step();
    assert(tape.finish(s));
    std::ifstream in(path);
    Storm copy;
    assert(Replay::play(in,copy) && copy.snapshot()==s.snapshot());
}

int main(){
    expiryAndDistance();
    offline();
    replay();
    exchange();
    paidWork();
    std::cout<<"Barter and paid work passed\n";
}
