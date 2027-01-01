#include "../Source/Genisis/Storage/Replay.h"
#include <cassert>
#include <iostream>
using namespace Clearing;

// Follow the ordinary offline policy through the original thirst deadline.
// Save during the approach so the traveller's route must survive a reload.
static bool reachesWater(int seed,int resident,Task approach,int checkpoint,int deadline){
    Storm camp(seed,false,30);
    camp.replayBeforeEntrances=true;
    camp.historicalWildlife=true;
    camp.replayInventory(Storm::EntranceSchema-1);
    camp.settle();
    // Reproduce the blocked approach from the version 7 policy, then resume
    // normal play from its checkpoint. Earlier unrelated detours shift the clock.
    camp.replayBeforeSupplyDetours=true;
    for(int call=1;call<=checkpoint;++call) camp.step();
    camp.replayBeforeSupplyDetours=false;
    camp.replayBeforeEntrances=false;
    camp.finishWildlifeReplay();
    camp.replayInventory(Storm::CurrentSchema);
    assert(camp.member(resident-1) && !camp.people[resident-1].collapse);
    Storm replay;
    auto saved=camp.snapshot();
    assert(replay.restore(saved) && replay.snapshot()==saved);
    auto& traveller=camp.people[resident-1];
    assert(traveller.task==approach);
    Replay tape;
    auto path=seed==44?L"Intermediate/Kit.tape":L"Intermediate/Leo.tape";
    tape.begin(path,camp);
    const int drinks=traveller.riverTrips;
    for(int call=checkpoint+1;call<=deadline;++call){
        tape.step(camp);
        camp.step();
        replay.step();
    }
    assert(tape.finish(camp));
    assert(camp.snapshot()==replay.snapshot());
    std::ifstream input(path,std::ios::binary);
    Storm played;
    assert(Replay::play(input,played) && played.snapshot()==camp.snapshot());
    std::cout<<"Seed "<<seed<<" resident "<<resident<<" at "<<camp.time
             <<"s: spring trips gained "<<traveller.riverTrips-drinks
             <<", death cause "<<traveller.deathCause<<std::endl;
    // The full unmodified opening can take a different path after the first detour.
    Storm fresh(seed,false,30);
    fresh.settle();
    for(int call=1;call<=checkpoint;++call) fresh.step();
    auto current=fresh.snapshot();
    Storm resumed;
    assert(resumed.restore(current) && resumed.snapshot()==current);
    for(int call=checkpoint+1;call<=deadline;++call){
        fresh.step();
        resumed.step();
    }
    assert(resumed.snapshot()==fresh.snapshot());
    return camp.member(resident-1) && traveller.riverTrips>drinks &&
        fresh.population()==30 && fresh.people[resident-1].riverTrips>0;
}

int main(){
    bool kit=reachesWater(44,25,Drink,1440,1615);
    bool leo=reachesWater(473,17,Eat,1869,2013);
    assert(kit && leo);
}
