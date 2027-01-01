#include "../Source/Genisis/Construction/ExtensionReview.h"
#include "../Source/Genisis/Storage/Replay.h"
#include <cassert>
#include <iostream>

using namespace Clearing;

static void visitingCook(){
    Storm camp;
    assert(Construction::fullHousehold(camp));
    auto& room=camp.people[0];
    auto& cook=camp.people[2];
    camp.start=camp.time+180;
    room.furniture.set(Hearth);
    room.furniture.set(Rack);
    room.rack.sticks=2;
    room.rack.packWood.add(Oak,2);
    room.project.walls.condition=.55;
    room.project.walls.moisture=0;
    cook.pos=room.site;
    cook.task=Think;
    cook.skills.set(Meal);
    cook.provisions=cook.sticks=1;
    cook.foodExpiry=camp.time+120;
    cook.packWood.add(Oak,1);
    assert(!camp.canCook(cook));
    assert(camp.grantSite(0,0,{2},Storm::UseSite,camp.time+1));
    assert(!camp.canMoveStock(2,Storm::Good::Stick,false));
    assert(camp.startMeal(cook) && !cook.sticks && !cook.provisions);
    Storm expired=camp;
    ++expired.time;
    expired.advanceJob(2);
    assert(expired.people[2].job.type<0 && expired.people[0].rack.sticks==2);
    camp.advanceJob(2);
    assert(room.project.fire.active() && room.rack.sticks==1);
    assert(!cook.project.fire.active() && cook.job.type<0);
}

static void transferDuringWork(){
    Storm camp;
    assert(Construction::fullHousehold(camp));
    camp.controlled.fill(true);
    auto& builder=camp.people[0];
    builder.task=Think;
    assert(camp.executeOffer(0,1,"share-title",true));
    assert(camp.executeOffer(0,2,"transfer-title",true));
    assert(camp.holdsTitle(0,0) && camp.holdsTitle(0,1));

    // The second holder can finish the transfer while the builder is busy.
    Storm bay=camp;
    auto& owner=bay.people[0];
    owner.project.extension.wood=6;
    owner.task=Build;
    assert(owner.extending() && bay.ready(owner));
    assert(bay.executeOffer(1,2,"transfer-title-1",true));
    assert(!bay.permits(0,0,Storm::Alter));
    const auto before=owner.project.extension.work;
    const auto fraction=owner.project.fraction;
    bay.advanceBuild(0);
    assert(owner.project.extension.work==before && owner.project.fraction==fraction);

    builder.skills.set(Fire);
    const auto& bill=camp.kit[Hearth];
    builder.sticks=bill.wood;
    builder.stone=bill.stone;
    builder.packWood.add(Oak,bill.wood);
    assert(camp.upgrade(0,Hearth));
    assert(!builder.sticks && !builder.stone && builder.jobWood.count[Oak]==bill.wood);
    assert(camp.executeOffer(1,2,"transfer-title-1",true));
    assert(camp.holdsTitle(0,2) && !camp.permits(0,0,Storm::Alter));
    camp.advanceJob(0);
    assert(builder.job.type<0 && !builder.furniture[Hearth]);
    assert(builder.sticks==bill.wood && builder.stone==bill.stone);
    assert(builder.packWood.count[Oak]==bill.wood && !builder.jobWood.count[Oak]);
    camp.cancelJob(0);
    assert(builder.sticks==bill.wood && builder.stone==bill.stone);
    assert(!camp.upgrade(0,Hearth));

    // A fresh grant allows a new job using the builder's pack.
    assert(camp.grantSite(0,2,{0},Storm::Alter));
    assert(camp.upgrade(0,Hearth));
    for(int tick=0;tick<60 && builder.job.type>=0;++tick) camp.advanceJob(0);
    assert(builder.furniture[Hearth] && !builder.sticks && !builder.stone);
}

static void titleReplay(Storm world,int schema){
    // The title tapes also contain a construction step. Replay their actual
    // opening geometry and survey rules when generating the end checkpoint.
    auto controls=world.controlled;
    const auto opening=world.snapshot(schema);
    assert(world.loadRoster(opening,nullptr,PublicPopulation,true));
    world.controlled=controls;
    assert(world.snapshot(schema)==opening);
    std::stringstream tape;
    tape<<std::setprecision(17)<<"ClearingReplay 8 "<<std::quoted(opening)<<'\n';
    auto input=[&](char verb){
        tape<<verb<<' '<<world.time<<' '<<world.start<<' '<<world.end<<' '<<int(world.weather)
            <<' '<<world.intensity<<' '<<world.phaseIndex<<' '<<Replay::mask(world.controlled)<<' ';
    };
    input('S');
    tape<<Replay::mask(world.waiting)<<' '<<Replay::mask(world.fallback)<<" 0\n";
    world.step();
    input('E');
    tape<<std::quoted(world.snapshot(schema));
    Storm played;
    assert(Replay::play(tape,played));
    assert(played.snapshot(schema)==world.snapshot(schema));
    if(schema<48) assert(played.titles.empty() && played.holdsTitle(0,0));
    else assert(played.holdsTitle(0,1) && played.pendingTitle(played.titles.at(0)));
}

static void titleCheckpoint(){
    Storm world;
    assert(Construction::fullHousehold(world));
    world.people[0].sticks++;
    world.people[0].packWood.add(Oak,1);
    const auto legacy=world.snapshot(45);
    assert(!legacy.empty());
    for(int schema:{45,46,47}) titleReplay(world,schema);
    assert(world.snapshot(45)==legacy);
    const auto priorEvents=world.events.size();
    const int until=world.time+60;
    assert(world.grantSite(0,0,{2},Storm::Extract,until));
    assert(world.grantSite(0,2,{1},Storm::Extract,until));
    assert(world.approveTitle(0,0,1,false,true));
    assert(world.approveTitle(0,0,3,true,true));
    const auto saved=world.snapshot();
    assert(!saved.empty());
    Storm loaded;
    assert(loaded.restore(saved));
    assert(loaded.holdsTitle(0,0) && loaded.holdsTitle(0,1) && !loaded.holdsTitle(0,3));
    assert(loaded.permits(0,2,Storm::Extract) && !loaded.permits(0,2,Storm::Alter));
    assert(loaded.snapshot()==saved);
    const auto& proposal=loaded.titles.at(0);
    assert(proposal.candidate==3 && proposal.replace && proposal.expires==world.time+Storm::offerWindow);
    assert(proposal.approvals==std::vector<int>{0});
    assert(!loaded.approveTitle(0,0,3,true,true));
    assert(!loaded.grantSite(0,2,{3},Storm::Alter,until));
    assert(!loaded.grantSite(0,2,{3},Storm::Extract,until+1));
    assert(!loaded.grantSite(0,2,{3},Storm::Extract));
    assert(loaded.siteRights(0,3)==0);
    titleReplay(loaded,Storm::CurrentSchema);

    Storm withdrawn=loaded;
    withdrawn.people[0].consent=false;
    assert(!withdrawn.approveTitle(0,1,3,true,true));
    assert(withdrawn.holdsTitle(0,0) && withdrawn.holdsTitle(0,1));
    assert(loaded.approveTitle(0,1,3,true,true));
    assert(loaded.holdsTitle(0,3) && !loaded.holdsTitle(0,0) && !loaded.holdsTitle(0,1));
    assert(loaded.place(1)==0 && loaded.place(3)<0);
    assert(!loaded.collectStock(4,1));
    assert(loaded.ownedStock(1,Storm::Good::Stick)==world.ownedStock(1,Storm::Good::Stick));
    assert(loaded.permits(0,1,Storm::Occupy|Storm::Extract));
    assert(!loaded.permits(0,1,Storm::Alter) && !loaded.permits(0,1,Storm::Transfer));
    assert(loaded.restore(loaded.snapshot()) && loaded.holdsTitle(0,3));
    loaded.time=until-1;
    assert(loaded.permits(0,1,Storm::Extract) && loaded.permits(0,2,Storm::Extract));
    loaded.time=until;
    assert(!loaded.permits(0,1,Storm::Extract) && !loaded.permits(0,2,Storm::Extract));
    assert(loaded.permits(0,1,Storm::Occupy));

    // Each pre-title schema keeps the history of the agreements but cannot confer their rights.
    auto checkEvents=[&](const Storm& camp){
        assert(camp.events.size()==priorEvents+2);
        const auto& shared=camp.events[priorEvents];
        assert(shared.at==world.time && shared.actor==0 && shared.other==1 && shared.count==1);
        assert(shared.topic==Storm::Cooperation && shared.text=="shared shelter title");
        const auto& pending=camp.events[priorEvents+1];
        assert(pending.at==world.time && pending.actor==0 && pending.other==3 && pending.count==1);
        assert(pending.topic==Storm::Promises && pending.text=="approved shelter title / awaiting other holders");
    };
    checkEvents(world);
    Storm withoutTitles=world;
    withoutTitles.titles.clear();
    for(int schema:{45,46,47}){
        const auto projected=world.snapshot(schema);
        assert(!projected.empty() && projected!=legacy);
        assert(projected==withoutTitles.snapshot(schema));
        assert(loaded.restore(projected) && loaded.snapshot(schema)==projected);
        checkEvents(loaded);
        assert(loaded.titles.empty() && loaded.holdsTitle(0,0) && !loaded.holdsTitle(0,1));
        assert(loaded.place(1)==0 && loaded.place(3)<0);
        assert(loaded.siteRights(0,1)==(Storm::Occupy|Storm::Pass|Storm::UseSite));
        assert(loaded.siteRights(0,2)==0 && loaded.siteRights(0,3)==0);
    }

    // Pre-title saves restore the builder and bed without carrying newer approvals.
    assert(loaded.restore(legacy) && loaded.snapshot(45)==legacy);
    assert(loaded.titles.empty() && loaded.holdsTitle(0,0) && loaded.place(1)==0);
    assert(!loaded.permits(0,1,Storm::Alter) && !loaded.permits(0,1,Storm::Transfer));
}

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
    {
        Storm kitchen=world;
        auto& room=kitchen.people[0];
        kitchen.start=kitchen.time+180;
        room.furniture.set(Hearth);
        assert(kitchen.titles.empty() && kitchen.installed(room,Hearth));
        for(int i:{1,2}){
            auto& cook=kitchen.people[i];
            cook.pos=room.site;
            cook.skills.set(Meal);
            cook.provisions=cook.sticks=1;
            cook.foodExpiry=kitchen.time+120;
            cook.packWood.add(Oak,1);
        }
        assert(!kitchen.canCook(kitchen.people[2]));
        auto& guest=kitchen.people[1];
        assert(kitchen.canCook(guest));
        assert(kitchen.startMeal(guest) && !guest.sticks && !guest.provisions);
    }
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
    builder.sticks=1;
    builder.packWood.add(Oak,1);
    assert(!world.collectStock(2,1) && world.ownedStock(1,Storm::Good::Stick)==1);

    // Every signature must still be valid when the last holder agrees.
    for(int reason=0;reason<3;reason++){
        Storm stale=world;
        assert(stale.executeOffer(0,2,"transfer-title",true));
        auto& signer=stale.people[0];
        if(reason==0) signer.consent=false;
        else {
            signer.departed=true;
            if(reason==2) signer.deathCause=1;
        }
        assert(!stale.executeOffer(1,2,"transfer-title-1",true));
        assert(stale.holdsTitle(0,0) && stale.holdsTitle(0,1) && !stale.holdsTitle(0,2));
    }

    // Declining or letting the second request expire permits a fresh agreement.
    for(bool decline:{true,false}){
        Storm pending=world;
        assert(pending.commit(0,{"transfer-title",3},pending.options(0)));
        assert(pending.commit(2,{"accept",1},pending.options(2)));
        assert(pending.holdsTitle(0,0) && pending.holdsTitle(0,1));
        pending.people[2].job={};
        assert(pending.commit(1,{"transfer-title-1",3},pending.options(1)));
        auto reply=pending.options(2);
        if(decline) assert(pending.commit(2,{"decline",2},reply));
        else pending.time=pending.inbox[2].expires+1;
        assert(!pending.commit(2,{"accept",2},reply));
        assert(pending.holdsTitle(0,0) && pending.holdsTitle(0,1) && !pending.holdsTitle(0,2));
        pending.people[0].job={};
        pending.people[1].job={};
        assert(pending.commit(0,{"transfer-title",2},pending.options(0)));
        assert(pending.commit(1,{"accept",1},pending.options(1)));
        assert(!pending.holdsTitle(0,0) && pending.holdsTitle(0,1));
        assert(!pending.collectStock(2,1) && pending.ownedStock(1,Storm::Good::Stick)==1);
    }
    visitingCook();
    transferDuringWork();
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
    titleCheckpoint();
    std::cout<<"Shelter title checks passed\n";
}
