#include "../Source/Genisis/Storm.h"
#include "../Source/Genisis/Construction/ExtensionReview.h"
#include "../Source/Genisis/Storage/Replay.h"
#include <iostream>
#include <cassert>
using namespace Clearing;
// The same physical layout is soft marsh on 731 and firm ground on 97.
static Storm cleared(int count=2,int seed=97){
    Storm s(seed,false,count);
    s.settle();
    s.turns=0;s.beasts.clear();s.woodland.clear();
    for(auto& tree:s.trees) tree.pos={36,40};
    s.trees[0]={{10,0},6,-1,Oak,0}; // original controlled six-log stand
    for(auto& p:s.people){
        p.site={};p.pos={1.,double(p.id)};p.seen=true;
        p.thirst=p.hunger=p.tired=0;
        p.discovered={0};p.discoveredMask[0]=true;
        s.facing[p.id-1]=0;
    }
    return s;
}
static void reservations(){
    auto s=cleared();
    auto& p=s.people[0];
    Point lot{8,8};
    auto marsh=cleared(2,731);
    assert(marsh.assessGround(lot).suitability<.34 && !marsh.survey(0,false,&lot).project.claimed());
    assert(s.assessGround(lot).suitability>=.34);
    auto pick=s.survey(0,false,&lot);
    assert(pick.project.claimed());
    auto second=s.survey(1,false,&lot);
    assert(second.project.claimed());
    auto old=s.trees[1].pos;
    for(auto spot:{lot,pick.project.entry(lot),pick.project.pile(lot),pick.project.local(lot,3.8)}){
        s.trees[1].pos=spot;
        auto before=s.snapshot();
        assert(!s.claim(0,pick) && before==s.snapshot());
    }
    s.trees[1].pos=old;
    assert(s.claim(0,pick) && !s.claim(1,second));
    assert(!s.fits(1,lot,pick.project));
    assert(s.reserveDelivery(0,0));
    p.task=Gather;
    assert(s.materials(0).reserved==1);
    p.pos=s.trees[0].pos;p.strength=55;
    s.step();
    assert(s.materials(0).transit==1 && !s.materials(0).reserved);
    p.pos=p.project.pile(lot);
    s.step();
    assert(s.materials(0).loose==1 && !p.load && s.trees[0].stock==5);
    p.task=Build;p.pos=p.project.entry(lot);
    for(int t=0;t<45;t++) s.advanceBuild(0);
    assert(p.work>30 && p.work<=54 && s.materials(0).used==1);
    s.release(0);
    assert(!s.constructionAnchor(0).active);
    auto before=s.snapshot();
    Storm saved;
    assert(saved.restore(before) && saved.snapshot()==before);
    for(int t=0;t<12;t++){s.step();saved.step();}
    assert(s.snapshot()==saved.snapshot());
    int salvage=s.materials(0).recoverable;
    int total=0;for(auto& t:s.trees) total+=t.stock;
    int load=p.load;
    s.retireSite(0,false);
    for(auto& t:s.trees) total-=t.stock;
    assert(-total==salvage+load && !p.project.claimed() && p.wood==0);
    auto barren=cleared(1);
    barren.trees[0].stock=0;
    assert(!barren.chooseSite(0) && !barren.people[0].project.claimed());
}
static void sectionTape(Storm camp,int schema){
    // Include a full inspection on both sides of the format change.
    auto input=camp.snapshot(schema);
    auto controls=camp.controlled;
    assert(camp.loadRoster(input,nullptr,PublicPopulation,true));
    camp.controlled=controls;
    std::stringstream tape;
    tape<<"ClearingReplay 6 "<<std::quoted(input)<<'\n'<<std::setprecision(17);
    camp.replayBeforeSections=schema<23;
    camp.historicalRestoration(schema<28);
    auto command=[&](char kind){
        tape<<kind<<' '<<camp.time<<' '<<camp.start<<' '<<camp.end<<' '<<int(camp.weather)<<' '
            <<camp.intensity<<' '<<camp.phaseIndex<<' '<<Replay::mask(camp.controlled)<<' ';
    };
    for(int tick=0;tick<35;++tick){
        command('S');
        tape<<Replay::mask(camp.waiting)<<' '<<Replay::mask(camp.fallback)<<" 0\n";
        camp.step();
    }
    command('E');
    tape<<std::quoted(camp.snapshot(schema))<<'\n';
    Storm played;
    assert(Replay::play(tape,played) && !played.replayBeforeSections);
}
static void sectionWeather(){
    using namespace Construction;
    Storm world;
    assert(Construction::fullHousehold(world));
    auto& p=world.people[0];
    auto& a=p.project;
    auto& bay=a.extension;
    bay.work=180;
    bay.wood=6;
    p.task=Think;
    GroundAssessment soil=world.assessGround(p.site);
    auto poor=a,drained=a;
    for(int tick=0;tick<18;++tick){
        soil.drainage=.12;
        Storm::ageRoom(a,poor,p.deliveries,soil,1,false,.1,0);
        soil.drainage=.9;
        Storm::ageRoom(a,drained,p.deliveries,soil,1,false,.1,0);
        assert(poor.moisture>drained.moisture);
        if(!tick) assert(poor.condition==drained.condition);
    }
    assert(poor.mold>drained.mold && poor.rot>drained.rot && poor.condition<drained.condition);
    assert(poor.supports.moisture>drained.supports.moisture && poor.roof.condition==drained.roof.condition);
    double water=poor.moisture,decay=poor.rot;
    Storm::ageRoom(a,poor,p.deliveries,soil,0,false,.1,0);
    assert(poor.moisture<water && poor.rot>=decay);
    for(auto& q:world.people) q.pos=p.pos;
    world.controlled.fill(true);
    assert(world.executeOffer(0,2,"invite"));
    p.pos=p.site;
    world.people[2].pos=a.bay(p.site);
    world.intensity=.6;
    world.stormNow();
    assert(world.place(2)==0 && world.place(0)==0);
    auto intact=world.exposureAt(0);
    auto guest=world.exposureAt(2);
    bay.roof.condition=.79;
    assert(world.exposureAt(2).soaking>guest.soaking && world.exposureAt(0).cover==intact.cover);
    world.scoreRoom(2,0);
    assert(world.people[2].protection<world.shelter(0).protectionNow());
    bay.roof.condition=.40;
    assert(world.place(2)<0 && world.place(0)==0 && world.exposureAt(0).cover==intact.cover);
    bay.roof.condition=.21;
    assert(world.place(2)<0 && world.place(0)==0);
    assert(p.patching() && p.workSite().distance(a.bay(p.site))==0);
    auto repair=world;
    auto& owner=repair.people[0];
    owner.task=Build;
    owner.pos=owner.project.entry(owner.workSite());
    owner.sticks=2*owner.project.plan().patch;
    for(int tick=0;tick<12;++tick) repair.advanceBuild(0);
    assert(owner.patching() && repair.place(2)<0 && owner.sticks==owner.project.plan().patch);
    owner.task=Build;
    for(int tick=0;tick<24;++tick) repair.advanceBuild(0);
    assert(!owner.patching() && repair.place(2)==0 && !owner.sticks);
    assert(owner.project.extension.roof.condition>.9 && owner.project.condition==a.condition);
    bay.roof.condition=1;
    a.roof.condition=.79;
    assert(world.exposureAt(0).soaking>intact.soaking && world.exposureAt(2).cover==guest.cover);

    a.roof.condition=.40;
    assert(world.exposureAt(0).soaking>intact.soaking && world.place(2)==0 && world.exposureAt(2).cover==guest.cover);
    a.roof.condition=.79;
    sectionTape(world,22);
    static_cast<RoomStructure&>(a)=poor;
    static_cast<RoomStructure&>(bay)=drained;
    bay.roof.condition=.8;
    bay.roof.moisture=.65;
    sectionTape(world,23);
    auto wetHome=world.snapshot();
    Storm twin;
    assert(twin.restore(wetHome) && twin.snapshot()==wetHome);
    auto& restored=twin.people[0].project;
    assert(restored.rot==a.rot && restored.mold==a.mold && restored.supports.moisture==a.supports.moisture);
    assert(restored.extension.roof.moisture==bay.roof.moisture && restored.extension.roof.condition==.8);
    assert(twin.exposureAt(2).soaking==world.exposureAt(2).soaking);
    twin.controlled=world.controlled;
    for(int tick=0;tick<90;++tick){world.step();twin.step();}
    assert(world.snapshot()==twin.snapshot());
    for(double invalid:{-.1,1.1}){
        auto bad=world;
        bad.people[0].project.extension.roof.moisture=invalid;
        assert(!twin.restore(bad.snapshot()) && world.snapshot()==twin.snapshot());
    }
    std::cout<<"Sections PASS: matched drainage, isolated leaks, repair, historical replay and wet reload. "
             <<"Dry vs poor footing moisture "<<drained.moisture<<" / "<<poor.moisture
             <<" rot "<<drained.rot<<" / "<<poor.rot<<"\n";
}
static void evacuationWithInvitation(Storm world){
    auto& host=world.people[0];
    auto& resident=world.people[2];
    resident.project=host.project;
    resident.project.extension={};
    resident.site=host.project.local(host.site,10);
    resident.house=host.house;
    resident.work=180;
    resident.wood=6;
    resident.tired=.5;
    auto& bay=host.project.extension;
    bay.supports.condition=.20;
    resident.pos=resident.site;
    assert(resident.bed==0 && world.place(2)==2);
    world.step();
    assert(resident.task==Sleep && world.covered(2));

    // Either bed can fail while the other is available or closed.
    for(bool atHome:{true,false}) for(bool alternative:{false,true}){
        auto failure=world;
        auto& sleeper=failure.people[2];
        auto& invitation=failure.people[0].project.extension;
        if(!atHome) invitation.supports.condition=1.;
        auto lot=atHome?sleeper.site:host.sleepSite(2);
        sleeper.pos=lot;
        assert(failure.place(2)==(atHome?2:0));
        sleeper.project.supports.condition=(!atHome && alternative)?1.:.20;
        invitation.supports.condition=(atHome && alternative)?1.:.20;
        int fallback=atHome?0:2;
        assert(failure.place(2)==(alternative?fallback:-1));
        for(int tick=0;tick<15 && sleeper.pos.distance(lot)<Storm::houseRadius+.2;++tick) failure.step();
        assert(sleeper.pos.distance(lot)>=Storm::houseRadius+.2);
        assert(sleeper.bed==0 && invitation.guest==2);
    }
}
static void restoration(){
    using namespace Construction;
    Storm world;
    assert(fullHousehold(world));
    auto& p=world.people[0];
    auto& a=p.project;
    auto& bay=a.extension;
    bay.work=180;
    bay.wood=6;
    world.controlled.fill(true);
    for(auto& q:world.people){q.pos=p.pos;q.task=Think;}
    assert(world.executeOffer(0,2,"invite"));
    for(int i:{0,1,2}){
        world.people[i].task=Sleep;
        world.people[i].pos=p.sleepSite(i);
    }
    const auto intact=world.shelter(0,2);
    assert(intact.occupants==3 && intact.capacity==3);
    evacuationWithInvitation(world);
    auto mainFailure=world;
    mainFailure.people[0].project.supports.condition=.20;
    assert(mainFailure.place(0)<0 && mainFailure.place(1)<0 && mainFailure.place(2)==0);
    assert(mainFailure.shelter(0).capacity==1 && mainFailure.shelter(0,2).protectionNow()==intact.protectionNow());
    // An invite must use an open room even when the other promise has lapsed.
    auto openBay=mainFailure;
    openBay.people[0].task=Think;
    openBay.people[3].pos=openBay.people[0].pos;
    openBay.leaveBed(1);
    openBay.leaveBed(2);
    assert(openBay.spareBed(0) && openBay.executeOffer(0,3,"invite"));
    assert(openBay.people[0].guest<0 && openBay.people[0].project.extension.guest==3);
    assert(openBay.place(3)==0 && openBay.place(0)<0 && !openBay.spareBed(0));
    openBay.people[3].pos=openBay.people[0].sleepSite(3);
    assert(openBay.covered(3) && openBay.sleepRecovery(3,0)>0);
    auto openMain=world;
    openMain.people[0].task=Think;
    openMain.people[3].pos=openMain.people[0].pos;
    openMain.leaveBed(1);
    openMain.leaveBed(2);
    openMain.people[0].project.extension.roof.condition=.1;
    assert(openMain.spareBed(0) && openMain.executeOffer(0,3,"invite"));
    assert(openMain.people[0].guest==3 && openMain.people[0].project.extension.guest<0);
    assert(openMain.place(3)==0 && openMain.place(0)==0 && !openMain.spareBed(0));
    mainFailure.people[0].project.condition=.20;
    assert(!mainFailure.shelter(0).capacity && mainFailure.place(2)<0);

    auto zero=world;
    zero.people[0].project.supports.condition=0;
    zero.time=330;
    zero.inspectStructure(0);
    assert(zero.people[0].project.claimed() && zero.place(2)==0 && zero.place(0)<0);
    Storm loadedZero;
    assert(loadedZero.restore(zero.snapshot()) && loadedZero.place(2)==0);
    auto& resident=world.people[2];
    auto lot=a.bay(p.site);
    bay.supports.condition=.20;
    assert(world.place(2)<0 && world.place(0)==0 && world.place(1)==0);
    assert(world.shelter(0).capacity==2 && !world.shelter(0,2).protectionNow());
    for(int tick=0;tick<15 && resident.pos.distance(lot)<Storm::houseRadius+.2;++tick) world.step();
    assert(resident.task!=Sleep && resident.pos.distance(lot)>=Storm::houseRadius+.2 && resident.bed==0);
    assert(!world.covered(2) && bay.guest==2);

    const int bill=a.plan().patch;
    const int kit=a.fitted,oak=a.fittings.count[Oak];
    p.sticks=bill;
    p.packWood.add(Oak,bill);
    p.task=Build;
    p.pos=a.entry(p.site);
    for(int t=0;t<24;++t) world.advanceBuild(0);
    assert(!a.mending && p.sticks==bill && a.fitted==kit);
    p.pos=a.entry(lot);
    p.task=Build;
    for(int t=0;t<11;++t) world.advanceBuild(0);
    assert(a.mending==11 && p.sticks==bill && a.fitted==kit);
    p.pos=a.entry(p.site);
    world.advanceBuild(0);
    assert(a.mending==11 && p.sticks==bill);
    p.pos=a.entry(lot);
    p.task=Build;
    Storm twin;
    auto previous=world;
    previous.people[0].project.mending=19;
    assert(twin.restore(previous.snapshot(27)) && twin.people[0].project.mending==11);
    assert(twin.restore(twin.snapshot()));
    sectionTape(previous,27);
    auto switched=world;
    switched.people[0].project.supports.condition=.1;
    switched.people[0].pos=a.entry(p.site);
    switched.advanceBuild(0);
    assert(switched.people[0].project.mending==1 && switched.people[0].sticks==bill);
    assert(twin.restore(world.snapshot(27)) && twin.people[0].project.mending==11);
    assert(twin.restore(world.snapshot()));
    twin.advanceBuild(0);
    world.advanceBuild(0);
    assert(twin.snapshot()==world.snapshot());
    const double temporary=world.shelter(0,2).protectionNow();
    assert(temporary>0 && temporary<intact.protectionNow() && world.place(2)<0);
    assert(!p.sticks && a.fitted==kit+bill && a.fittings.count[Oak]==oak+bill);
    assert(!world.ready(p) && p.patching() && world.shelter(0).capacity==2);
    assert(world.exposureAt(0).cover>0 && !world.covered(0));
    auto invalid=world;
    invalid.people[0].project.extension.braces=0;
    assert(!twin.restore(invalid.snapshot()) && twin.snapshot()==world.snapshot());
    invalid=world;
    invalid.people[0].project.mending=11;
    invalid.people[0].project.repairJob=Project::RestoreMain;
    assert(!twin.restore(invalid.snapshot()) && twin.snapshot()==world.snapshot());
    for(int t=0;t<30;++t) world.advanceBuild(0);
    assert(!a.mending && world.place(2)<0);
    p.sticks=bill;
    p.packWood.add(Oak,bill);
    p.task=Build;
    for(int t=0;t<23;++t) world.advanceBuild(0);
    assert(world.place(2)<0 && p.sticks==bill && a.mending==23);
    assert(twin.restore(world.snapshot()));
    twin.advanceBuild(0);
    world.advanceBuild(0);
    assert(twin.snapshot()==world.snapshot() && world.place(2)==0 && world.shelter(0).capacity==3);
    assert(!p.sticks && a.fitted==kit+2*bill && a.fittings.count[Oak]==oak+2*bill);
    assert(!p.patching() && !a.mending && world.shelter(0,2).protectionNow()>temporary);
    assert(!a.braces && !a.shored && bay.braces==2 && !bay.shored && bay.roof.condition>.9);
    std::cout<<"Restoration PASS: sleepers evacuated, promised bay returned, two paid stages, "<<2*bill
             <<" sticks and "<<Project::shoreTicks+Project::restoreTicks<<" ticks, temporary cover "<<temporary
             <<" restored "<<world.shelter(0,2).protectionNow()<<"\n";
    auto finished=world.snapshot();
    world.advanceBuild(0);
    assert(finished==world.snapshot());
    p.pos=a.pile(p.site); // Clear the bay entrance for the returning resident.
    resident.task=Sleep;
    resident.tired=.5;
    for(int tick=0;tick<30 && resident.tired>=.5;++tick) world.step();
    assert(world.covered(2) && resident.task==Sleep && resident.tired<.5);
}
static void integrity(){
    using namespace Construction;
    GroundAssessment rock{},mud{};
    rock.stability=.97;rock.moisture=.1;rock.drainage=.9;rock.flood=.02;rock.slope=.1;rock.suitability=.94;
    mud.stability=.2;mud.moisture=.92;mud.drainage=.16;mud.flood=.68;mud.slope=.1;mud.suitability=.5;
    auto s=cleared(1);
    auto& p=s.people[0];
    auto& a=p.project;
    a.design=Byre;p.site={8,8};p.wood=6;p.task=Build;p.pos=a.entry(p.site);
    assert(s.constructionAnchor(0).active);
    int base=p.dexterity;
    p.dexterity=7;
    double novice=s.aptitude(0,Deck);
    p.tool=true;
    assert(s.aptitude(0,Deck)>novice);
    p.dexterity=base;p.skills[Timber]=true;a.practice=13;
    assert(s.aptitude(0,Deck)>novice+.2);
    a.risk=rock.hazard();
    double dry=Storm::wear(a,false,false);
    a.risk=mud.hazard();
    double unsafe=Storm::wear(a,false,false);
    assert(unsafe>dry);
    a.prepare=true;
    while(p.work<180) s.advanceBuild(0);
    assert(Storm::wear(a,false,false)<unsafe && a.reinforced);
    assert(s.shelter(0).capacity==2 && s.shelter(0).occupants==1 && s.shelter(0).roof==1);
    a.reinforced=false;
    for(int t=0;t<4;t++){s.time+=30;s.inspectStructure(0);}
    assert(a.condition<.72 && a.condition>0);
    auto evacuated=s;
    evacuated.people[0].project.condition=.22;
    auto unsafeRoof=evacuated.shelter(0);
    if(unsafeRoof.capacity || unsafeRoof.roof || unsafeRoof.protection){
        std::cerr<<"FAIL unsafe roof reports "<<unsafeRoof.roof<<" cover, "<<unsafeRoof.protection<<" protection\n";
        std::exit(1);
    }
    auto doomed=s;
    p.sticks=2;p.task=Build;
    for(int j=0;j<24;j++) s.advanceBuild(0);
    assert(a.condition>.9 && a.repaired && p.sticks==1);
    for(int t=0;t<32;t++){doomed.time+=30;doomed.inspectStructure(0);}
    assert(!doomed.people[0].project.claimed() && !doomed.shelter(0).capacity);
    assert(doomed.trees.back().stock==int(6*plans[Byre].salvage));
}

static void teamwork(){
    auto s=cleared();
    auto& p=s.people[0];auto& q=s.people[1];
    Point lot{8,8};
    assert(s.claim(0,s.survey(0,false,&lot)));
    assert(s.canHaul(0,1,0) && s.reserveDelivery(0,0));
    s.startHaul(0,1,false);
    assert(s.materials(0).reserved==3 && !s.reserveWood(1,0));
    p.strength=80;q.strength=70;
    p.pos={10,-.82};q.pos={10,.82};
    s.step();
    assert(p.task==Carry && p.load==3 && q.task==Carry);
    Storm loaded;
    assert(loaded.restore(s.snapshot()) && loaded.snapshot()==s.snapshot());
    loaded.release(0);
    assert(loaded.trees.back().stock==3 && loaded.trees[0].owner<0 && !loaded.people[0].load);
    p.pos=p.project.pile(p.site);q.pos=p.project.local(p.site,3.8,.85);
    s.step();
    assert(p.wood==3 && !p.load && q.helped==0 && p.guest==1 && q.bed==0);
    assert(s.materials(0).loose+s.materials(0).used+s.trees[0].stock==6);
}
static void sleepingPlaces(){
    Storm s(731,false,3,Marsh);
    auto& host=s.people[0];
    host.site={0,4};
    host.wood=6;
    host.work=179;
    for(auto& p:s.people){
        p.pos={1,double(p.id)};
        p.task=Think;
        s.controlled[p.id-1]=true;
    }
    assert(!s.spareBed(0) && !s.shelter(0).capacity && s.place(0)<0);
    host.work=180;
    auto& beds=s.kit[host.house].capacity;
    beds=1;
    host.priorityUntil=s.time+30;
    assert(!s.spareBed(0)); // The owner will return after guest priority expires.
    host.work=0;
    host.wood=0;
    s.people[1].pos=host.pos;
    assert(!s.canHaul(0,1,0)); // A haul pledge also needs room for two.
    beds=2;
    assert(s.canHaul(0,1,0));
    host.work=180;
    host.wood=6;
    auto flooded=s;
    flooded.stormNow();
    assert(!flooded.spareBed(0) && !flooded.canOffer(0,1,"invite"));
    assert(s.canOffer(0,1,"invite") && s.canOffer(0,2,"invite"));
    assert(s.executeOffer(0,1,"invite") && !s.executeOffer(0,2,"invite"));
    // A delayed response may reach the simulation after the offer list changed.
    assert(s.interact(2,0,Invite));
    assert(s.agreements.back().outcome==-1);
    assert(host.guest==1 && s.people[1].bed==0 && s.people[2].bed<0);
    assert(s.place(0)<0 && s.place(1)==0 && s.shelter(0).occupants==1);
    s.time=host.priorityUntil;
    Storm loaded;
    assert(loaded.restore(s.snapshot()) && loaded.snapshot()==s.snapshot());
    assert(loaded.place(0)==0 && loaded.place(1)==0 && loaded.place(2)<0);
    auto room=loaded.dwellingOccupancy(0);
    assert(room.owner==0 && room.guest==1 && room.capacity==2 && room.occupants()==2);
    assert(loaded.shelter(0).occupants==2 && !loaded.spareBed(0));
    loaded.stormNow();
    assert(loaded.flooded(host.site));
    auto closed=loaded.dwellingOccupancy(0);
    assert(closed.flooded && closed.owner<0 && closed.guest<0 && !closed.capacity);
    assert(!loaded.shelter(0).capacity && !loaded.shelter(0).occupants);
    assert(loaded.place(0)<0 && loaded.place(1)<0);
    loaded.time=loaded.end;
    assert(loaded.place(0)==0 && loaded.place(1)==0);
    // A guest with their own roof counts in exactly one home.
    auto& guest=loaded.people[1];
    guest.wood=6;
    guest.work=180;
    assert(loaded.dwellingOccupancy(1).owner<0 && loaded.shelter(1).occupants==0);
    loaded.people[0].project.condition=.22;
    assert(!loaded.shelter(0).capacity && loaded.place(0)<0 && loaded.place(1)==1);
    assert(loaded.dwellingOccupancy(1).owner==1 && loaded.shelter(1).occupants==1);
    // A one-place save with an old priority promise must never admit both.
    beds=1;
    s.time=host.priorityUntil-1;
    assert(s.place(0)<0 && s.place(1)==0 && s.shelter(0).occupants==1);
    ++s.time;
    assert(s.place(0)==0 && s.place(1)<0 && s.shelter(0).occupants==1);
}
static void extensionWear(){
    Storm world;
    assert(Construction::fullHousehold(world));
    auto& p=world.people[0];
    auto& a=p.project;
    p.pos=a.entry(a.bay(p.site));
    p.sticks=0;
    p.packWood={};
    a.condition=.72;
    world.time=329; // Next step inspects the hut before the builder moves.
    assert(p.task==Build && world.ready(p));
    Storm restored;
    assert(restored.restore(world.snapshot()));
    world.step();
    assert(p.patching() && !world.ready(p));
    auto checkpoint=world.snapshot();
    assert(restored.restore(checkpoint) && restored.snapshot()==checkpoint);
    assert(p.task==Think && !a.mending && !a.extension.work);
    assert(p.pos.distance(a.entry(a.bay(p.site)))==0);

    // With brace sticks the same builder can walk back to the original door.
    auto& worker=restored.people[0];
    worker.sticks=worker.project.plan().patch;
    worker.packWood.add(Oak,worker.sticks);
    worker.task=Build;
    auto start=worker.pos;
    restored.step();
    assert(worker.task==Build && start.distance(worker.pos)>0);
    assert(world.restore(restored.snapshot()));
}
static void finishOfflineBay(Storm& world){
    int carried=0,stacked=0,dropped=0;
    for(int tick=0;tick<1300;++tick){
        auto& p=world.people[0];
        auto& bay=p.project.extension;
        int load=p.load,wood=bay.wood;
        world.step();
        if(p.load && !load){
            carried+=p.load;
            auto checkpoint=world.snapshot();
            assert(world.restore(checkpoint) && world.snapshot()==checkpoint);
            continue;
        }
        if(load && !p.load){
            assert(bay.wood==wood || bay.wood==wood+load);
            if(bay.wood==wood) dropped+=load;
            else stacked+=load;
        }
        if(bay.work==180){
            assert(carried==stacked+dropped && stacked==6 && world.shelter(0).capacity==3);
            std::cout<<"Sleeping bay offline PASS t="<<world.time<<" hauled="<<carried
                     <<" dropped="<<dropped<<" delivered="<<stacked<<" capacity="<<world.shelter(0).capacity<<"\n";
            return;
        }
        assert(world.shelter(0).capacity<=world.plannedBeds(0));
    }
    assert(false && "offline sleeping bay stalled");
}
static void offlineExtension(){
    Storm world;
    assert(Construction::fullHousehold(world));
    auto& host=world.people[0];
    assert(!world.historicalRooms && !host.project.spacious && host.project.orientation==2);
    assert(host.site.distance({-5.57998,9.3029})<.001);
    assert(host.project.extension.spacious && host.project.extension.side==-1);
    finishOfflineBay(world);

    Storm constrained;
    assert(Construction::furnishedLodge(constrained,166,false));
    assert(constrained.people[0].project.spacious);
    auto before=constrained.snapshot();
    assert(!constrained.commit(0,{"extend"},constrained.options(0)) && constrained.snapshot()==before);

    Storm current;
    assert(Construction::furnishedLodge(current,47,false));
    assert(current.commit(0,{"extend"},current.options(0)));
    assert(current.people[0].project.spacious && current.people[0].project.extension.spacious);
    current.controlled.fill(false);
    current.time=314;
    finishOfflineBay(current);
}
static void extension(){
    auto s=cleared(4);
    auto& p=s.people[0];
    auto& a=p.project;
    p.site={8,8};
    a.design=Construction::Lodge;
    p.house=Hut;
    p.work=180;
    p.wood=6;
    p.furniture[Roll]=true;
    p.skills[Timber]=true;
    p.social=1;
    p.strength=60;
    p.consent=true;
    p.pos=a.entry(p.site);
    p.tired=p.hunger=p.thirst=0;
    for(int i=0;i<s.size();++i){
        s.controlled[i]=true;
        s.people[i].task=Think;
        s.people[i].consent=true;
        if(i) s.people[i].pos={p.pos.x+i*.85,p.pos.y+1};
    }
    assert(s.executeOffer(0,1,"invite") && !s.spareBed(0));
    s.trees[0].pos=a.local(p.site,5);
    s.trees[0].stock=1;
    auto hidden=s;
    hidden.people[2].pos=hidden.people[3].pos={29,15};
    assert(!hidden.commit(0,{"extend"},hidden.options(0)));
    auto missing=s;
    missing.trees[0].stock=0;
    assert(!missing.commit(0,{"extend"},missing.options(0)));
    auto unwilling=s;
    unwilling.people[0].consent=false;
    assert(!unwilling.commit(0,{"extend"},unwilling.options(0)));
    auto blocked=s;
    blocked.trees[1].pos=a.local(p.site,0,5);
    blocked.trees[2].pos=a.local(p.site,0,-5);
    assert(!blocked.commit(0,{"extend"},blocked.options(0)));
    auto automatic=s;
    automatic.controlled[0]=false;
    automatic.time=45;
    automatic.plan(0);
    auto& builder=automatic.people[0];
    assert(builder.extending() && builder.task==Build);
    automatic.trees[0].stock=6;
    Storm twin;
    assert(twin.restore(automatic.snapshot()));
    // Controller assignments belong to the session. Hold observers still in both runs.
    twin.controlled=automatic.controlled;
    for(int tick=0;tick<1200 && builder.extending();++tick){
        automatic.step();
        twin.step();
        if(tick%90==0){
            assert(automatic.snapshot()==twin.snapshot());
            assert(twin.restore(automatic.snapshot()));
            twin.controlled=automatic.controlled;
        }
    }
    assert(builder.project.extension.work==180 && automatic.snapshot()==twin.snapshot());
    assert(s.commit(0,{"extend"},s.options(0)));
    assert(s.shelter(0).capacity==2 && !s.spareBed(0));
    assert(!s.fits(2,a.bay(p.site),a));
    auto paused=s;
    paused.people[0].project.condition=.6;
    paused.people[0].sticks=2;
    for(int tick=0;tick<24;tick++) paused.advanceBuild(0);
    assert(paused.people[0].project.condition>.9 && !paused.people[0].project.extension.work);
    // Work at the extension door, then collect one real load and exhaust the stand.
    int phases=0;
    auto build=[&]{
        p.task=Build;
        p.pos=a.entry(p.workSite());
        for(int tick=0;s.ready(p) && tick<500;++tick){
            auto anchor=s.constructionAnchor(0);
            assert(anchor.active);
            phases|=1<<anchor.phase;
            assert(s.shelter(0).capacity==2 && !s.spareBed(0));
            s.advanceBuild(0);
        }
        assert(p.task==Think);
    };
    build();
    assert(!s.ready(p) && !s.materials(0).used);
    for(int n=1;n<=6;++n){
        s.trees[0].stock=1;
        s.facing[0]=atan2(s.trees[0].pos.y-p.pos.y,s.trees[0].pos.x-p.pos.x);
        if(n==1){
            auto delegated=s;
            delegated.leader=0;
            delegated.groupPlan.goal=1;
            Storm::Assignment haul{p.id,1,0,s.time,3,s.trees[0].pos};
            assert(delegated.validTarget(0,haul));
            delegated.trees[0].pos.y+=.15;
            assert(!delegated.dispatchAssignment(0,haul) && delegated.trees[0].owner<0);
            delegated.trees[0].pos=haul.target;
            assert(delegated.dispatchAssignment(0,haul) && delegated.trees[0].owner==0);
        }
        assert(s.reserveDelivery(0,0));
        p.task=Gather;
        p.pos=s.trees[0].pos;
        s.step();
        assert(p.load==1 && !s.trees[0].stock && s.materials(0).used==n-1);
        Storm restored;
        assert(restored.restore(s.snapshot()) && restored.snapshot()==s.snapshot());
        p.pos=a.pile(p.site);
        s.step();
        assert(!p.load && s.materials(0).loose==1 && p.wood==6);
        assert(a.extension.wood==n && a.extension.deliveries[n-1]==Oak);
        build();
        assert(s.materials(0).used==n && !s.materials(0).loose);
        assert(restored.restore(s.snapshot()) && restored.snapshot()==s.snapshot());
        if(n<6){
            auto stalled=restored.snapshot();
            restored.advanceBuild(0);
            assert(restored.snapshot()==stalled && !restored.spareBed(0));
        }
    }
    assert(phases==(1<<Construction::Occupied)-1);
    assert(s.shelter(0).capacity==2+s.kit[Roll].capacity && s.spareBed(0));
    auto unavailable=s;
    unavailable.kit[Roll].capacity=0;
    assert(!unavailable.spareBed(0) && unavailable.shelter(0).capacity==2);
    for(auto& q:s.people) q.pos=p.pos;
    assert(s.executeOffer(0,2,"invite") && !s.executeOffer(0,3,"invite"));
    Storm saved;
    assert(saved.restore(s.snapshot()) && saved.place(2)==0 && saved.shelter(0).occupants==3);
    assert(!saved.people[0].project.spacious && saved.people[0].project.extension.spacious);
    // Both rooms in an occupied pre-change save must keep their sites and stock,
    // even if the new foundation would now fail a clearance check.
    {
        Storm original=s;
        auto& owner=original.people[0];
        owner.project.extension.spacious=false;
        owner.furniture[Rack]=true;
        owner.rack.sticks=2;
        owner.rack.packWood.add(Oak,2);
        owner.rack.fibre=owner.rack.stone=2;
        original.trees[1].pos=owner.project.local(owner.site,-1.95,2.50);
        auto legacy=original.snapshot(73);
        Storm migrated;
        assert(migrated.restore(legacy) && migrated.snapshot(73)==legacy);
        assert(migrated.snapshot()==original.snapshot() && migrated.place(1)==0 && migrated.place(2)==0);
        assert(migrated.shelter(0).occupants==3 && !migrated.historicalRooms);
    }
    saved.people[2].pos=saved.people[0].project.entry(saved.people[0].sleepSite(2));
    assert(saved.covered(2));
    saved.leaveBed(1);
    assert(saved.spareBed(0) && saved.place(2)==0);
    assert(saved.executeOffer(0,3,"invite") && saved.place(3)==0 && !saved.spareBed(0));
    Storm unsafe(731,false,4,Marsh);
    unsafe.people=saved.people;
    auto& host=unsafe.people[0];
    host.site={-Construction::Extension::offset*host.project.extension.side,4};
    host.project.orientation=0;
    unsafe.intensity=1;
    unsafe.stormNow();
    assert(unsafe.flooded(host.project.bay(host.site)) && !unsafe.flooded(host.site));
    assert(unsafe.place(2)<0 && unsafe.place(3)==0 && !unsafe.spareBed(0));
    // Standing water in the bay must not rot the dry room's foundation.
    unsafe.time=30;
    auto dryRoom=unsafe;
    dryRoom.people[0].project.defects-=host.project.extension.defects;
    dryRoom.people[0].project.extension={};
    dryRoom.inspectStructure(0);
    unsafe.inspectStructure(0);
    assert(host.project.condition==dryRoom.people[0].project.condition);
    assert(host.project.extension.moisture>host.project.moisture);
    saved.people[0].project.condition=.65;
    assert(saved.shelter(0).capacity==2 && saved.place(2)<0 && saved.place(3)==0);
    saved.people[0].project.condition=.2;
    assert(!saved.shelter(0).capacity && saved.place(2)<0);
    saved.retireSite(0,true);
    assert(saved.people[2].bed<0 && saved.people[3].bed<0);
    auto malformed=s;
    malformed.people[0].project.extension.wood=5;
    assert(!saved.restore(malformed.snapshot()));
}
static void legacy(){
    Storm old(731,false,1,Forest,false,1); // schema 17 only had generators 0 and 1
    old.settle();
    auto& p=old.people[0];
    p.work=74;p.wood=6;p.task=Build;
    Record out;
    out.data<<"Genisis 2 17 0 0 ";
    old.archive(out,17);
    Storm loaded;
    assert(loaded.restore(out.data.str()+" EndOfCamp"));
    assert(loaded.snapshot()==old.snapshot() && loaded.people[0].work==74);
}
static void recoverTogether(){
    auto s=cleared();
    auto& p=s.people[0];
    auto& q=s.people[1];
    Point lot{8,8};
    assert(s.claim(0,s.survey(0,false,&lot)));
    p.strength=80;q.strength=70;
    Point cache{10,0};
    s.trees[0].pos={36,40};
    int id=int(s.trees.size());
    s.trees.push_back({cache,3,-1});
    s.indexStand(id);
    p.discovered.push_back(id);
    p.discoveredMask.push_back(true);
    q.discoveredMask.push_back(false);
    assert(s.reserveDelivery(0,id));
    s.startHaul(0,1,false);
    p.pos={10,-.82};q.pos={10,.82};
    for(int t=0;t<12 && p.task==Lift;t++){
        s.step();
        assert(p.pos.distance(q.pos)>=Storm::spacing);
    }
    if(p.task!=Carry || q.task!=Carry || p.load!=3 || s.trees[id].stock!=0){
        std::cerr<<"Both carriers waiting for one drop, load="<<p.load<<" stock="<<s.trees[id].stock<<"\n";
        std::exit(1);
    }
}

static void blockedEntrance(){
    auto s=cleared(1);
    Point lot{8,8};
    auto pick=s.survey(0,false,&lot);
    assert(pick.project.claimed());
    s.trees.push_back({lot,3,-1});
    s.indexStand(int(s.trees.size())-1);
    const bool buried=s.fits(0,lot,pick.project);
    assert(!buried);
    s=cleared(1,731); // Retain the recorded navigation seed for the pinch.
    auto& p=s.people[0];
    p.project.design=Construction::Byre;
    p.site={-3.47,11.3566};
    p.pos={-1.20612,10.8084};
    s.trees[0].pos={-1,10};
    const auto start=p.pos;
    for(int tick=0;tick<20;tick++){
        auto previous=p.pos;
        bool arrived=s.navigate(p,{-16,4},1.);
        assert(Storm::misses(previous,p.pos,p.site,Storm::houseRadius));
        assert(Storm::misses(previous,p.pos,s.trees[0].pos,Storm::trunk));
        if(arrived) return;
    }
    std::cerr<<"Blocked between trunk and claimed lot, moved "<<p.pos.distance(start)<<" m\n";
    std::exit(1);
}

#include "Construction/RoomSiteTest.h"
#include "Construction/RoomLayoutTest.h"
int main(){
    roomSites();
    checkRoomLayout();
    restoration();
    sectionWeather();
    sleepingPlaces();
    extension();
    offlineExtension();
    extensionWear();
    blockedEntrance();
    recoverTogether();
    teamwork();
    legacy();
    reservations();
    integrity();
    for(bool skilled:{false,true}){
        auto study=cleared(1);
        auto& p=study.people.front();
        p.project.design=Construction::Byre;p.wood=6;p.task=Build;p.site={8,8};
        p.pos=p.project.entry(p.site);
        p.strength=p.dexterity=p.skill=p.stamina=skilled?32:12;
        p.tool=skilled;p.project.practice=skilled?14:0;
        p.skills[Timber]=p.skills[Rope]=p.skills[Masonry]=skilled;
        int elapsed=0;
        while(p.work<180 && ++elapsed<500) study.advanceBuild(0);
        std::cout<<(skilled?"Trained":"Novice")<<" direct work "<<elapsed<<" s, defects "<<p.project.defects<<"\n";
        assert(p.work==180 && (skilled?elapsed<150:elapsed>150));
    }
    Storm world(473,false,8);
    world.settle();
    for(auto& p:world.people) if(!p.seen && p.site.distance({})>0){
        std::cerr<<"FAIL: preassigned lot before first observation or choice\n";
        return 1;
    }
    bool staged=false,reloaded=false;
    Storm twin;
    assert(twin.restore(world.snapshot()));
    for(int tick=0;tick<3000;++tick){
        world.step();twin.step();
        if(tick%100==0) assert(world.snapshot()==twin.snapshot());
        for(auto& p:world.people) if(!reloaded && p.work>34 && p.work<52 && p.task==Build){
            auto middle=world.snapshot();
            assert(twin.restore(middle) && twin.snapshot()==middle);
            reloaded=true;
        }
        for(auto& p:world.people) staged|=p.work>0 && p.wood>0 && p.wood<6;
    }
    assert(staged && world.roofs()>0);
    assert(reloaded && world.snapshot()==twin.snapshot());
    std::set<int> types;
    for(auto& p:world.people) if(p.project.claimed()){
        types.insert(p.project.design);
        for(auto& q:world.people) if(q.project.claimed() && p.id!=q.id)
            assert(p.site.distance(q.site)>Storm::houseRadius*2);
    }
    assert(types.size()>1);
    std::cout<<"Construction PASS: claims, carriage, phases, reload, wear and repairs. Roofs "<<world.roofs()<<"\n";
}
