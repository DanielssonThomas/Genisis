#include "../Source/Genisis/Storm.h"
#include <cassert>
#include <iostream>
using namespace Clearing;
int main(){
    Storm a(731,false,8);
    a.observe(a.people[0]);
    a.people[1].remember("PRIVATE_SENTINEL");
    auto request=a.options(0);
    assert(request.find("PRIVATE_SENTINEL")==std::string::npos);
    assert(request.find("forage")==std::string::npos);
    assert(!a.commit(0,{"forage",1},request));
    Storm b=a;
    assert(a.commit(0,{"drink",0},request));
    assert(b.commit(0,{"eat",1},request));
    a.step(); b.step();
    assert(a.people[0].pos.distance(b.people[0].pos)>1);
    assert(!a.commit(0,{"eat",1},request));
    assert(!b.commit(0,{"teach",99},request));
    assert(!a.events.empty());
    Storm world(731,false,2);
    world.controlled[0]=world.controlled[1]=true;
    for(auto& p:world.people){
        world.observe(p);
        p.consent=true;
        p.pos={0,0};
    }
    world.people[0].provisions=1;
    auto first=world.options(0);
    auto stale=world.options(1);
    assert(world.commit(0,{"offer-food",2},first));
    assert(!world.commit(1,{"drink",0},stale));
    assert(world.awaitingAnswer(0));
    auto pending=world.snapshot();
    Storm copy;
    assert(copy.restore(pending));
    copy.controlled=world.controlled;
    assert(copy.snapshot()==pending);
    assert(copy.commit(1,{"decline",1},copy.options(1)));
    assert(copy.people[0].provisions==1 && copy.people[1].provisions==0);
    auto consent=world.options(1);
    world.people[0].consent=false;
    assert(!world.commit(1,{"accept",1},consent));
    world.people[0].consent=true;
    assert(world.commit(1,{"accept",1},world.options(1)));
    assert(world.people[0].provisions==0 && world.people[1].provisions==1);
    Storm routine(731,false,1);
    routine.people[0].hunger=.97;
    routine.controlled[0]=routine.waiting[0]=true;
    routine.step();
    assert(routine.people[0].task==Eat);
    Storm before(731,false,1);
    Record old;
    old.data<<"Genisis 2 1 0 0 ";
    before.archive(old,1);
    assert(copy.restore(old.data.str()+" EndOfCamp") && copy.events.empty());
    std::cout<<"Different routes, isolation and stale action checks passed\n";
}
