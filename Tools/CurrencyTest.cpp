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
    // The staged traders left their beds. The market checkpoint must be
    // loadable even when the ore run ended with a trader sleeping indoors.
    Storm market;
    assert(market.restore(world.snapshot()) && market.snapshot()==world.snapshot());
    for(int trader:{0,1}) assert(!market.insideDoor(trader) && market.threshold(trader)<0);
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
    Storm copy;
    assert(copy.restore(world.snapshot()) && copy.snapshot()==world.snapshot());
    assert(copy.currency.name==terms.name && copy.currency.issuer==terms.issuer);
    auto malformed=copy;
    malformed.currency.issuer=world.size()+1;
    assert(!copy.restore(malformed.snapshot()) && copy.snapshot()==world.snapshot());
}

static void prepareExchange(Storm& automatic,int issuer,int seller){
    automatic.controlled.fill(false);
    auto& smithPack=automatic.people[issuer];
    if(smithPack.sticks) smithPack.takeStock(Inventory::Good::Stick,smithPack.sticks);
    auto& sellerPack=automatic.people[seller];
    if(sellerPack.sticks>2) sellerPack.takeStock(Inventory::Good::Stick,sellerPack.sticks-2);
    if(sellerPack.sticks==1){
        Inventory::Batch extra{Inventory::Good::Stick,1};
        extra.species.add(Oak,1);
        sellerPack.receiveStock(extra);
    }
}

static void historicalPayments(Storm& historical){
    Storm prior;
    assert(prior.restore(historical.snapshot(43)) && !prior.currency.adopted() && !prior.currency.exchanges);
    assert(paymentMarket(historical));
    Storm legacy;
    auto checkpoint=historical.snapshot(44);
    assert(legacy.restore(checkpoint) && legacy.currency.adopted() && !legacy.currency.issued &&
           !legacy.currency.reserve && legacy.receipts.empty() && legacy.snapshot(44)==checkpoint);
    int issuer=historical.currency.issuer-1;
    prepareExchange(historical,issuer,issuer==0?1:0);
    // A version-8 tape from schema 44 predates autonomous payments.
    std::stringstream priorTape;
    priorTape<<"ClearingReplay 8 "<<std::quoted(historical.snapshot(44))<<'\n';
    Replay old;
    old.out.open("Intermediate/PaymentLegacy.txt");
    old.step(historical);
    historical.replayBeforePayments=true;
    historical.step();
    old.input(historical,'E');
    old.out<<std::quoted(historical.snapshot(44))<<'\n';
    old.out.close();
    std::ifstream legacyFile("Intermediate/PaymentLegacy.txt");
    priorTape<<legacyFile.rdbuf();
    Storm oldCamp;
    assert(Replay::play(priorTape,oldCamp) && !oldCamp.replayBeforePayments && !oldCamp.currency.sales);
}

static void neighbourExchange(const Storm& world,int issuer,int seller){
    Storm automatic=world;
    prepareExchange(automatic,issuer,seller);
    auto& smithPack=automatic.people[issuer];
    auto& sellerPack=automatic.people[seller];
    automatic.plan(issuer);
    assert(automatic.currency.sales==1 && automatic.currency.reserve==1 && smithPack.sticks==1);
    assert(!automatic.modelDecisions && automatic.balance(seller)==1);
    assert(sellerPack.sticks==1);
    auto lone=world;
    lone.controlled.fill(false);
    for(int k=0;k<lone.size();++k) if(k!=seller && k!=issuer) lone.controlled[k]=true;
    auto& buyer=lone.people[issuer];
    auto& vendor=lone.people[seller];
    if(buyer.sticks) buyer.takeStock(Inventory::Good::Stick,buyer.sticks);
    if(vendor.sticks>1) vendor.takeStock(Inventory::Good::Stick,vendor.sticks-1);
    assert(vendor.sticks==1 && !buyer.sticks);
    assert(lone.settleUnit(lone.unitRequest(Storm::DepositUnit,issuer,issuer)));
    for(int turn=0;turn<6;++turn){
        lone.tryUnitTrade(issuer);
        lone.tryUnitTrade(seller);
    }
    if(lone.currency.sales){
        std::cerr<<"Uncontrolled neighbours reversed the only stick "<<lone.currency.sales<<" times\n";
        std::exit(2);
    }
    auto mixed=world;
    auto& basket=mixed.people[seller];
    auto& holder=mixed.people[issuer];
    Inventory::Batch willow{Inventory::Good::Stick,1};
    willow.species.add(Willow,1);
    basket.receiveStock(willow);
    auto have=holder.packWood.count[Willow];
    assert(mixed.settleUnit(mixed.unitRequest(Storm::DepositUnit,issuer,issuer)));
    assert(mixed.settleUnit(mixed.unitRequest(Storm::OfferUnit,issuer,seller)));
    assert(basket.packWood.count[Oak]==1 && !basket.packWood.count[Willow] &&
           holder.packWood.count[Willow]==have+1 && mixed.receipts.back().species==Willow);
    auto late=world;
    auto aged=late.unitRequest(Storm::DepositUnit,issuer,issuer);
    ++late.time;
    assert(!late.settleUnit(aged) && !late.currency.issued);
}

static void missedDelivery(Storm conflict,int issuer,int seller){
    auto& patron=conflict.people[issuer];
    auto& cutter=conflict.people[seller];
    const int stand=0;
    if(conflict.trees[stand].owner>=0) conflict.release(conflict.trees[stand].owner);
    conflict.trees[stand]={Point{10,0},6,-1,Oak,0};
    conflict.rebuild();
    conflict.observe(cutter);
    cutter.skills.set(Branches);
    if(cutter.sticks<2){
        Inventory::Batch extra{Inventory::Good::Stick,1};
        extra.species.add(Oak,1);
        cutter.receiveStock(extra);
    }
    patron.gatherFood(conflict.time);
    int servings=patron.provisions;
    assert(conflict.trade(issuer,seller,"hire-wood"));
    conflict.time=patron.offer.deadline;
    conflict.tendOffer(patron);
    assert(conflict.openCut(issuer,seller) && patron.provisions==servings && !cutter.payer);
    int owed=conflict.openCut(issuer,seller)->id;
    auto open=conflict.snapshot();
    Storm resumed;
    assert(resumed.restore(open) && resumed.snapshot()==open && resumed.openCut(issuer,seller));
    auto blocked=resumed.unitRequest(Storm::OfferUnit,issuer,seller);
    assert(!resumed.settleUnit(blocked) && resumed.snapshot()==open);
    if(!cutter.bronze){
        auto unit=resumed.people[issuer].takeStock(Inventory::Good::Bronze,1);
        resumed.people[seller].receiveStock(unit);
    }
    assert(resumed.settleUnit(resumed.unitRequest(Storm::DepositUnit,seller,issuer)));
    auto reverse=resumed.unitRequest(Storm::OfferUnit,seller,issuer);
    auto& client=resumed.people[issuer];
    auto& worker=resumed.people[seller];
    if(!client.sticks){
        Inventory::Batch extra{Inventory::Good::Stick,1};
        extra.species.add(Oak,1);
        client.receiveStock(extra);
    }
    auto disputed=resumed.snapshot();
    assert(!resumed.settleUnit(reverse) && resumed.snapshot()==disputed);
    int expected=client.sticks+2;
    int kept=worker.sticks-2;
    assert(resumed.repayCut(seller,issuer) && !resumed.repayCut(seller,issuer));
    assert(!resumed.openCut(issuer,seller) && resumed.fact(owed)->outcome==1);
    auto paid=resumed.unitRequest(Storm::OfferUnit,issuer,seller);
    assert(resumed.settleUnit(paid) && !resumed.settleUnit(paid) && !resumed.repayCut(seller,issuer));
    assert(resumed.balance(seller)==2 && !resumed.balance(issuer) && resumed.currency.sales==1);
    assert(client.sticks==expected && worker.sticks==kept);
    auto final=resumed.snapshot();
    assert(conflict.restore(final) && conflict.snapshot()==final && !conflict.settleUnit(paid));
    assert(conflict.balance(seller)==2 && !conflict.repayCut(seller,issuer));
}

static void payments(Storm& world){
    assert(paymentMarket(world));
    int issuer=world.currency.issuer-1;
    int seller=issuer==0?1:0;
    int outsider=(issuer+1)%world.size();
    auto& smith=world.people[issuer];
    auto& merchant=world.people[seller];
    const int metal=smith.bronze;
    auto preCharter=world;
    preCharter.currency={};
    assert(!preCharter.settleUnit(preCharter.unitRequest(Storm::DepositUnit,issuer,issuer)));
    neighbourExchange(world,issuer,seller);
    Replay tape;
    const wchar_t* path=L"Intermediate/PaymentReplay.txt";
    tape.begin(path,world);
    auto recorded=[&](Storm::UnitRequest q){
        assert(world.settleUnit(q));
        tape.payment(world,q);
    };
    auto request=[&](Storm::UnitAction action,int i,int j){return world.unitRequest(action,i,j);};
    assert(metal>0);
    assert(!world.settleUnit(request(Storm::DepositUnit,seller,seller)));
    auto deposit=request(Storm::DepositUnit,issuer,issuer);
    auto reserved=world;
    assert(reserved.offerStock(issuer+1,{seller+1},Inventory::Good::Bronze,metal));
    assert(!reserved.settleUnit(deposit) && !reserved.currency.reserve && reserved.people[issuer].offer.goods.units==metal);
    recorded(deposit);
    assert(!world.settleUnit(deposit));
    assert(smith.bronze==metal-1 && world.currency.reserve==1 && world.balance(issuer)==1);
    assert(!world.settleUnit(request(Storm::RedeemUnit,seller,issuer)));
    recorded(request(Storm::OfferUnit,issuer,outsider));
    assert(world.currency.declines==1 && world.receipts.back().action==Storm::DeclinedUnit);
    assert(!world.settleUnit(request(Storm::OfferUnit,-1,seller)));
    assert(!world.settleUnit(request(Storm::OfferUnit,issuer,world.size())));
    assert(!world.settleUnit(request(Storm::OfferUnit,issuer,issuer)));
    assert(!world.settleUnit(request(Storm::DepositUnit,issuer,outsider)));
    assert(world.balance(issuer)==1 && !world.balance(outsider) && world.people[outsider].sticks);
    int stock=merchant.sticks,owned=smith.sticks;
    auto before=world.snapshot();
    auto sale=request(Storm::OfferUnit,issuer,seller);
    auto noConsent=world;
    noConsent.people[seller].consent=false;
    auto refused=noConsent.snapshot();
    assert(!noConsent.settleUnit(sale) && noConsent.snapshot()==refused);
    auto unwilling=world;
    unwilling.people[seller].ties[issuer].trust=-1;
    assert(unwilling.settleUnit(sale) && unwilling.currency.declines==2);
    assert(unwilling.people[seller].sticks==stock && unwilling.people[issuer].sticks==owned &&
           unwilling.balance(issuer)==1 && !unwilling.balance(seller));
    unwilling.people[issuer].gatherFood(unwilling.time);
    assert(unwilling.trade(issuer,seller,"barter-timber") && unwilling.balance(issuer)==1);
    missedDelivery(world,issuer,seller);
    auto full=world;
    full.people[issuer].stone=30;
    assert(!full.settleUnit(sale) && full.balance(issuer)==1 && full.people[seller].sticks==stock);
    auto across=world;
    across.people[seller].pos={30,0};
    assert(!across.settleUnit(sale));
    recorded(sale);
    assert(tape.finish(world));
    std::ifstream input(path);
    Storm replayed;
    assert(Replay::play(input,replayed) && replayed.snapshot()==world.snapshot());
    assert(world.currency.sales==1 && world.receipts.back().species==Oak);
    assert(world.fact(world.receipts.back().agreement)->outcome==1);
    assert(world.receipts[1].action==Storm::DeclinedUnit);
    assert(world.fact(world.receipts[1].agreement)->outcome==-1);
    assert(merchant.sticks==stock-1 && smith.sticks==owned+1);
    assert(world.balance(seller)==1 && !world.balance(issuer));
    assert(!world.settleUnit(sale));
    Storm restored;
    assert(restored.restore(world.snapshot()) && restored.snapshot()==world.snapshot());
    assert(restored.balance(seller)==1 && !restored.settleUnit(sale));
    auto redeem=restored.unitRequest(Storm::RedeemUnit,seller,issuer);
    assert(restored.settleUnit(redeem) && !restored.settleUnit(redeem));
    assert(!restored.currency.reserve && !restored.balance(seller));
    assert(restored.people[seller].bronze==merchant.bronze+1);
    assert(restored.restore(before));
    assert(restored.settleUnit(restored.unitRequest(Storm::RedeemUnit,issuer,issuer)));
    assert(restored.people[issuer].bronze==metal);

    auto unchanged=restored.snapshot();
    auto invalid=[&](auto damage){
        auto bad=world;
        damage(bad);
        assert(!restored.restore(bad.snapshot()) && restored.snapshot()==unchanged);
    };
    invalid([](auto& b){++b.currency.reserve;});
    invalid([](auto& b){b.currency.wallets.pop_back();});
    invalid([&](auto& b){b.currency.wallets[seller]=-1;});
    invalid([&](auto& b){++b.people[issuer].bronze;});
    invalid([](auto& b){b.currency.sales=std::numeric_limits<int>::max();});
    invalid([](auto& b){b.receipts.back().sequence--;});
    invalid([](auto& b){b.agreements.back().outcome=-1;});
    invalid([](auto& b){b.receipts.back().peer=-1;});
    invalid([](auto& b){b.receipts.back().agreement=b.receipts[1].agreement;});
    invalid([](auto& b){b.receipts.front().peer=-1;});

    assert(restored.restore(before));
    auto first=restored.unitRequest(Storm::OfferUnit,issuer,seller);
    assert(restored.settleUnit(restored.unitRequest(Storm::DepositUnit,issuer,issuer)));
    assert(!restored.settleUnit(first) && restored.balance(issuer)==2);
    auto revised=restored.unitRequest(Storm::OfferUnit,issuer,seller);
    assert(restored.settleUnit(revised) && !restored.settleUnit(revised));
    assert(restored.balance(issuer)==1 && restored.balance(seller)==1);
    assert(restored.settleUnit(restored.unitRequest(Storm::RedeemUnit,seller,issuer)));
    assert(restored.settleUnit(restored.unitRequest(Storm::RedeemUnit,issuer,issuer)));
    assert(restored.currency.issued==2 && restored.currency.retired==2 && !restored.currency.reserve);

    // Advance both sparse agreement IDs and the independent receipt window.
    for(int k=0;k<260;++k){
        assert(world.settleUnit(request(Storm::OfferUnit,seller,issuer)));
        assert(world.settleUnit(request(Storm::OfferUnit,issuer,seller)));
    }
    assert(world.receipts.size()==Storm::receiptLimit && world.currency.sales==521);
    assert(restored.restore(world.snapshot()) && restored.snapshot()==world.snapshot());
    assert(restored.balance(seller)==1 && restored.currency.reserve==1);
    auto tampered=world;
    tampered.receipts.front().agreement=tampered.receipts.back().agreement;
    assert(!restored.restore(tampered.snapshot()) && restored.snapshot()==world.snapshot());
}

int main(){
    earlyCamp();
    ballot();
    Storm historical;
    assert(currencyRefusal(historical,true) && currencyAgreement(historical));
    historicalPayments(historical);
    issuerDissent();
    Storm review;
    assert(currencyRefusal(review));
    Storm resumed;
    assert(resumed.restore(review.snapshot()) && resumed.snapshot()==review.snapshot());
    assert(currencyAgreement(resumed));
    assert(review.restore(resumed.snapshot()) && resumed.snapshot()==review.snapshot());
    payments(review);
    std::cout<<"Voluntary bronze-backed currency terms passed\n";
}
