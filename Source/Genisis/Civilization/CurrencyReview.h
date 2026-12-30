#pragma once
#include "BronzeReview.h"

namespace Clearing {
// Seed 97 supplies real ore, casting and axe work. Bring two adults together
// with controlled packs and settle the ordinary stick-for-food exchange twice.
inline bool currencyMarket(Storm& world){
    world.fireside=true;
    for(int i=0;i<2;++i){
        auto& p=world.people[i];
        world.revokeStock(p.id);
        world.cancelJob(i);
        world.release(i);
        p.hunger=p.thirst=p.tired=.2;
        p.pos={10,0};
        p.pack=true;
        if(p.provisions) p.takeStock(Inventory::Good::Food,p.provisions);
    }
    auto& buyer=world.people[0];
    auto& seller=world.people[1];
    if(!buyer.canCarry(Inventory::Good::Stick,1) || !seller.canCarry(Inventory::Good::Stick,1)) return false;
    buyer.gatherFood(world.time);
    Inventory::Batch stick{Inventory::Good::Stick,1};
    stick.species.add(Oak,1);
    seller.receiveStock(stick);
    return world.trade(0,1,"barter-timber") && world.trade(1,0,"barter-timber") &&
           world.currencyReady() && !world.currency.adopted();
}

inline bool currencyRefusal(Storm& world,bool beforeEntrances=false){
    if(!beforeBronze(world,beforeEntrances) || afterBronze(world)<0 || !currencyMarket(world)) return false;
    for(auto& p:world.people){
        p.trust=0;
        for(auto& relation:p.ties) relation.trust=relation.thanks=relation.anger=0;
    }
    return !world.proposeCurrency() && world.currency.opponents && !world.currency.adopted() &&
           world.trade(0,1,"barter-timber");
}

inline bool currencyAgreement(Storm& world){
    for(auto& p:world.people) p.trust=1;
    int issuer=world.nominateIssuer();
    if(issuer<0) return false;
    world.people[(issuer+1)%world.size()].trust=0;
    return world.proposeCurrency() && world.currency.adopted() && world.currency.opponents &&
           !world.modelDecisions;
}

// Controlled market opening. The seed supplies the bronze and the ballot.
// Only the meeting, willingness and one identified stick each are staged.
inline bool paymentMarket(Storm& s){
    if(!s.currency.adopted()) return false;
    int issuer=s.currency.issuer-1;
    int seller=issuer==0?1:0;
    int outsider=(issuer+1)%s.size();
    if(outsider==seller || !s.currency.accepts(seller+1) || !s.currency.opponents.contains(outsider)) return false;
    if(s.talking()) s.closeChat("Meeting at the timber market");
    for(int i:{issuer,seller,outsider}){
        auto& p=s.people[i];
        s.revokeStock(p.id);
        s.cancelJob(i);
        s.release(i);
        p.pos={10,0};
        p.hunger=p.thirst=p.tired=.2;
        p.consent=p.pack=true;
        s.controlled[i]=true;
        if(i!=issuer){
            if(p.sticks) p.takeStock(Inventory::Good::Stick,p.sticks);
            Inventory::Batch stick{Inventory::Good::Stick,1};
            stick.species.add(Oak,1);
            p.receiveStock(stick);
        }
    }
    return s.paymentParticipant(issuer) && s.paymentParticipant(seller) && s.paymentParticipant(outsider);
}
}
