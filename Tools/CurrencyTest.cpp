#include "../Source/Genisis/Inventory/BarterReview.h"
#include "../Source/Genisis/Civilization/CurrencyReview.h"
#include "../Source/Genisis/Storage/Replay.h"
#include <cassert>
#include <iostream>

using namespace Clearing;

static void earlyCamp(){
    auto camp=barterClearing();
    assert(!camp.proposeCurrency() && !camp.currency.adopted());
    auto& seller=camp.people[1];
    seller.sticks=1;
    seller.packWood.add(Oak,1);
    assert(camp.commit(0,{"barter-timber",2},camp.options(0)));
    auto pending=camp;
    assert(camp.commit(1,{"decline",1},camp.options(1)));
    assert(camp.currency.exchanges==0);
    camp=std::move(pending);
    assert(camp.commit(1,{"accept",1},camp.options(1)));
    assert(camp.currency.exchanges==1 && !camp.proposeCurrency());
    camp.cancelJob(0);
    camp.cancelJob(1);
    assert(camp.trade(1,0,"barter-timber"));
    assert(camp.currency.exchanges==2 && !camp.proposeCurrency());
    assert(!camp.currency.adopted() && !camp.freshBatches);
}

static void issuerDissent(){
    Storm world;
    assert(currencyRefusal(world));
    int issuer=world.currency.issuer-1;
    int next=issuer+1;
    assert(issuer>=0 && next<world.size());
    world.people[next].consent=false;
    assert(!world.proposeCurrency());
    assert(world.currency.opponents.contains(issuer));
    assert(!world.currency.opponents.contains(next) && !world.currency.supporters.contains(next));
    Storm resumed;
    assert(resumed.restore(world.snapshot()) && resumed.snapshot()==world.snapshot());

    world.currency.opponents.remove(issuer);
    world.currency.opponents.add(next);
    assert(!resumed.restore(world.snapshot()));
}

static void ballot(){
    Storm world;
    assert(beforeBronze(world));
    int maker=afterBronze(world);
    assert(maker>=0 && world.history.bronze.at>=0);
    assert(!world.currencyReady() && !world.proposeCurrency());
    for(auto& p:world.people){
        p.trust=0;
        for(auto& tie:p.ties) tie.trust=tie.thanks=tie.anger=0;
    }
    assert(currencyMarket(world));
    assert(!world.proposeCurrency() && !world.currency.adopted());
    assert(world.trade(0,1,"barter-timber"));
    assert(world.currency.opponents);
    Storm rejected;
    assert(rejected.restore(world.snapshot()) && rejected.snapshot()==world.snapshot());
    for(auto& p:world.people){
        p.trust=1;
        p.ties[maker].trust=1;
    }
    int outsider=(maker+1)%world.size();
    world.people[outsider].consent=false;
    auto opening=world.snapshot();
    Replay tape;
    const wchar_t* path=L"Intermediate/CurrencyReplay.txt";
    tape.begin(path,world);
    assert(world.proposeCurrency());
    tape.currencyProposal(world);
    assert(tape.finish(world));
    std::ifstream input(path);
    Storm played;
    assert(Replay::play(input,played) && played.snapshot()==world.snapshot());
    Storm repeated;
    assert(repeated.restore(opening) && repeated.proposeCurrency() && repeated.snapshot()==world.snapshot());
    const auto& terms=world.currency;
    assert(terms.adopted() && !terms.name.empty() && terms.issuer==world.people[maker].id);
    assert(terms.accepts(terms.issuer) && !terms.accepts(world.people[outsider].id));
    assert(!world.proposeCurrency() && !world.modelDecisions);
    assert(terms.bronzePerUnit==1);
    Storm prior;
    assert(prior.restore(world.snapshot(43)) && !prior.currency.adopted() && !prior.currency.exchanges);
    Storm copy;
    assert(copy.restore(world.snapshot()) && copy.snapshot()==world.snapshot());
    assert(copy.currency.name==terms.name && copy.currency.issuer==terms.issuer);
    auto malformed=copy;
    malformed.currency.issuer=world.size()+1;
    assert(!copy.restore(malformed.snapshot()) && copy.snapshot()==world.snapshot());
}

int main(){
    earlyCamp();
    ballot();
    issuerDissent();
    Storm review;
    assert(currencyRefusal(review));
    Storm resumed;
    assert(resumed.restore(review.snapshot()) && resumed.snapshot()==review.snapshot());
    assert(currencyAgreement(resumed));
    assert(review.restore(resumed.snapshot()) && resumed.snapshot()==review.snapshot());
    std::cout<<"Voluntary bronze-backed currency terms passed\n";
}
