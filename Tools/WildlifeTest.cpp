#include "../Source/Genisis/Storm.h"
#include "../Source/Genisis/Lakeside/Scenario.h"
#include <cassert>
#include <iostream>
using namespace Clearing;

static std::string huntAndEat(int delay){
    Storm camp(731,false,1);
    camp.settle();
    auto& scout=camp.people.front();
    scout.pos={100,0};
    scout.task=Walk;
    scout.reason="Searching for wood";
    scout.hunger=.55;
    scout.thirst=scout.tired=0;
    scout.skills[Defence]=true;
    camp.controlled[0]=true;
    camp.facing[0]=0;
    camp.beasts.clear();
    camp.observe(scout);
    camp.stimulusUntil[0]=0;
    camp.beasts={{Point{101.5,0},Storm::Bear}};
    camp.observe(scout);
    assert(camp.reconsider(0) && camp.viewData(0).find("Bear")!=std::string::npos);
    assert(camp.commit(0,{"stop",0},camp.options(0)) && scout.task==Eat);
    camp.step();
    assert(camp.tactical() && camp.turnActor()==0 && !scout.provisions);
    int frozen=camp.time;
    int rounds=0;
    while(camp.tactical() && rounds<4){
        auto request=camp.options(0);
        for(int tick=0;tick<delay;++tick) camp.step();
        assert(camp.time==frozen && camp.commit(0,{"strike",0},request));
        if(++rounds==1){
            auto save=camp.snapshot();
            assert(camp.restore(save) && camp.turnActor()==-1);
            camp.controlled[0]=true;
        }
        camp.step();
    }
    assert(rounds>=2 && !camp.tactical() && camp.time==frozen);
    assert(camp.people[0].provisions==1 && camp.beasts.front().awayUntil>camp.time);
    camp.controlled[0]=false;
    camp.step();
    assert(!camp.people[0].provisions && camp.people[0].hunger==0);
    for(int tick=0;tick<60;++tick) camp.step();
    assert(!camp.tactical() && camp.time==frozen+61 && camp.encounterAt==frozen);
    return camp.snapshot();
}

static void shore(){
    Storm previous(731,false,2,Forest,false,0); // Schema 15 predates seeded catchments.
    previous.settle();
    Record archive;
    archive.data<<"Genisis 2 15 0 0 ";
    previous.archive(archive,15);
    Storm migrated;
    assert(migrated.restore(archive.data.str()+" EndOfCamp"));
    assert(migrated.bankStone==-1 && migrated.snapshot()==previous.snapshot());
    Storm world=Lakeside::opening();
    Storm loaded;
    assert(loaded.restore(world.snapshot()));
    for(int j=0;j<12;++j){world.step();loaded.step();}
    assert(world.snapshot()==loaded.snapshot());
    assert(world.workPlan[0]==2 && world.workPlan[1]==1);
    assert(world.beasts[0].pos.distance({-12.54,3.97})>4);
    auto& p=world.people[0];
    world.cancelJob(0);
    p.pos=world.resources[Storm::StoneNode];
    p.known.set(Storm::StoneNode);
    p.tool=false; p.skills.reset(StoneAxe);
    p.load=p.sticks=p.stone=p.fibre=0;
    for(int j=0;j<Storm::Loose;++j){
        assert(world.study(0,Storm::StoneNode,-1) && world.live(0));
        assert(p.stone==j+1);
    }
    assert(world.needsPick() && !world.study(0,Storm::StoneNode,-1));
    p.tool=true;
    for(int j=0;j<Storm::Shelves*Storm::ShelfUnits;++j){
        p.stone=0;
        assert(world.study(0,Storm::StoneNode,-1) && world.live(0) && p.stone==1);
        assert(loaded.restore(world.snapshot()) && loaded.bankStone==world.bankStone);
    }
    assert(!world.study(0,Storm::StoneNode,-1));
    world.bankStone=-2;
    assert(!loaded.restore(world.snapshot()));
}

int main(){
    shore();
    assert(huntAndEat(0)==huntAndEat(30));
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
    Storm invalid=world;
    invalid.adversary=int(invalid.beasts.size());
    assert(!loaded.restore(invalid.snapshot()));
    Record old;
    old.data<<"Genisis 2 13 0 0 ";
    world.archive(old,13);
    Storm migrated;
    assert(migrated.restore(old.data.str()+" EndOfCamp") && migrated.turnActor()==0);
    assert(loaded.explored==world.explored && loaded.beasts.front().opponent==0);
    loaded.people[0].injury=0;
    loaded.people[0].hunger=loaded.people[0].thirst=loaded.people[0].tired=0;
    loaded.people[0].skills[Defence]=false;
    loaded.controlled[0]=true;
    int frozen=loaded.time;
    auto first=loaded.options(0);
    auto frozenSave=loaded.snapshot();
    for(int tick=0;tick<30;++tick) loaded.step();
    assert(loaded.snapshot()==frozenSave && !loaded.boundary(1) && loaded.menu(1).empty());
    assert(!loaded.commit(0,{"drink",0},first));
    assert(loaded.commit(0,{"strike",0},first));
    Storm resumed;
    assert(resumed.restore(loaded.snapshot()) && resumed.turnActor()==-1);
    resumed.step();
    assert(resumed.time==frozen && resumed.turnRound==2 && !resumed.commit(0,{"strike",0},first));
    resumed.fallback[0]=true;
    resumed.controlled[0]=true;
    for(int tick=0;tick<8 && resumed.tactical();++tick) resumed.step();
    assert(!resumed.tactical() && resumed.time==frozen);
    loaded=resumed;
    loaded.controlled[0]=false;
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

    loaded.step();
    assert(loaded.time>frozen);
    world.step();
    while(world.tactical()) world.step();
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
    Storm conflict(731,false,3);
    conflict.settle();
    conflict.turns=0;
    conflict.beasts.clear();
    conflict.people[1].pos=conflict.people[0].pos;
    conflict.people[0].ties[1].anger=.5;
    conflict.wildlifeStep();
    assert(conflict.rival==0 && conflict.turnActor()==1 && !conflict.boundary(2));
    assert(conflict.commit(1,{"calm",0},conflict.options(1)));
    assert(conflict.commit(0,{"strike",0},conflict.options(0)));
    conflict.step();
    assert(!conflict.tactical() && !conflict.wound[1] && conflict.people[0].ties[1].anger<.45);
    conflict.beasts={{conflict.people[0].pos,Storm::Boar}};
    conflict.people[2].pos={100,0};
    conflict.wildlifeStep();
    assert(conflict.helper==1 && conflict.tactical());
    conflict.step();
    assert(conflict.turnActor()==1);
    assert(conflict.commit(1,{"cover",0},conflict.options(1)));
    while(conflict.tactical()) conflict.step();
    assert(!conflict.wound[0]);
    conflict.beasts={{Point{100,10},Storm::Hare}};
    auto& animal=conflict.beasts.front();
    conflict.wildlifeStep();
    assert(animal.pos.distance({100,10})>0 && animal.hunger>0 && animal.thirst>0);
    animal.fatigue=.95;
    conflict.wildlifeStep();
    assert(animal.activity=="Resting" && animal.fatigue<.95);
    animal.fatigue=0;
    animal.thirst=.9;
    conflict.wildlifeStep();
    assert(animal.activity=="Seeking water");
    animal.thirst=0;
    animal.hunger=.7;
    conflict.wildlifeStep();
    assert(animal.activity=="Foraging" || animal.activity=="Grazing");
    animal.pos={100,conflict.channel(100)+4.05};
    animal.thirst=.8;
    conflict.wildlifeStep();
    assert(animal.activity=="Drinking" && animal.thirst==0 && conflict.dryTreeSite(animal.pos));
    conflict.beasts={{Point{100,10},Storm::Hare},{Point{101,10},Storm::Bear}};
    conflict.wildlifeStep();
    assert(conflict.beasts[0].activity=="Fleeing" && conflict.beasts[0].pos.x<100);
    std::cout<<"Exploration, flight, combat, recovery, trapping and herd food passed\n";
}
