#include "../Source/Genisis/Households/CareReview.h"
#include "../Source/Genisis/Storage/Replay.h"
#include <cassert>
using namespace Clearing;

// The historical combat ledger gave each new catch the oldest pack expiry.
// With separate catch times, one meal at 1116 is fresh and the household's
// reciprocal invitations resolve three seconds later on the same route.
static void offlineHousing(int schema){
    using Home=Households::OfflineHome;
    // Both earlier routes require the original bear returns during playback.
    const bool tape=schema<Storm::WildlifeSchema;
    Storm offline;
    if(tape){
        Storm opening(4,false,8,Forest,false,2);
        opening.settle();
        assert(offline.loadRoster(opening.snapshot(schema),nullptr,PublicPopulation,true));
    }else offline=Home::opening();
    offline.replayInventory(schema);
    int delivery=tape?1245:Home::delivered;
    for(int tick=0;tick<3400 && offline.time<delivery;++tick) offline.step();
    assert(offline.time==delivery);
    assert(offline.household(1) && offline.household(1)==offline.household(2));
    assert(offline.household(1)->deliveriesMade==1);
    Storm resumed;
    assert(resumed.loadRoster(offline.snapshot(schema),nullptr,PublicPopulation,tape));
    resumed.replayInventory(schema);
    int before=tape?1568:Home::shared-1;
    for(int tick=0;tick<1200 && offline.time<before;++tick){
        offline.step();
        resumed.step();
    }
    if(!tape){
        assert(offline.time==before && offline.place(1)==2 && offline.place(2)==1);
        assert(resumed.snapshot()==offline.snapshot());
        offline.step();
        resumed.step();
        assert(offline.time==Home::shared && offline.place(1)==1 && offline.place(2)==1);
    }else if(schema==51){
        assert(offline.time==1568 && offline.place(1)==2 && offline.place(2)==2);
    }else{
        assert(offline.time==1568 && offline.place(1)==2 && offline.place(2)==1);
        assert(resumed.snapshot(schema)==offline.snapshot(schema));
        for(int tick=0;tick<6 && offline.time<1571;++tick){
            offline.step();
            resumed.step();
        }
        assert(offline.time==1571 && offline.place(1)==2 && offline.place(2)==2);
    }
    assert(resumed.snapshot(schema)==offline.snapshot(schema) && resumed.household(1)->deliveriesMade==1);
    printf("Household #%d / seed %u / first handoff %d / shared roof %d / resumed offline\n",
        offline.household(1)->id,offline.seed,delivery,offline.time);
}

static void newHousing(){
    using Home=Households::NewHome;
    constexpr int a=Home::host,b=Home::guest;
    auto world=Home::opening();
    for(int tick=0;tick<2700 && world.time<Home::formed-1;++tick) world.step();
    assert(world.time==Home::formed-1 && !world.household(a) && !world.household(b));
    assert(world.people[a].task==Think && world.people[b].task==Think);
    world.step();
    auto* home=world.household(a);
    assert(world.time==Home::formed && home && home==world.household(b));
    assert(world.fact(home->care) && Storm::sharedCare(*world.fact(home->care),a,b));
    world.step();
    assert(world.time==Home::delivered && world.household(a) && world.household(a)->deliveriesMade==1);
    assert(world.place(a)==a && world.place(b)==b && world.people[a].project.spacious);
    Storm resumed;
    auto saved=world.snapshot();
    assert(resumed.restore(saved) && resumed.snapshot()==saved);
    world.step();
    resumed.step();
    assert(resumed.time==Home::shared && resumed.place(a)==a && resumed.place(b)==a);
    assert(resumed.household(a) && resumed.household(a)->deliveriesMade==1);
    assert(resumed.snapshot()==world.snapshot() && !resumed.modelDecisions);
}

static void storageExposure(){
    using namespace Inventory;
    for(int count:{1,1000000}){
        auto food=serving(FoodGroup::Fruit,100,count);
        size_t evaluations=0;
        int now=0;
        while(food.expiry>now){
            ++now;
            evaluations+=food.exposure.advance(food.lots,food.expiry,now,{26,0});
        }
        assert(now==63 && evaluations==1);
        printf("Storage: servings=%d lots=1 first projections=%d lot settlements=%zu\n",count,now,evaluations);
    }
    auto outcome=[](StorageClimate sample){
        auto food=serving(FoodGroup::Fruit,100);
        int now=0;
        while(food.expiry>now){
            ++now;
            food.exposure.advance(food.lots,food.expiry,now,sample);
        }
        return now;
    };
    assert(outcome({18,0})==100 && outcome({26,0})==63 && outcome({18,1})==50);
    Stock carrier;
    carrier.receiveStock(serving(FoodGroup::Roots,120,2));
    carrier.receiveStock(serving(FoodGroup::Fruit,120));
    auto batch=carrier.takeStock(Good::Food,1);
    batch.exposure.advance(batch.lots,batch.expiry,1,{25,0});
    carrier.receiveStock(batch);
    assert(carrier.lots.front().rot==45 && carrier.lots.front().units==1);
    carrier.exposure.advance(carrier.lots,carrier.foodExpiry,2,{26,0});
    assert(carrier.foodExpiry==119);
    assert(carrier.takeStock(Good::Food,1).lots.front().rot==105 && carrier.foodExpiry==120);
}

int main(){
    storageExposure();
    offlineHousing(51);
    offlineHousing(62);
    offlineHousing(Storm::CurrentSchema);
    newHousing();
    Storm s;
    assert(Construction::fullHousehold(s));
    auto& owner=s.people[0];
    auto& partner=s.people[2];
    owner.project.extension={};
    owner.task=Think;
    s.beasts.clear();
    s.turns=0;
    for(auto& p:s.people){
        p.consent=true;
        p.social=p.trust=.9;
        p.thirst=p.hunger=p.tired=.1;
    }
    owner.gatherFood(s.time);
    assert(s.interact(2,0,Gift) && s.askHousehold(0,2));
    assert(!s.spareBed(0));
    {
        Storm pantry=s;
        auto& host=pantry.people[0];
        auto& peer=pantry.people[2];
        host.furniture.set(Rack);
        assert(peer.provisions==1);
        peer.eatStored(pantry.time);
        host.pos=peer.pos=pantry.people[1].pos=host.site;
        host.skills.set(Barrel);
        const int expiry=pantry.time+400;
        auto fruit=Inventory::serving(Inventory::FoodGroup::Fruit,expiry,5);
        assert(!host.fillBarrel(fruit) && fruit.units==5);
        host.receiveStock(fruit);
        fruit={};
        assert(host.volume()>=1. && "Knowing how to make a barrel gives no storage");
        fruit=host.takeStock(Storm::Good::Food,5);
        host.completeTrial(Barrel);
        assert(host.fillBarrel(fruit) && !fruit.units);
        assert(host.barrel && host.barrelRoom()==0);
        auto extra=Inventory::serving(Inventory::FoodGroup::Roots,expiry+5);
        auto before=pantry.snapshot();
        assert(!host.fillBarrel(extra) && extra.units==1);
        assert(!host.canFillBarrel(1) && pantry.snapshot()==before);
        assert(pantry.commit(0,{"store",int(Storm::Good::Food)},pantry.options(0)));
        host.job={};
        assert(pantry.moveStock(0,Storm::Good::Food,true));
        assert(host.barrelRoom()==2 && host.rack.provisions==2);
        Storm next;
        assert(next.restore(pantry.snapshot()) && next.snapshot()==pantry.snapshot());
        assert(next.people[0].barrelRoom()==2 && next.people[0].rack.provisions==2);
        {
            Storm leaking=pantry;
            auto& room=leaking.people[0].project;
            room.roof.moisture=1;
            room.roof.mold=1;
            room.roof.condition=.4;
            Storm intact=leaking;
            intact.people[0].project.roof.condition=1;
            intact.people[0].project.roof.mold=room.roof.mold=0;
            intact.step();
            leaking.step();
            assert(intact.people[0].rack.foodExpiry==expiry);
            auto wasted=leaking;
            wasted.time=wasted.people[0].rack.foodExpiry-1;
            wasted.step();
            assert(!wasted.people[0].rack.provisions && wasted.people[0].wastedFood==2);
            Storm ledger;
            assert(ledger.restore(wasted.snapshot()) && ledger.people[0].wastedFood==2);
            assert(leaking.people[0].rack.foodExpiry<expiry);
            assert(leaking.people[0].foodExpiry==expiry);
            Storm historical=pantry;
            historical.replayInventory(53);
            historical.people[0].project.roof=room.roof;
            historical.step();
            assert(historical.people[0].rack.foodExpiry==expiry);
            historical.replayInventory(Storm::CurrentSchema);
            assert(!historical.historicalExposure);
        }
        {
            Storm moving=pantry;
            auto& cook=moving.people[0];
            cook.project.moisture=.75;
            int start=moving.time;
            for(int i=1;i<=7;++i){
                ++moving.time;
                moving.ageFood(cook);
            }
            assert(moving.moveMeal(0,0,false));
            assert(cook.lots.front().mold==7*38 && cook.lots.front().expiry==expiry-2);
            Storm loaded;
            assert(loaded.restore(moving.snapshot()));
            assert(loaded.snapshot()==moving.snapshot());
            assert(loaded.people[0].rack.lots.front().mold==7*38);
            for(int i=8;i<=15;++i){
                for(auto* world:{&moving,&loaded}){
                    ++world->time;
                    world->ageFood(world->people[0]);
                }
                assert(loaded.time==start+i && loaded.snapshot()==moving.snapshot());
                assert(loaded.people[0].rack.foodExpiry==expiry-i*38/100);
                assert(loaded.people[0].foodExpiry==expiry-2);
            }
            auto invalid=loaded;
            invalid.people[0].lots.front().mold=-1;
            assert(!loaded.restore(invalid.snapshot()));
        }
        auto& shelf=next.people[0];
        shelf.rack.stone=4;
        assert(!next.moveMeal(0,0,true) && shelf.provisions==3);
        assert(next.offerStock(1,{3},Storm::Good::Food,3));
        assert(shelf.barrelRoom()==2 && !next.moveMeal(0,0,true));
        assert(next.revokeStock(1));
        next.time=expiry-1;
        next.step();
        assert(!shelf.rack.provisions && shelf.rack.stone==4);
        assert(!pantry.moveMeal(1,0,false) && !pantry.moveMeal(2,0,false));
        assert(pantry.commit(0,{"share-meals",3},pantry.options(0)));
        assert(!pantry.moveMeal(1,0,false));
        assert(!pantry.moveMeal(2,0,false));
        assert(pantry.grantSite(0,0,{2},Storm::Extract|Storm::UseSite,pantry.time+2));
        auto prompt=pantry.options(2);
        assert(prompt.find("take-meal")!=std::string::npos);
        peer.consent=false;
        assert(!pantry.moveMeal(2,0,false));
        peer.consent=true;
        assert(pantry.commit(2,{"take-meal",1},pantry.options(2)) && peer.foodExpiry==expiry);
        assert(host.rack.provisions==1 && peer.provisions==1);
        before=pantry.snapshot();
        assert(next.restore(before) && next.snapshot()==before);
        auto stale=pantry.options(2);
        // The duty path uses the same approval, proximity and expiry checks.
        auto& hungry=next.people[2];
        hungry.task=Think;
        hungry.eatStored(next.time);
        hungry.hunger=.7;
        auto& home=*next.fact(next.household(2)->id);
        int delivered=home.deliveriesMade;
        assert(next.supplyHome(home,2,0,false));
        assert(hungry.provisions==1 && !next.people[0].rack.provisions);
        assert(home.deliveriesMade==delivered+1);
        pantry.time+=2;
        assert(!pantry.commit(2,{"take-meal",1},stale));
        assert(!pantry.moveMeal(2,0,false));
        assert(pantry.grantSite(0,0,{2},Storm::Extract|Storm::UseSite));
        assert(pantry.shareMeals(0,2,false) && !pantry.moveMeal(2,0,false));
        pantry.retireSite(0,true);
        assert(!host.rack.provisions && host.provisions==4 && host.foodExpiry==expiry);
    }
    partner.skills[Bucket]=owner.skills[Bucket]=true;
    owner.water=0;
    partner.water=2;
    owner.thirst=.55;
    Storm moved=s;
    moved.people[0].known.set(0);
    assert(moved.homeDuty(0,2).supplier==2);
    moved.people[2].pos.x+=9;
    assert(moved.homeDuty(0,2).supplier==0);
    moved.step();
    assert(moved.people[2].water==2 && !moved.household(0)->deliveriesMade);
    Storm unavailable=s;
    unavailable.people[0].known.set(0);
    unavailable.groupPlan.members.push_back({partner.id,2,0,s.time+9,1,s.resources[0]});
    assert(unavailable.homeDuty(0,2).supplier==0);
    unavailable.groupPlan={};
    unavailable.waiting[2]=true;
    assert(unavailable.homeDuty(0,2).supplier==0);
    unavailable.waiting[2]=false;
    unavailable.people[2].collapse=2;
    assert(unavailable.homeDuty(0,2).supplier==0);
    unavailable.people[2].collapse=0;
    unavailable.people[2].water=1;
    unavailable.people[2].thirst=.6;
    assert(unavailable.homeDuty(0,2).supplier==0);
    assert(unavailable.leave(2) && !unavailable.household(0));
    unavailable.step();
    assert(!unavailable.household(0));

    Storm reserved=s;
    assert(reserved.offerStock(partner.id,{owner.id},Storm::Good::Water,1));
    reserved.step();
    assert(reserved.people[2].offer.goods.units==1 && !reserved.household(0)->deliveriesMade);

    Storm managed=s;
    managed.controlled.fill(true);
    assert(managed.commit(2,{"home-water",1},managed.options(2)));
    Storm declined;
    assert(declined.restore(managed.snapshot()));
    declined.controlled.fill(true);
    assert(declined.commit(0,{"decline",3},declined.options(0)));
    assert(declined.people[2].water==2 && !declined.household(0)->deliveriesMade);
    assert(managed.commit(0,{"accept",3},managed.options(0)));
    assert(managed.people[0].water==1 && managed.people[2].water==1 && managed.household(0)->deliveriesMade==1);
    Storm interrupted=s;
    interrupted.people[2].consent=false;
    interrupted.step();
    assert(interrupted.people[2].water==2 && !interrupted.people[0].water);
    std::stringstream tape;
    tape<<std::setprecision(17)<<"ClearingReplay 7 "<<std::quoted(s.snapshot())<<"\n";
    auto input=[&](char verb){
        tape<<verb<<" "<<s.time<<" "<<s.start<<" "<<s.end<<" "<<int(s.weather)<<" "<<s.intensity
            <<" "<<s.phaseIndex<<" "<<Replay::mask(s.controlled)<<" ";
    };
    input('S');
    tape<<Replay::mask(s.waiting)<<" "<<Replay::mask(s.fallback)<<" 0\n";
    s.step();
    assert(owner.water==1 && partner.water==1);
    assert(s.household(0)->deliveriesMade==1);
    Storm loaded;
    assert(loaded.restore(s.snapshot()) && loaded.snapshot()==s.snapshot());
    input('E');
    tape<<std::quoted(s.snapshot());
    Storm replayed;
    assert(Replay::play(tape,replayed));
    owner.task=partner.task=Think;
    owner.thirst=.1;
    s.step();
    assert(owner.extending() && owner.guest==1 && partner.bed<0);
    assert(owner.project.extension.work<180 && s.place(2)<0);
    assert(loaded.household(0)->deliveriesMade==1 && loaded.people[2].water==1 && loaded.people[0].water==1);
    loaded.step();
    assert(loaded.household(0)->deliveriesMade==1);
    Storm earlier;
    assert(earlier.restore(loaded.snapshot(26)) && earlier.household(0)->deliveriesMade==0);
    Storm movedIn=s;
    auto& host=movedIn.people[0];
    host.project.extension.work=180;
    host.project.extension.wood=6;
    host.task=movedIn.people[2].task=Think;
    assert(movedIn.spareBed(0));
    movedIn.step();
    assert(movedIn.place(2)==0 && movedIn.place(1)==0 && movedIn.place(0)==0);
    auto unsafe=movedIn;
    unsafe.people[0].project.condition=.1;
    assert(unsafe.place(2)<0 && !unsafe.spareBed(0));
}
