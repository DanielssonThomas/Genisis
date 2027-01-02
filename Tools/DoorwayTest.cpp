#include "Construction/Doorway.h"
#include "../Source/Genisis/Storage/Replay.h"
#include "../Source/Genisis/Interiors/Room.h"
#include <cassert>
using namespace Clearing;

static void sample(Storm& world,int item,bool spacious){
    assert(DoorTrial::opening(world,item,spacious));
    assert(world.doorPlatform(0)==(item==PivotDoor && spacious));
    auto& host=world.people[0];
    const auto standing=host.project.entry(host.site);
    assert(!world.insideDoor(0) && !FHomeRoom::sleeping(world,0));
    const auto old=world.snapshot(Storm::RoomSchema);
    Storm migrated;
    assert(migrated.restore(old) && migrated.snapshot(Storm::RoomSchema)==old);
    assert(migrated.doorway(0).phase==Storm::Doorway::Idle);
    for(bool leaving:{false,true}){
        if(leaving){
            host.task=Walk;
            world.destination[0]=host.project.local(host.site,6.);
        }
        Replay tape;
        tape.begin(L"Intermediate/Passage.txt",world);
        Storm loaded;
        for(int tick=0;tick<6;++tick){
            auto fatigue=host.tired;
            tape.step(world);
            world.step();
            if(!leaving) assert((host.tired<fatigue)==(tick>=4));
            if(tick>0){
                loaded.step();
                assert(loaded.snapshot()==world.snapshot());
            }
            const auto leaf=world.doorway(0);
            assert(leaf.item==item && leaf.actor==0 && leaf.leaving==leaving);
            assert(leaf.phase==(tick<2?Storm::Doorway::Opening:tick<4?Storm::Doorway::Crossing:Storm::Doorway::Closing));
            assert(leaf.level==std::min({tick,6-tick,2}));
            assert(leaf.step==std::clamp(tick-2,0,2));
            assert(world.threshold(0)==0 && !FHomeRoom::sleeping(world,0));
            assert(world.insideDoor(0)==(leaving?(tick<4):(tick>=4)));
            assert(host.pos.distance(standing)<.01);
            if((leaving?tick==5:tick==1) && item==PivotDoor){
                const auto outside=world.doorPosition(0);
                assert(!world.inDoorSweep(0,outside));
                const auto stance=spacious?host.project.local(host.site,2.25,1.12):host.project.local(host.site,3.71);
                assert(outside.distance(stance)<.001);
            }
            if(tick==3) assert(world.doorPosition(0).distance(host.project.local(host.site,spacious?1.85:1.2))<.001);
            // An exit still belongs to the inside group at the sill
            // (tick three), but the actor has already left the grip.
            if((leaving && tick<=2) || (!leaving && tick>=4)){
                const auto stop=world.doorPosition(0);
                const auto expected=item==PivotDoor?host.project.local(host.site,spacious?1.41:.79,spacious?.25:.17):
                    host.project.local(host.site,spacious?1.34:.69,spacious?.30:.20);
                assert(stop.distance(expected)<.001);
                assert(!world.inDoorSweep(0,stop));
            }
            auto before=world.snapshot();
            assert(world.snapshot(Storm::RoomSchema).empty());
            assert(loaded.restore(before) && loaded.snapshot()==before);
            loaded.controlled.fill(true);
            assert(world.snapshot()==before);
        }
        tape.step(world);
        world.step();
        loaded.step();
        assert(world.snapshot()==loaded.snapshot());
        assert(world.doorway(0).phase==Storm::Doorway::Idle);
        assert(world.threshold(0)==-1 && world.insideDoor(0)!=leaving);
        assert(bool(FHomeRoom::sleeping(world,0))!=leaving);
        assert(tape.finish(world));
        Storm played;
        std::ifstream input("Intermediate/Passage.txt");
        assert(Replay::play(input,played) && played.snapshot()==world.snapshot());
        if(!leaving) assert(host.tired<.65);
    }
    puts("Doorway both approaches and mid-turn replay passed");
}

static void hazards(){
    Storm world;
    assert(DoorTrial::opening(world,PivotDoor));
    auto& host=world.people[0];
    auto& witness=world.people[1];
    const auto lot=host.project;
    witness.pos=lot.local(host.site,3.2,-.55);  // inside the arc, off the sill
    witness.task=Think;
    world.step();
    assert(world.doorway(0).blocked && world.doorway(0).level==0 && !world.insideDoor(0));
    witness.pos=lot.local(host.site,4.,1.);
    world.step();
    assert(world.doorway(0).actor==0);
    world.step();
    host.task=Walk;
    world.destination[0]=lot.local(host.site,4.7);
    world.step();
    assert(!world.insideDoor(0));
    assert(world.doorway(0).phase==Storm::Doorway::Closing);
    world.step();
    assert(world.threshold(0)<0 && !world.insideDoor(0));
    puts("Doorway swing clearance and cancellation passed");

    assert(DoorTrial::opening(world,PivotDoor));
    for(int tick=0;tick<5;++tick) world.step();
    auto& blocked=world.people[1];
    blocked.task=Think;
    blocked.pos=lot.local(world.people[0].site,2.8,-.4);
    for(int tick=0;tick<4;++tick){
        world.step();
        assert(world.doorway(0).blocked && world.doorway(0).level==2);
    }
    blocked.pos=lot.local(world.people[0].site,4.2,-1.);
    world.step();
    assert(world.doorway(0).level==1);
    world.step();
    assert(world.insideDoor(0) && world.doorway(0).level==0);
    puts("Closing obstruction cleared without sweeping the blocker");

    Storm injured=world;
    injured.people[0].task=Walk;
    injured.step();
    injured.people[0].collapse=2;
    injured.people[0].task=Rest;
    injured.people[0].injury=14;
    injured.step();
    assert(injured.threshold(0)==0 && injured.people[0].collapse==1);
    assert(injured.doorway(0).blocked && injured.doorway(0).level==0);
    for(int tick=0;tick<10;++tick) injured.step();
    assert(injured.threshold(0)<0 && !injured.insideDoor(0) && !injured.people[0].collapse);
    auto& owner=world.people[0];
    owner.project.condition=.1;
    auto bill=owner.project.fitted;
    auto before=owner.pos.distance(owner.site);
    world.step();
    assert(world.doorway(0).damaged && world.doorway(0).level==2);
    assert(!world.insideDoor(0) && owner.task!=Sleep && owner.pos.distance(owner.site)>before);
    assert(owner.project.fitted==bill && owner.furniture[PivotDoor] && owner.project.condition<=.1);
    puts("Emergency exit and injured operator passed");
}
static void opposing(){
    Storm world;
    assert(DoorTrial::opening(world,WovenFlap));
    auto& host=world.people[0];
    auto& guest=world.people[1];
    host.guest=1;guest.bed=0;
    for(int t=0;t<=6;++t) world.step();
    assert(world.insideDoor(0));
    guest.pos=host.project.local(host.site,3.8,1.);
    guest.task=Sleep;
    guest.tired=.7;
    guest.thirst=guest.hunger=0;
    assert(world.place(1)==0);
    host.task=Walk;
    world.destination[0]=host.project.local(host.site,6.,-1.);
    bool leaving=false,arriving=false;
    for(int t=0;t<27 && !world.insideDoor(1);++t){
        world.step();
        auto leaf=world.doorway(0);
        if(leaf.actor==0) leaving=true;
        if(leaf.actor==1){assert(leaving && world.threshold(0)<0);arriving=true;}
        assert(world.threshold(0)<0 || world.threshold(1)<0);
        assert(world.threshold(1)>=0 || world.insideDoor(0) || host.pos.distance(guest.pos)>=Storm::spacing);
    }
    assert(arriving && world.insideDoor(1) && !world.insideDoor(0));
    puts("Opposite approaches yielded and passed");
}

static void malformedAndRemoved(){
    Storm world;
    assert(DoorTrial::opening(world,PivotDoor));
    world.step();
    world.step();
    auto before=world.snapshot();
    assert(world.threshold(0)==0);
    for(int defect=0;defect<9;++defect){
        Storm bad=world;
        auto& move=bad.passages.front();
        switch(defect){
        case 0:move.actor=bad.size();break;
        case 1:move.owner=-1;break;
        case 2:move.beat=Storm::Doorway::total+1;break;
        case 3:bad.people[0].pos={-4.,-4.};break;
        case 4:move.beat=Storm::Doorway::total;move.leaving=true;break;
        case 5:bad.passages.push_back(Storm::Passage(move));break;
        case 6:bad.people[0].furniture.reset(PivotDoor);break;
        case 7:bad.doorDecks.push_back(bad.size());break;
        case 8:bad.doorDecks.push_back(1);break;
        }
        const auto invalid=bad.snapshot();
        assert(!invalid.empty() && !world.restore(invalid) && world.snapshot()==before);
    }
    auto departed=world;
    assert(departed.leave(0) && departed.threshold(0)<0);
    auto salvaged=world;
    salvaged.retireSite(0,false);
    assert(!salvaged.doorPlatform(0));
    assert(salvaged.threshold(0)<0 && !Storm::hasEntrance(salvaged.people[0]));
    assert(salvaged.doorway(0).item<0);
    salvaged.step();
    assert(!Storm::hasEntrance(salvaged.people[0]));
    puts("Invalid ownership, departure and teardown passed");
}

static void pairedAlarm(){
    Storm world;
    assert(DoorTrial::opening(world,PivotDoor));
    world.start=world.time+180;
    auto& owner=world.people[0];
    auto& guest=world.people[1];
    owner.guest=1;guest.bed=0;
    for(int t=0;t<=6;++t) world.step();
    assert(world.insideDoor(0) && !world.insideDoor(1));
    guest.pos=owner.project.entry(owner.site);
    guest.task=Sleep;
    guest.tired=.65;
    guest.thirst=guest.hunger=0;
    for(int t=0;t<4;++t) world.step();
    assert(world.threshold(1)==0 && world.doorway(0).step==1);
    // Trigger the ordinary hazard on a paid stick while the guest is at
    // the sill and the owner is in bed. Both need the existing escape ring.
    owner.furniture.set(Hearth);
    owner.furniture.set(Rack);
    owner.rack.sticks=2;
    owner.rack.packWood.add(Oak,2);
    owner.project.walls.condition=.55;
    owner.project.walls.moisture=0;
    world.igniteRack(0,Storm::Blaze::Cooking);
    assert(owner.project.fire.active() && owner.rack.sticks==1);
    assert(world.doorway(0).level==2);
    const auto lot=owner.project;
    const auto before=owner.pos.distance(owner.site);
    world.step();
    assert(world.passages.empty() && owner.project.fire.active());
    for(auto& actor:world.people){
        assert(actor.reason.starts_with("Evacuating "));
        assert(actor.pos.distance(owner.site)>before);
        assert(actor.pos.distance(lot.entry(owner.site))<=1.2+.001);
    }
    assert(owner.rack.sticks==1 && owner.project.walls.condition<.55);
    puts("A fire released the operator and the second sleeper in one turn");
}

static void traffic(){
    Storm world;
    assert(DoorTrial::opening(world,PivotDoor));
    world.step();
    auto& visitor=world.people[1];
    auto& owner=world.people[0];
    auto& a=owner.project;
    const auto edge=a.local(owner.site,3.8,-.4);
    visitor.pos=edge;
    auto landing=a.local(owner.site,2.77,-.56);
    assert(!world.doorReserved(0,edge,landing));
    assert(world.doorReserved(1,edge,landing));
    assert(world.doorReserved(1,edge,a.local(owner.site,1.9,-.6)));
    // A bump cannot waive a reserved landing. A resident already inside
    // can still step away from the swing.
    world.crowds[1].pass=5;
    world.tickStart[1]=edge;
    assert(!world.navigate(visitor,landing,1.1));
    assert(!world.inDoorSweep(0,visitor.pos));
    assert(!world.doorReserved(1,landing,edge));
    for(int tick=0;tick<6;++tick) world.step();
    assert(!world.doorReserved(1,edge,landing));
    puts("Crowd recovery respected the moving entrance");
}
static void historical(){
    Storm source;
    assert(DoorTrial::opening(source,PivotDoor));
    auto previous=source.snapshot(Storm::RoomSchema);
    std::stringstream tape;
    tape<<std::setprecision(17)<<"ClearingReplay 8 "<<std::quoted(previous)<<'\n';
    auto mark=[&](char verb){
        tape<<verb<<' '<<source.time<<' '<<source.start<<' '<<source.end<<' '<<int(source.weather)
            <<' '<<source.intensity<<' '<<source.phaseIndex<<' '<<Replay::mask(source.controlled)<<' ';
    };
    mark('S');
    tape<<Replay::mask(source.waiting)<<' '<<Replay::mask(source.fallback)<<" 0\n";
    source.replayInventory(Storm::RoomSchema);
    source.step();
    assert(source.people[0].tired<.65 && source.passages.empty());
    mark('E');
    tape<<std::quoted(source.snapshot(Storm::RoomSchema));
    Storm migrated;
    assert(Replay::play(tape,migrated) && !migrated.historicalDoors);
    assert(migrated.snapshot(Storm::RoomSchema)==source.snapshot(Storm::RoomSchema));
    Storm oldSleeper;
    assert(oldSleeper.restore(source.snapshot(Storm::RoomSchema)));
    assert(oldSleeper.insideDoor(0) && FHomeRoom::sleeping(oldSleeper,0));
    puts("Schema 78 recorded trip and ordinary sleeper migration passed");
}

static void workingHands(){
    Storm world;
    assert(DoorTrial::opening(world,PivotDoor));
    auto& host=world.people[0];
    auto& neighbour=world.people[1];
    neighbour.task=Think;
    neighbour.pos=host.project.local(host.site,3.8,1.);
    for(auto& actor:world.people){
        actor.consent=true;
        actor.social=1;
        actor.hunger=actor.thirst=actor.cold=0;
    }
    for(int tick=0;tick<=6;++tick) world.step();
    assert(world.insideDoor(0) && world.threshold(0)<0);
    host.task=Think;
    world.step();
    assert(world.threshold(0)==0 && world.doorway(0).leaving);
    // Both would otherwise be eligible on the ordinary 37-second check.
    // Keep the receiver controlled and exercise the offline offer too.
    world.time=37;
    world.controlled[1]=false;
    assert(host.task==Think && neighbour.task==Think);
    assert(!world.canChat(0,1) && !world.canChat(1,0));
    assert(!world.chanceEncounter() && !world.talking());
    world.controlled[1]=true;
    for(int tick=0;tick<6;++tick) world.step();
    assert(world.threshold(0)<0 && !world.insideDoor(0));
    world.time=74;
    world.controlled[1]=false;
    assert(world.canChat(0,1) && world.canChat(1,0));
    assert(world.chanceEncounter() && world.talking());
}

static void reservedExit(){
    Storm world;
    assert(DoorTrial::opening(world,PivotDoor));
    for(int tick=0;tick<=6;++tick) world.step();
    assert(world.insideDoor(0) && world.threshold(0)<0);
    auto& host=world.people[0];
    auto marker=host.pos;
    host.task=Walk;
    auto goal=host.project.local(host.site,7.);
    assert(!world.navigate(host,goal,1.1) && host.pos.distance(marker)<.001);
    Storm resumed;
    assert(resumed.restore(world.snapshot()));
}
static void platform(){
    Storm world;
    assert(DoorTrial::opening(world,-1));
    auto& host=world.people[0];
    host.task=Think;
    auto options=world.options(0);
    auto& neighbour=world.people[1];
    neighbour.site=Construction::DoorDeck::center(host.site,host.project);
    neighbour.project.design=Construction::Lodge;
    const auto stock=host.packWood;
    assert(!world.commit(0,{"make-door",PivotDoor},options));
    assert(host.sticks==2 && host.fibre==1 && host.packWood.count[Willow]==stock.count[Willow]);
    assert(!world.entranceReady(0,PivotDoor) && world.entranceReady(0,WovenFlap));
    neighbour.project={};
    assert(world.commit(0,{"make-door",PivotDoor},world.options(0)));
    for(int tick=0;tick<19;++tick) world.advanceJob(0);
    assert(host.job.remaining==1);
    neighbour.project.design=Construction::Lodge;
    world.advanceJob(0);
    assert(!host.furniture[PivotDoor] && host.sticks==2 && host.fibre==1 && host.packWood.count[Willow]==2);
    for(int item:{WovenFlap,PivotDoor}){
        assert(DoorTrial::opening(world,item));
        Storm restored,legacy;
        const auto save=world.snapshot();
        assert(restored.restore(save) && restored.snapshot()==save);
        assert(world.doorPlatform(0)==(item==PivotDoor));
        assert(restored.doorPlatform(0)==world.doorPlatform(0));
        restored.people[1].pos=Construction::DoorDeck::center(restored.people[0].site,restored.people[0].project);
        assert(restored.doorPlatform(0)==world.doorPlatform(0));
        // An existing sleeper migrates already inside (covered below).
        // Begin this check outside with a normal request on the older kit.
        world.people[0].task=Think;
        assert(legacy.restore(world.snapshot(Storm::FamilySpaceSchema)));
        assert(!legacy.doorPlatform(0));
        assert(legacy.people[0].furniture[item] && legacy.people[0].project.spacious);
        if(item==PivotDoor){
            assert(legacy.commit(0,{"sleep",1},legacy.options(0)));
            // Earlier paid doors keep their bill and can be worked on a
            // narrow site from beyond the swing in either direction.
            const auto& owner=legacy.people[0];
            const auto stop=owner.project.local(owner.site,3.71);
            assert(!legacy.inDoorSweep(0,stop));
            for(bool leaving:{false,true}){
                if(leaving) legacy.people[0].task=Think;
                legacy.step();
                assert(legacy.threshold(0)==0);
                for(int beat=1;beat<=6;++beat){
                    if(beat==(leaving?5:1)) assert(legacy.doorPosition(0).distance(stop)<.001);
                    legacy.step();
                }
                assert(legacy.insideDoor(0)!=leaving && legacy.threshold(0)<0);
            }
        }
    }
}
int main(){
    workingHands();
    reservedExit();
    platform();
    Storm world;
    assert(DoorTrial::opening(world,-1));
    world.step();
    assert(world.people[0].tired<.65);
    auto& host=world.people[0];
    auto& guest=world.people[1];
    host.task=Think;
    guest.task=Sleep;
    host.guest=1;guest.bed=0;
    guest.pos=host.project.entry(host.site);
    assert(FHomeRoom::sleeping(world,1));
    assert(world.upgrade(0,PivotDoor));
    for(int tick=0;tick<20;++tick) world.advanceJob(0);
    assert(world.insideDoor(1) && FHomeRoom::sleeping(world,1));
    assert(host.furniture[PivotDoor] && world.doorway(0).phase==Storm::Doorway::Idle);
    for(int item:{WovenFlap,PivotDoor}){
        assert(DoorTrial::opening(world,item));
        Storm loaded;
        assert(loaded.restore(world.snapshot()));
        world.step();
        // The unlatched leaf has yet to clear the entrance.
        assert(world.people[0].tired>=.65);
        for(bool spacious:{true,false}) sample(world,item,spacious);
    }
    hazards();
    traffic();
    pairedAlarm();
    opposing();
    malformedAndRemoved();
    historical();
}
