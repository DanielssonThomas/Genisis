#include "Construction/Doorway.h"
#include "../Source/Genisis/Storage/Replay.h"
#include <cassert>
using namespace Clearing;

int main(){
    Storm world;
    assert(DoorTrial::opening(world,-1));
    world.step();
    assert(world.people[0].tired<.65);
    for(int item:{WovenFlap,PivotDoor}){
        assert(DoorTrial::opening(world,item));
        Storm loaded;
        assert(loaded.restore(world.snapshot()));
        world.step();
        // The unlatched leaf has yet to clear the entrance.
        assert(world.people[0].tired>=.65);
    }
}
