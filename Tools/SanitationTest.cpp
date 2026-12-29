#include "../Source/Genisis/Storage/Replay.h"
#include <cassert>
#include <cstdio>
#include <iomanip>
#include <sstream>
using namespace Clearing;

int main(){
    Storm camp(731,false,1);
    auto& owner=camp.people[0];
    owner.work=180;
    owner.wood=6;
    owner.house=Hut;
    owner.pos=owner.site;
    owner.task=Think;
    owner.skills.reset();
    owner.skills.set(Rope);
    const auto& cost=camp.kit[Privy];
    owner.sticks=cost.wood;
    owner.packWood.add(Oak,owner.sticks);
    owner.stone=cost.stone;
    owner.fibre=cost.fibre;
    assert(camp.covered(0) && !owner.furniture[Privy]);
    assert(!camp.usePrivy(0));
    owner.skills.set(Timber);
    assert(!camp.upgrade(0,Privy));
    owner.skills.reset(Timber);
    owner.skills.set(Masonry);
    assert(!camp.upgrade(0,Privy));
    owner.skills.set(Timber);
    assert(cost.wood+cost.stone+cost.fibre>0);
    Storm before;
    auto old=camp.snapshot(39);
    assert(before.restore(old) && before.snapshot(39)==old && !before.people[0].furniture[Privy]);
    assert(camp.nearSpring({camp.resources[0].x+3.25,camp.resources[0].y}));
    assert(!camp.nearSpring({camp.resources[0].x+4,camp.resources[0].y}));
    Storm offline=camp;
    offline.people[0].nextTalk=90;
    assert(offline.pursue(0) && offline.people[0].job.type==100+Privy);
    Storm blocked=camp;
    blocked.resources[0]=blocked.people[0].site;
    assert(!blocked.upgrade(0,Privy) && !blocked.springWaste);
    blocked=camp;
    blocked.people[0].stone=0;
    assert(!blocked.upgrade(0,Privy));
    blocked=camp;
    assert(blocked.upgrade(0,Privy));
    blocked.people[0].project.condition=.1;
    blocked.advanceJob(0);
    assert(blocked.people[0].sticks==cost.wood && blocked.people[0].stone==cost.stone &&
           !blocked.people[0].furniture[Privy]);
    assert(camp.commit(0,{"make-privy",Privy},camp.options(0)));
    assert(!owner.sticks && !owner.stone && !owner.fibre);
    assert(!owner.furniture[Privy]);
    Storm restart;
    assert(restart.restore(camp.snapshot()) && restart.snapshot()==camp.snapshot());
    int duration=owner.job.remaining;
    for(int tick=0;tick<duration;++tick) camp.advanceJob(0);
    assert(owner.furniture[Privy] && !camp.usePrivy(0));
    assert(!camp.springWaste);
    owner.fibre=2;
    assert(camp.usePrivy(0) && owner.fibre==1);
    Storm loaded;
    assert(loaded.restore(camp.snapshot()));
    auto& resident=loaded.people[0];
    assert(resident.furniture[Privy] && resident.fibre==1);
    resident.project.condition=.1;
    assert(!loaded.usePrivy(0) && resident.fibre==1);
    resident.project.condition=1.;
    Storm flooded(731,false,1,Marsh);
    auto& host=flooded.people[0];
    host.site=host.pos={0,0};
    host.work=180;
    host.wood=6;
    host.house=Hut;
    host.furniture[Privy]=true;
    host.fibre=1;
    flooded.stormNow();
    assert(flooded.flooded(host.site));
    assert(!flooded.usePrivy(0) && host.fibre==1);
    loaded.resources[0]=resident.site;
    assert(!loaded.usePrivy(0) && resident.fibre==1);
    assert(loaded.springWaste);
    assert(loaded.springSource()==Inventory::WaterSource::Contaminated);
    loaded.resources[0]=camp.resources[0];
    assert(loaded.usePrivy(0) && !resident.fibre);
    assert(!loaded.usePrivy(0));
    auto& user=camp.people[0];
    camp.time=719;
    camp.turns=0;
    user.intake.eat(Inventory::FoodGroup::Fruit);
    camp.step();
    assert(camp.time==720 && !user.fibre);
    user.pos=camp.resources[0];
    camp.closeSupplyDay();
    assert(!camp.springWaste); // Just visiting the spring produces no waste.
    user.site=camp.resources[0];
    camp.closeSupplyDay();
    assert(!camp.springWaste); // No recorded meal, even in a house beside water.
    user.site.x+=3.25;
    user.pos=user.site;
    user.intake.eat(Inventory::FoodGroup::Fruit);
    user.intake.eat(Inventory::FoodGroup::Pulses);
    user.intake.drink(Inventory::WaterSource::Rain);
    user.hunger=user.thirst=.2;
    camp.closeSupplyDay();
    assert(camp.springWaste && camp.coverage.covered==1 && !camp.coverage.streak);
    assert(camp.springSource()==Inventory::WaterSource::Contaminated);
    Storm dirty;
    assert(dirty.restore(camp.snapshot()) && dirty.springWaste);
    auto& visitor=dirty.people[0];
    visitor.pos={0,0};
    visitor.intake.eat(Inventory::FoodGroup::Fruit);
    visitor.intake.eat(Inventory::FoodGroup::Pulses);
    visitor.intake.drink(Inventory::WaterSource::Rain);
    dirty.closeSupplyDay();
    assert(!dirty.springWaste && !dirty.coverage.streak);

    Storm shared(731,false,2);
    auto& builder=shared.people[0];
    auto& guest=shared.people[1];
    builder.work=180;
    builder.wood=6;
    builder.house=Hut;
    builder.furniture[Privy]=true;
    builder.guest=1;
    builder.fibre=2;
    guest.pos=builder.site;
    guest.fibre=1;
    assert(!shared.usePrivy(1));
    guest.bed=0;
    assert(shared.place(1)==0 && shared.usePrivy(1) && !guest.fibre && builder.fibre==2);
    assert(!shared.usePrivy(1) && builder.fibre==2);
    guest.pos=shared.resources[0];
    assert(!shared.usePrivy(1) && !shared.springWaste);

    Storm historical(731,false,1);
    historical.time=719;
    historical.turns=0;
    historical.people[0].pos=historical.resources[0];
    historical.people[0].intake.eat(Inventory::FoodGroup::Roots);
    historical.springWaste=true;
    std::stringstream tape;
    tape<<std::setprecision(17)<<"ClearingReplay 7 "<<std::quoted(historical.snapshot(39))<<"\n";
    auto input=[&](char verb){
        tape<<verb<<" "<<historical.time<<" "<<historical.start<<" "<<historical.end<<" "<<int(historical.weather)
            <<" "<<historical.intensity<<" "<<historical.phaseIndex<<" 0 ";
    };
    input('S');
    tape<<"0 0 0\n";
    historical.replayBeforeSanitation=true;
    historical.step();
    input('E');
    tape<<std::quoted(historical.snapshot(39));
    Storm resumed;
    assert(Replay::play(tape,resumed) && !resumed.replayBeforeSanitation && resumed.springWaste);
    puts("Sanitation checks passed");
}
