#include "../Source/Genisis/Inventory/ProfessionReview.h"
#include "../Source/Genisis/Storage/Replay.h"
#include <cassert>
#include <iostream>

using namespace Clearing;

int main(){
    auto s=professionClearing();
    auto& buyer=s.people[0];
    auto& maker=s.people[1];
    const int expiry=buyer.foodExpiry;
    const auto& axe=recipes[StoneAxe];
    auto reversed=professionClearing(1);
    for(int tick=0;tick<=axe.seconds;++tick) reversed.step();
    assert(reversed.people[1].tool && reversed.people[0].provisions==1);
    // Schema 37 did not identify plant species.
    for(auto& id:s.plantIds) id=PlantSpecies::Unknown;
    Storm migrated;
    assert(migrated.restore(s.snapshot(37)) && migrated.snapshot()==s.snapshot());
    auto declined=[&](auto change){
        auto blocked=s;
        change(blocked,blocked.people[0],blocked.people[1]);
        assert(!blocked.tryAxeOrder(0) && !blocked.people[0].offer.goods.units);
    };
    declined([](Storm&,Person&,Person& p){p.skills.reset(StoneAxe);});
    declined([](Storm&,Person&,Person& p){p.fibre=0;});
    declined([](Storm&,Person& p,Person&){p.provisions=1;});
    declined([](Storm&,Person&,Person& p){p.consent=false;});
    declined([](Storm& w,Person&,Person&){w.replayBeforeProfessions=true;});
    declined([](Storm& w,Person&,Person& p){p.bornAt=w.time;});
    declined([](Storm&,Person&,Person& p){p.rescue=1;});
    declined([](Storm&,Person&,Person& p){p.departed=true;});
    declined([](Storm& w,Person&,Person&){w.scree=2;});
    declined([](Storm&,Person&,Person& p){p.payer=3;p.task=Study;});
    declined([](Storm&,Person&,Person& p){p.job={79,-1,0,3};});
    Replay tape;
    const wchar_t* path=L"Intermediate/ProfessionReplay.txt";
    tape.begin(path,s);
    assert(!s.canTakeStone(buyer) && !buyer.skills[StoneAxe]);
    assert(maker.ready(StoneAxe) && !maker.provisions);

    // A timber sale would also feed the maker. Require a usable axe and its cost.
    int start=s.time;
    for(int tick=0;tick<axe.seconds;++tick){
        assert(!buyer.tool && maker.sticks==2*axe.sticks && !maker.provisions);
        tape.step(s);
        s.step();
        if(tick==5){
            assert(maker.job.type==Storm::MakeAxe && buyer.offer.goods.units==1);
            Storm interrupted;
            assert(interrupted.restore(s.snapshot()) && interrupted.snapshot()==s.snapshot());
            interrupted.people[0].consent=false;
            interrupted.step();
            auto& freeMaker=interrupted.people[1];
            assert(!freeMaker.payer && freeMaker.job.type<0 && !freeMaker.provisions);
            assert(freeMaker.sticks==2*axe.sticks && freeMaker.packWood.count[Oak]==2*axe.sticks);
            assert(freeMaker.stone==2*axe.stone && freeMaker.fibre==2*axe.fibre);
            assert(!interrupted.people[0].tool && interrupted.people[0].provisions==2);
            Storm takeover;
            assert(takeover.restore(s.snapshot()));
            takeover.controlled[0]=true;
            takeover.step();
            assert(!takeover.people[1].payer && takeover.people[0].provisions==2);
            Storm lost;
            assert(lost.restore(s.snapshot()));
            lost.people[1].stone=0;
            lost.step();
            assert(!lost.people[0].tool && lost.people[0].provisions==2 && !lost.people[1].stone);
            assert(!lost.people[1].payer && !lost.people[1].provisions);
            Storm changed;
            assert(changed.restore(s.snapshot()));
            changed.people[0].tool=true;
            changed.step();
            assert(!changed.people[1].payer && changed.people[1].sticks==2*axe.sticks);
            assert(changed.people[0].provisions==2 && !changed.people[1].provisions);
            Storm resumed;
            assert(resumed.restore(s.snapshot()));
            while(resumed.time-start<axe.seconds) resumed.step();
            assert(resumed.people[0].tool && resumed.people[1].provisions==1);
        }
    }
    assert(tape.finish(s));
    std::ifstream input(path);
    Storm replayed;
    assert(Replay::play(input,replayed) && replayed.snapshot()==s.snapshot());
    assert(buyer.tool && !buyer.skills[StoneAxe] && s.canTakeStone(buyer));
    assert(s.time-start>=axe.seconds);
    assert(buyer.provisions==1 && !buyer.sticks && !buyer.offer.goods.units);
    assert(maker.provisions==1 && maker.foodExpiry==expiry);
    assert(maker.food.first()==Inventory::FoodGroup::Pulses && !maker.supplies.collected);
    assert(maker.tool && maker.sticks==axe.sticks && maker.packWood.count[Oak]==axe.sticks);
    assert(maker.stone==axe.stone && maker.fibre==axe.fibre);

    Storm copy;
    assert(copy.restore(s.snapshot()) && copy.snapshot()==s.snapshot());
    maker.eatStored(s.time);
    assert(!maker.provisions && !maker.hunger);

    // Recreate the same surplus and hunger. Only the need for an axe has gone.
    buyer.receiveStock(Inventory::serving(Inventory::FoodGroup::Pulses,expiry));
    maker.hunger=.48;
    s.step();
    assert(buyer.tool && buyer.sticks==1 && buyer.packWood.count[Oak]==1);
    assert(buyer.provisions==1 && maker.provisions==1 && !maker.sticks);
    assert(maker.tool && maker.skills[StoneAxe]);
    assert(maker.stone==axe.stone && maker.fibre==axe.fibre);
    std::cout<<"Toolmaking and change of work passed\n";
}
