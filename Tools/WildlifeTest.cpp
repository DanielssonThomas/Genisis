#include "../Source/Genisis/Storm.h"
#include <cassert>
#include <iostream>
using namespace Clearing;

int main(){
    Storm world(731,false,2);
    world.settle();
    world.turns=0;
    assert(world.revealed({}) && !world.revealed({100,0}) && !world.beasts.empty());
    auto& hunter=world.people[0];
    hunter.pos={100,0};
    world.people[1].pos={0,0};
    world.beasts={{hunter.pos,Storm::Hare}};
    world.wildlifeStep();
    assert(world.revealed(hunter.pos) && world.beasts.front().pos.distance(hunter.pos)>4);
    hunter.tool=false;
    hunter.stone=0;
    world.beasts={{hunter.pos,Storm::Bear}};
    world.wildlifeStep();
    assert(world.encounterAt==world.time && world.instinct.find("fists")!=std::string::npos);
    Storm loaded;
    assert(loaded.restore(world.snapshot()));
    assert(loaded.explored==world.explored && loaded.beasts.front().opponent==0);
    for(int tick=0;tick<5;tick++) loaded.step();
    assert(loaded.wound[0] && loaded.people[0].collapse && loaded.beasts.front().awayUntil>loaded.time);
    auto& helper=loaded.people[1];
    helper.pos=loaded.people[0].pos;
    loaded.cancelJob(1);
    loaded.release(1);
    helper.task=Think;
    helper.social=helper.trust=1;
    helper.thirst=helper.hunger=helper.tired=0;
    int before=loaded.people[0].collapse;
    loaded.controlled[1]=true;
    loaded.aidWounded(0);
    assert(loaded.people[0].collapse==before);
    assert(loaded.commit(1,{"first-aid",1},loaded.options(1)));
    assert(loaded.people[0].collapse==before-4);
    loaded.controlled[1]=false;
    helper.task=Think;
    before=loaded.people[0].collapse;
    loaded.aidWounded(0);
    assert(loaded.people[0].collapse<before && helper.helped==0);

    hunter.skills[Snaring]=true;
    hunter.sticks=hunter.fibre=1;
    hunter.collapse=0;
    world.beasts={{hunter.pos,Storm::Hare}};
    world.wildlifeStep();
    assert(world.herd[0]==1 && !hunter.fibre && !hunter.sticks);
    hunter.hunger=.7;
    world.time=120;
    world.wildlifeStep();
    assert(hunter.hunger==0);
    std::cout<<"Exploration, flight, combat, recovery, trapping and herd food passed\n";
}
