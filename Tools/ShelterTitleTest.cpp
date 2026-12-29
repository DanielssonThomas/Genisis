#include "../Source/Genisis/Storm.h"
#include <cassert>
#include <iostream>

using namespace Clearing;

int main(){
    Storm world(731,false,3,Marsh);
    auto& builder=world.people[0];
    builder.site={0,4};
    builder.wood=6;
    builder.work=180;
    world.kit[builder.house].capacity=2;
    for(auto& person:world.people){
        person.pos={1,double(person.id)};
        person.task=Think;
        world.controlled[person.id-1]=true;
    }

    // A real invitation gives a safe place, without authority to share the site.
    assert(world.executeOffer(0,1,"invite"));
    assert(world.place(1)==0 && !world.spareBed(0));
    assert(!world.executeOffer(1,2,"share-title",true));

    // The guest must separately accept a share, even when already living here.
    assert(!world.executeOffer(0,1,"share-title"));
    assert(world.executeOffer(0,1,"share-title",true));
    assert(world.place(1)==0 && !world.spareBed(0));
    world.stormNow();
    assert(world.flooded(builder.site) && world.place(1)<0 && world.place(0)<0);
    std::cout<<"Shelter title checks passed\n";
}
