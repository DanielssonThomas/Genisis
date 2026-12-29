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
    assert(world.holdsTitle(0,0) && !world.holdsTitle(0,1));
    assert(world.permits(0,1,Storm::Occupy|Storm::Pass|Storm::UseSite));
    assert(!world.permits(0,1,Storm::Alter) && !world.permits(0,1,Storm::Transfer));
    assert(!world.grantSite(0,1,{2},Storm::Alter));
    assert(!world.grantSite(0,1,{2},Storm::Transfer));
    assert(!world.grantSite(0,1,{2},Storm::UseSite));
    int expiry=world.time+60;
    assert(world.grantSite(0,0,{1,2},Storm::Pass,expiry));
    assert(world.grantSite(0,0,{1},Storm::Extract,expiry));
    assert(!world.grantSite(0,1,{2},Storm::Extract,expiry+1));
    assert(!world.grantSite(0,1,{2},Storm::Extract));
    assert(world.grantSite(0,1,{2},Storm::Extract,expiry));
    assert(!world.grantSite(0,0,{1,3},Storm::Alter));
    assert(!world.permits(0,1,Storm::Alter));

    // The guest must separately accept a share, even when already living here.
    assert(!world.executeOffer(0,1,"share-title"));
    assert(world.executeOffer(0,1,"share-title",true));
    assert(world.holdsTitle(0,0) && world.holdsTitle(0,1));
    assert(!world.executeOffer(0,2,"transfer-title"));
    assert(world.executeOffer(0,2,"transfer-title",true));
    assert(world.holdsTitle(0,0) && world.holdsTitle(0,1) && !world.holdsTitle(0,2));
    assert(!world.executeOffer(0,2,"transfer-title",true));
    assert(!world.executeOffer(1,2,"share-title-1",true));

    Record out;
    assert(world.archiveTitles(out));
    Storm restored=world;
    restored.titles.clear();
    Record in(out.data.str());
    assert(restored.archiveTitles(in));
    assert(restored.holdsTitle(0,0) && restored.holdsTitle(0,1));
    assert(restored.permits(0,2,Storm::Pass|Storm::Extract));
    assert(!restored.permits(0,2,Storm::UseSite));
    assert(!restored.executeOffer(1,2,"transfer-title-1"));
    assert(restored.executeOffer(1,2,"transfer-title-1",true));
    assert(restored.holdsTitle(0,2) && !restored.holdsTitle(0,0) && !restored.holdsTitle(0,1));
    assert(restored.place(1)==0 && restored.place(2)<0);
    assert(!restored.executeOffer(0,1,"share-title",true));
    assert(restored.permits(0,1,Storm::Extract));
    assert(!restored.permits(0,1,Storm::Alter));
    assert(!restored.permits(0,0,Storm::Transfer));
    restored.time=expiry;
    assert(!restored.permits(0,1,Storm::Extract));
    assert(restored.permits(0,1,Storm::Occupy));
    assert(!restored.executeOffer(0,1,"grant-alteration",true));
    assert(!restored.executeOffer(2,1,"grant-alteration-1"));
    assert(restored.executeOffer(2,1,"grant-alteration-1",true));
    assert(restored.permits(0,1,Storm::Alter) && !restored.permits(0,1,Storm::Transfer));
    assert(!restored.executeOffer(2,0,"invite-1",true));
    restored.leaveBed(1);
    assert(!restored.executeOffer(0,1,"invite"));
    assert(!restored.executeOffer(2,1,"invite-1"));
    assert(restored.executeOffer(2,1,"invite-1",true));
    assert(restored.place(1)==0 && !restored.spareBed(0));
    restored.stormNow();
    assert(!restored.spareBed(0) && restored.place(1)<0);
    assert(!restored.executeOffer(2,1,"invite-1",true));
    Record corrupt("1 0 2 0 0 0 -1 0 0 ");
    assert(!restored.archiveTitles(corrupt) && restored.holdsTitle(0,2));
    Record truncated(out.data.str().substr(0,out.data.str().size()/2));
    assert(!restored.archiveTitles(truncated) && restored.holdsTitle(0,2));
    assert(world.place(1)==0 && !world.spareBed(0));
    world.stormNow();
    assert(world.flooded(builder.site) && world.place(1)<0 && world.place(0)<0);
    assert(world.holdsTitle(0,1));
    std::cout<<"Shelter title checks passed\n";
}
