#pragma once
#include "BarterReview.h"

namespace Clearing {
inline Storm professionClearing(int customer=0){
    auto s=barterClearing();
    auto& buyer=s.people[customer];
    auto& maker=s.people[1-customer];
    s.controlled[0]=s.controlled[1]=false;
    maker.takeStock(Inventory::Good::Food,maker.provisions);
    buyer.takeStock(Inventory::Good::Food,buyer.provisions);
    const int expiry=s.time+600;
    buyer.receiveStock(Inventory::serving(Inventory::FoodGroup::Pulses,expiry,2));
    buyer.hunger=buyer.thirst=buyer.tired=.1;
    maker.hunger=.48;
    maker.thirst=maker.tired=.1;
    maker.discover(Rope);
    maker.completeTrial(Pack);
    maker.discover(Masonry);
    maker.discover(StoneAxe);
    const auto& axe=recipes[StoneAxe];
    maker.sticks=2*axe.sticks;
    maker.packWood.add(Oak,maker.sticks);
    maker.stone=2*axe.stone;
    maker.fibre=2*axe.fibre;
    // Exhaust the normal loose yield. The stocked shelves now need a tool.
    auto& gatherer=s.people[2];
    while(s.looseCount()>0){
        int count=s.takeStone(gatherer);
        if(!count) break;
        gatherer.stone+=count;
    }

    return s;
}
}
