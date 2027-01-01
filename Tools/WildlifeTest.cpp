#include "../Source/Genisis/Storm.h"
#include "../Source/Genisis/Lakeside/Scenario.h"
#include "../Source/Genisis/Storage/Replay.h"
#include "../Source/Genisis/Decision/Scheduling.h"
#include "../Source/Genisis/Environment/HuntingReview.h"
#include "../Source/Genisis/Environment/KeeperReview.h"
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
    Storm isolated=camp;
    for(int tick=0;tick<300;++tick){++isolated.time;isolated.wildlifeStep();}
    assert(isolated.time>frozen+300 && isolated.people[0].provisions==0);
    for(const auto& animal:isolated.beasts) assert(animal.awayUntil>isolated.time);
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

// Record ordinary offline steps and verify two independent readers, including
// private perception, keeper ownership, lineage and every area balance.
static void replaySteps(Storm& s,int steps,int schema=Storm::CurrentSchema,const std::string& tactic={}){
    // The writer must use the same site rules as the historical reader.
    s.replayInventory(schema);
    std::stringstream tape;
    tape<<std::setprecision(17)<<"ClearingReplay 8 "<<std::quoted(s.snapshot(schema))<<"\n";
    auto frame=[&](char verb){
        tape<<verb<<" "<<s.time<<" "<<s.start<<" "<<s.end<<" "<<int(s.weather)
            <<" "<<s.intensity<<" "<<s.phaseIndex<<" "<<Replay::mask(s.controlled)<<" ";
    };
    if(!tactic.empty()){
        frame('C');
        tape<<"0 "<<std::quoted(tactic)<<" 0 "<<std::quoted(tactic)<<" \"\" 0 0 0 \"\" \"\"\n";
        s.observe(s.people[0]);
        assert(s.commit(0,{tactic,0},s.options(0)));
        s.recordReflection(0,tactic,"");
        s.decision(0,"Local",tactic);
    }
    for(int tick=0;tick<steps;++tick){
        frame('S');
        tape<<Replay::mask(s.waiting)<<" "<<Replay::mask(s.fallback)<<" 0\n";
        s.step();
    }
    frame('E');
    tape<<std::quoted(s.snapshot(schema));
    for(int pass=0;pass<2;++pass){
        Storm replayed;
        std::istringstream input(tape.str());
        assert(Replay::play(input,replayed));
        if(tactic.empty()) assert(!replayed.historicalWildlife && !replayed.modelDecisions);
        else assert(!replayed.historicalWildlife && replayed.modelDecisions==1);
        assert(!replayed.historicalHunting && !replayed.historicalRooms);
        if(schema==Storm::CurrentSchema) assert(s.snapshot()==replayed.snapshot());
    }
}
static Point habitat(Storm& s,int kind,int first){
    for(int x=first;x<first+48;x+=2) for(int y=74;y<494;y+=2){
        Point q{double(x),double(y)};
        if(y%64>=5 && y%64<=59 && s.dryTreeSite(q) && s.nurseryCapacity(kind,q)>=2+Storm::niches[kind].litter) return q;
    }
    assert(false);
    return {};
}
static Storm family(int kind){
    Storm s(731,false,2);
    s.settle();
    s.turns=0;
    const auto& type=Storm::niches[kind];
    Point origin=habitat(s,kind,72);
    s.beasts={{origin,kind},{origin,kind},{s.people[0].pos,Storm::Hare}};
    s.seedWildlife();
    s.transferAnimal(s.beasts[2],0);
    assert(s.herd[0]==1 && s.validAnimalFamilies());
    s.time=59;
    replaySteps(s,1);
    if(kind==Storm::Boar){
        assert(!s.beasts[0].due);
        s.time=Storm::yearSeconds/2+59;
        replaySteps(s,1);
    }
    int due=s.time+type.gestation;
    assert(s.beasts[0].mate==2 && s.beasts[0].due==due);
    Point next=habitat(s,kind,136);
    for(int k:{0,1}) s.moveAnimal(s.beasts[k],next);
    auto& left=s.ranges.at(s.animalRange(kind,origin));
    assert(!left.wild() && left.departures==2);
    s.time=due-1;
    replaySteps(s,1);
    auto& area=s.ranges.at(s.animalRange(kind,next));
    assert(area.arrivals==2 && area.births==type.litter && area.wild()==type.litter+2);
    assert(s.beasts[2].id==3 && s.beasts[2].keeper==0 && s.herd[0]==1);
    for(int k=3;k<int(s.beasts.size());++k){
        auto& b=s.beasts[k];
        assert(b.id==k+1 && b.dam==1 && b.sire==2 && b.born==due && s.animalStage(b)==Storm::AnimalStage::Nursing);
    }
    replaySteps(s,6);
    assert(s.validAnimalFamilies() && s.beasts[3].pos.distance(s.beasts[0].pos)<4);
    return s;
}
static void throughLife(Storm s){
    const int kind=s.beasts[0].kind;
    const auto& type=Storm::niches[kind];
    auto& child=s.beasts[3];
    const int born=child.born;
    Storm scarce=s;
    scarce.time=born+59;
    scarce.beasts[0].hunger=.95;
    replaySteps(scarce,1);
    assert(scarce.beasts[3].loss==Storm::AnimalLoss::Scarcity && scarce.beasts[0].living());
    s.time=born+type.care;
    s.reviewWildlife();
    assert(child.living() && s.animalStage(child)==Storm::AnimalStage::Juvenile);
    s.time=born+type.maturity;
    s.reviewWildlife();
    assert(s.animalStage(child)==Storm::AnimalStage::Adult && child.dispersing);
    auto from=s.animalRange(kind,child.pos);
    replaySteps(s,120);
    assert(child.id==4 && s.animalRange(kind,child.pos)!=from);
    s.time=born+type.lifespan;
    s.reviewWildlife();
    assert(child.loss==Storm::AnimalLoss::Age && !s.herd[0] && s.validAnimalFamilies());
    Storm loaded;
    assert(loaded.restore(s.snapshot()) && loaded.snapshot()==s.snapshot());
    auto bad=s;
    bad.beasts[1].id=bad.beasts[0].id;
    assert(!loaded.restore(bad.snapshot()));
    bad=s;
    ++bad.ranges.begin()->second.births;
    assert(!loaded.restore(bad.snapshot()));
    bad=s;
    bad.beasts[3].dam=bad.beasts[3].id;
    assert(!loaded.restore(bad.snapshot()));
}
static void choose(Storm& s,int k,const std::string& action){
    s.people[0].skills.set(Defence);
    s.people[0].pos=s.beasts[k].pos;
    s.beginEncounter(0,k,-1);
    assert(s.turnActor()==0);
    if(s.accompanied(s.people[0],s.beasts[k]))
        assert(s.tacticalPrompt(0).find("Young are following")!=std::string::npos);
    for(int round=0;round<4 && s.tactical();++round){
        assert(s.commit(0,{action,0},s.options(0)));
        s.step();
    }
    assert(!s.tactical());
}
static void recovery(){
    Storm control(731,false,1);
    control.settle();
    control.turns=0;
    Point local=habitat(control,Storm::Boar,72),remote=habitat(control,Storm::Boar,200);
    control.beasts={{local,Storm::Boar},{local,Storm::Boar},{remote,Storm::Boar},{remote,Storm::Boar}};
    control.seedWildlife();
    auto key=control.animalRange(Storm::Boar,local);
    auto hunted=control;
    choose(hunted,0,"strike");
    choose(hunted,1,"strike");
    assert(!hunted.ranges.at(key).wild() && hunted.ranges.at(key).harvested==2);
    // Keep the two ranges apart through the first breeding season.
    const auto& type=Storm::niches[Storm::Boar];
    int start=Storm::yearSeconds/2+60;
    for(auto* world:{&control,&hunted}){
        for(int t=60;t<=start+type.gestation;t+=60){
            world->time=t;
            world->reviewWildlife();
            if(world==&hunted) assert(!world->ranges.at(key).wild());
        }
        assert(world->validAnimalFamilies());
    }
    assert(control.ranges.at(key).wild()==2+type.litter && hunted.ranges.at(key).wild()==0);
    assert(hunted.resourceChunk(key[1],key[2]).wildlife==0);
    for(int k:{2,3}) hunted.moveAnimal(hunted.beasts[k],local);
    assert(hunted.ranges.at(key).arrivals==2 && hunted.resourceChunk(key[1],key[2]).wildlife==2);
    hunted.time=start+Storm::yearSeconds;
    hunted.reviewWildlife();
    hunted.time+=type.gestation;
    hunted.reviewWildlife();
    auto& area=hunted.ranges.at(key);
    assert(area.births==type.litter && area.wild()==control.ranges.at(key).wild());
    assert(!hunted.animalById(1) && !hunted.animalById(2) && hunted.validAnimalFamilies());
    assert(hunted.restore(hunted.snapshot()));
}
static void restraint(Storm s){
    auto& mother=s.beasts[0];
    s.people[0].pos=mother.pos;
    s.facing[0]=0;
    for(int k=3;k<int(s.beasts.size());++k) s.moveAnimal(s.beasts[k],mother.pos);
    assert(s.viewData(0).find("young following")!=std::string::npos);
    assert(s.viewData(1).find("young following")==std::string::npos);
    auto taken=s;
    choose(s,0,"withdraw");
    choose(taken,0,"strike");
    assert(mother.living() && mother.id==1 && mother.activity=="Fleeing" && !s.people[0].provisions);
    assert(taken.people[0].provisions==1 && taken.beasts[0].loss==Storm::AnimalLoss::Harvest);
    assert(taken.people[1].ties[0].trust==s.people[1].ties[0].trust && taken.people[1].story==s.people[1].story);
    choose(taken,1,"strike");
    assert(taken.people[0].provisions==2);
    for(auto* world:{&s,&taken}){
        world->people[0].pos={};
        for(int tick=0;tick<360;++tick){++world->time;world->wildlifeStep();}
        assert(world->validAnimalFamilies());
    }
    assert(std::any_of(s.beasts.begin(),s.beasts.end(),[](auto& b){return b.dam==1 && b.living();}));
    for(auto& b:taken.beasts) if(b.dam) assert(b.loss==Storm::AnimalLoss::Orphaned);
    for(auto& [key,area]:taken.ranges) if(key[0]==Storm::Boar) assert(!area.wild());
    assert(taken.people[0].provisions==2);
}
static void legacyAway(){
    Storm s(731,false,1);
    s.settle();
    s.turns=0;
    s.beasts={{{100,0},Storm::Bear},{{102,0},Storm::Boar}};
    s.beasts[0].awayUntil=300;
    s.beasts[0].activity="Gone";
    s.beasts[1].activity="Fleeing";
    s.people[0].receiveStock(Inventory::serving(Inventory::FoodGroup::Unknown,600));
    Storm imported;
    assert(imported.restore(s.snapshot(62)));
    assert(imported.beasts[0].loss==Storm::AnimalLoss::Harvest && imported.beasts[1].living());
    imported.time=301;
    imported.wildlifeStep();
    assert(!imported.beasts[0].living() && imported.people[0].provisions==1);
    assert(imported.restore(imported.snapshot()) && imported.people[0].provisions==1);
    s.time=299;
    s.historicalWildlife=true;
    replaySteps(s,1,62);
    assert(!s.beasts[0].awayUntil);
}
static void followHunter(){
    auto camp=HuntingReview::opening();
    int start=camp.time;
    for(int tick=0;tick<5;++tick){
        camp.waiting[0]=camp.hunting();
        camp.step();
        assert(camp.hunting() && camp.turnActor()==0);
    }
    assert(camp.time==start+5 && camp.people[1].pos.x>100);
    camp.waiting[0]=false;
    camp.fallback[0]=true;
    camp.step();
    assert(camp.stance=="hunt" && camp.turnActor()==-1);
    camp.step();
    assert(!camp.tactical() && camp.people[0].provisions==3);
    std::cout<<"Followed encounter "<<camp.instinct<<" / scout x="<<camp.people[1].pos.x<<std::endl;
}
static Storm readyGame(int kind){
    auto s=HuntingReview::opening(kind);
    s.wildlifeStep();
    assert(s.hunting() && s.turnActor()==0 && s.encounterIntact());
    return s;
}
static void huntingReservation(){
    auto camp=readyGame(Storm::Hare);
    auto prompt=camp.options(0);
    auto actor=camp.people[0].pos;
    DecisionSchedule schedule;
    assert(schedule.admit(camp,0,false,false));
    camp.waiting[0]=true;
    assert(!schedule.admit(camp,0,true,false) && !schedule.admit(camp,1,false,false));
    camp.allowance.limit=1;
    assert(camp.accountRequest(0,true));
    assert(!camp.accountRequest(0,true));
    const auto charged=camp.allowance.on(camp.time,camp.campOf(0)).calls;
    assert(charged==1);
    int start=camp.time;
    for(int tick=0;tick<4;++tick) camp.step();
    assert(camp.time==start+4 && camp.people[1].pos.x>100 && actor.distance(camp.people[0].pos)==0);
    assert(schedule.turn.eligible(camp) && camp.people[0].huntCatches==2);
    assert(camp.allowance.on(camp.time,camp.campOf(0)).calls==charged);
    auto lost=camp;
    lost.moveAnimal(lost.beasts.front(),{153,0});
    assert(!schedule.turn.eligible(lost));
    lost.step();
    assert(!lost.tactical() && lost.people[0].sticks==1 && !lost.herd[0] && lost.beasts[0].living());
    auto changed=camp;
    ++changed.beasts[0].id;
    assert(!schedule.turn.eligible(changed));
    changed=camp;
    changed.transferAnimal(changed.beasts[0],1);
    assert(!schedule.turn.eligible(changed));
    changed.step();
    assert(!changed.tactical() && changed.beasts[0].keeper==1 && changed.herd[1]==1 && changed.people[0].sticks==1);
    changed=camp;
    changed.people[0].collapse=2;
    assert(!schedule.turn.eligible(changed));
    changed.interruptEncounter();
    assert(!changed.commit(0,{"hunt",0},prompt) && changed.people[0].sticks==1);
    Storm loaded=camp;
    assert(loaded.restore(camp.snapshot()));
    assert(!schedule.turn.eligible(loaded));
    loaded.step();
    assert(loaded.stance=="snare");
    loaded.step();
    assert(loaded.herd[0]==1 && !loaded.people[0].sticks && !loaded.people[0].fibre);
    camp.waiting[0]=false;
    assert(!camp.commit(0,{"award",0},camp.options(0)));
    auto poor=camp;
    poor.people[0].tool=false;
    poor.people[0].stone=0;
    assert(!poor.commit(0,{"hunt",0},poor.options(0)));
    auto invalid=camp;
    ++invalid.quarryId;
    assert(!loaded.restore(invalid.snapshot()));
    assert(camp.commit(0,{"snare",0},camp.options(0)));
    assert(!camp.commit(0,{"snare",0},prompt));
    replaySteps(camp,1);
    assert(camp.herd[0]==1 && camp.beasts[0].keeper==0 && camp.beasts[0].id==1 &&
           !camp.people[0].sticks && !camp.people[0].fibre && !camp.people[0].provisions &&
           !camp.people[0].hides && !camp.people[0].bones && camp.validAnimalFamilies());
    assert(loaded.restore(camp.snapshot()) && loaded.snapshot()==camp.snapshot());
}
static void fieldReturns(){
    for(int kind:{Storm::Hare,Storm::Deer}){
        auto camp=readyGame(kind);
        auto& p=camp.people[0];
        auto& b=camp.beasts[0];
        auto id=b.id;
        auto expected=gameProducts[kind];
        replaySteps(camp,1,Storm::CurrentSchema,"hunt");
        assert(!b.living() && b.id==id && p.hides==expected.hides && p.bones==expected.bones &&
               p.provisions==expected.servings && p.lots[0].game==kind && p.lots[0].harvested==camp.time &&
               p.lots[0].group==Inventory::FoodGroup::Meat && !camp.herd[0] && camp.validAnimalFamilies());
        auto split=p.takeStock(Inventory::Good::Food,1);
        assert(split.lots.front().game==kind);
        p.receiveStock(split);
        Storm loaded;
        assert(loaded.restore(camp.snapshot()) && loaded.snapshot()==camp.snapshot());
        assert(!loaded.commit(0,{"hunt",0},loaded.options(0)));
    }
}
static void compareHareRanges(){
    auto opening=HuntingReview::opening(Storm::Hare);
    const auto site=habitat(opening,Storm::Hare,72);
    opening.beasts.assign(2,Storm::Beast{site,Storm::Hare});
    auto source=habitat(opening,Storm::Hare,136);
    for(int k=0;k<2;++k) opening.beasts.push_back({source,Storm::Hare});
    opening.seedWildlife();
    auto key=opening.animalRange(Storm::Hare,site);
    auto restraint=opening,harvest=opening;
    for(auto* world:{&restraint,&harvest}){
        auto& p=world->people[0];
        p.pos=site;
        for(int k=0;k<2;++k){
            world->beginHunt(0,k);
            assert(world->commit(0,{world==&restraint?"withdraw":"hunt",0},world->options(0)));
            world->step();
            assert(!world->tactical() && world->validAnimalFamilies());
            if(world==&restraint) world->moveAnimal(world->beasts[k],site);
            world->time+=30;
        }
    }
    auto& area=harvest.ranges.at(key);
    auto& protectedArea=restraint.ranges.at(key);
    for(int year=0;year<2;++year){
        for(auto* world:{&restraint,&harvest}){
            world->time=year*Storm::yearSeconds+Storm::animalReviewSeconds;
            world->reviewWildlife();
            world->time+=Storm::niches[Storm::Hare].gestation;
            world->reviewWildlife();
            assert(world->validAnimalFamilies());
        }
        assert(area.harvested==2 && !area.wild() && !area.births && protectedArea.wild()>2);
        std::cout<<"Hare match year "<<year+1<<" spared "<<protectedArea.wild()<<" hunted "<<area.wild()
                 <<" attempts "<<harvest.people[0].huntAttempts-opening.people[0].huntAttempts
                 <<" retained births "<<protectedArea.births<<std::endl;
    }
    for(int k:{0,1}) assert(!harvest.animalById(k+1));
    for(int k:{2,3}) harvest.moveAnimal(harvest.beasts[k],site);
    assert(area.arrivals==2 && area.wild()==2);
    harvest.time=2*Storm::yearSeconds+Storm::animalReviewSeconds;
    harvest.reviewWildlife();
    harvest.time+=Storm::niches[Storm::Hare].gestation;
    harvest.reviewWildlife();
    assert(area.births && area.wild()==2+area.births && harvest.validAnimalFamilies());
    std::cout<<"Hare arrivals "<<area.arrivals<<" births "<<area.births<<" wild "<<area.wild()<<std::endl;
}
static void fieldExperience(){
    auto camp=readyGame(Storm::Deer);
    auto& p=camp.people[0];
    auto& b=camp.beasts[0];
    const int base=camp.huntingMargin(p,b);
    p.skills.reset(StoneAxe);
    assert(camp.huntingMargin(p,b)==base-1);
    p.tool=false;
    p.stone=1;
    assert(camp.huntingMargin(p,b)==base-2);
    p.huntAttempts=p.huntCatches=0;
    assert(camp.huntingMargin(p,b)==base-4);
    b.activity="Fleeing";
    b.fatigue=0;
    assert(camp.huntingMargin(p,b)==base-6);
    camp.start=camp.time;
    camp.end=camp.time+100;
    camp.weather=Shower;
    assert(camp.huntingMargin(p,b)==base-7);
    int margins[2]={100,-100};
    for(int x=20;x<440;x+=2){
        b.pos=p.pos={double(x),0};
        auto canopy=camp.assessGround(b.pos).canopy;
        margins[canopy>.55]=camp.huntingMargin(p,b);
    }
    assert(margins[0]==margins[1]+1);
    p.pos={100,0};
    b.pos={103,0};
    camp.people[1].pos=p.pos;
    camp.facing[1]=0;
    auto& remote=camp.people[2];
    auto privateStory=remote.story;
    for(int turn=0;turn<2;++turn){
        if(turn){
            camp.moveAnimal(b,{103,0});
            camp.time+=30;
            camp.wildlifeStep();
        }
        assert(camp.hunting() && !camp.commit(0,{"snare",0},camp.options(0)));
        assert(camp.commit(0,{"hunt",0},camp.options(0)));
        camp.step();
        assert(!camp.tactical() && b.living() && !p.provisions && !p.hides && !p.bones);
    }
    auto& witness=camp.people[1];
    assert(witness.poorHunts==2 && witness.huntAttempts==0 && p.huntAttempts==2);
    assert(!remote.poorHunts && remote.story==privateStory);
    witness.hunger=.55;
    assert(camp.spareGame(witness,b) && !camp.interact(2,1,Chat));
    remote.pos=witness.pos;
    remote.hunger=.83;
    assert(camp.interact(2,1,Chat) && !remote.poorHunts && !camp.spareGame(remote,b));
    remote.hunger=.5;
    remote.ties[1].trust=.85;
    assert(camp.interact(2,1,Chat) && remote.poorHunts==2 && camp.spareGame(remote,b));
    assert(!remote.huntAttempts && !remote.skills[Snaring]);
    auto gathering=camp;
    gathering.fireside=true;
    gathering.people[2].pos={};
    assert(gathering.convene(1,Charter::GameReport));
    assert(gathering.heardGame(0) && gathering.heardGame(1) && !gathering.heardGame(2));
    camp.moveAnimal(b,{103,0});
    camp.time+=30;
    camp.wildlifeStep();
    assert(camp.hunting());
    camp.controlled[0]=false;
    camp.step();
    assert(camp.stance=="withdraw");
    camp.step();
    assert(b.living() && !p.provisions && p.huntAttempts==2);
}
static void declineSnare(){
    Storm world(731,false,1);
    world.settle();
    auto& p=world.people[0];
    p.skills[Snaring]=true;
    p.sticks=p.fibre=1;
    p.hunger=.55;
    p.thirst=p.tired=0;
    world.controlled[0]=true;
    world.beasts={{p.pos,Storm::Hare}};
    world.wildlifeStep();
    assert(world.turnActor()==0 && p.sticks && p.fibre && world.beasts[0].keeper<0);
    assert(world.commit(0,{"withdraw",0},world.options(0)));
    world.step();
    assert(!world.tactical() && p.sticks && p.fibre && world.beasts[0].living() && !world.herd[0]);
}

static void keeperCare(){
    Storm camp;
    assert(KeeperReview::cycle(camp));
    assert(KeeperReview::opening(camp));
    auto chosen=camp;
    chosen.controlled[0]=true;
    chosen.step();
    assert(chosen.herd[0] && chosen.people[0].water && chosen.people[0].provisions);
    assert(chosen.commit(0,{"feed-hare",1},chosen.options(0)) && !chosen.people[0].water &&
           !chosen.people[0].provisions && chosen.beasts[0].fedAt==360);
    assert(!chosen.commit(0,{"harvest-hare",1},chosen.options(0)));
    replaySteps(camp,1);
    assert(camp.beasts[0].fedAt && !camp.people[0].provisions);
    auto continuous=camp;
    continuous.controlled.fill(true);
    for(int tick=0;tick<59;++tick) continuous.step();
    assert(continuous.time==419 && continuous.herd[0] && continuous.beasts[0].fedAt==360 && !continuous.modelDecisions);
    continuous.controlled.fill(false);
    continuous.people[0].thirst=.1;
    continuous.people[0].hunger=.55;
    continuous.step();
    assert(!continuous.herd[0] && continuous.people[0].hides==1);
    auto ongoing=camp;
    auto& keeper=ongoing.people[0];
    keeper.receiveStock(Inventory::serving(Inventory::FoodGroup::Fruit,960,1,PlantSpecies::Apple,360));
    keeper.receiveStock(Inventory::drink(Inventory::WaterSource::Rain));
    ongoing.time=419;
    ongoing.step();
    assert(ongoing.herd[0] && ongoing.beasts[0].fedAt==420 && !keeper.provisions && !keeper.water && !keeper.hides);
    ongoing.controlled[0]=true;
    ongoing.time=480;
    ongoing.wildlifeStep();
    assert(ongoing.herd[0] && !keeper.hides && ongoing.commit(0,{"harvest-hare",1},ongoing.options(0)));
    assert(!ongoing.herd[0] && keeper.hides==1 && !ongoing.commit(0,{"harvest-hare",1},ongoing.options(0)));
    camp.people[0].hunger=.55;
    camp.time=419;
    replaySteps(camp,1);
    assert(!camp.herd[0]);

    assert(KeeperReview::opening(camp));
    Storm migrated;
    assert(migrated.restore(camp.snapshot(65)) && !migrated.beasts.front().fedAt);
    auto legacy=camp;
    legacy.historicalKeepers=true;
    replaySteps(legacy,1,65);
    assert(!legacy.beasts[0].fedAt && legacy.people[0].water);
    auto dry=camp;
    dry.people[0].takeStock(Storm::Good::Water,1);
    auto polluted=dry;
    polluted.people[0].receiveStock(Inventory::drink(Inventory::WaterSource::Contaminated));
    auto hungry=camp;
    hungry.people[0].takeStock(Storm::Good::Food,1);
    auto exposed=camp;
    exposed.people[0].work=0;
    for(auto* world:{&dry,&polluted,&hungry,&exposed}){
        world->time=360;
        world->people[0].hunger=.7;
        world->wildlifeStep();
        assert(world->people[0].hunger==.7 && !world->beasts[0].fedAt && !world->people[0].hides);
    }
    assert(polluted.people[0].provisions && polluted.people[0].water);
    assert(dry.people[0].provisions && hungry.people[0].water && exposed.beasts[0].fatigue>0);
    for(int t=420;t<=600;t+=60){
        dry.time=t;
        dry.wildlifeStep();
    }
    assert(dry.beasts[0].loss==Storm::AnimalLoss::Scarcity && dry.validAnimalFamilies() && !dry.herd[0]);
    auto refused=camp;
    assert(refused.leave(0) && refused.beasts[0].keeper<0 && refused.validAnimalFamilies());
    std::cout<<"Hare #1 / roots 1 water 1 / meat 1 hide 1 bone 1 / neglected yield 0 / successor #3\n";
}

int main(){
    declineSnare();
    compareHareRanges();
    fieldExperience();
    followHunter();
    huntingReservation();
    fieldReturns();
    legacyAway();
    recovery();
    throughLife(family(Storm::Hare));
    auto boars=family(Storm::Boar);
    throughLife(boars);
    restraint(boars);
    std::cout<<"Wildlife families, locality, care, harvest and replay passed\n";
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
    world.historicalKeepers=true; // Legacy tapes retain the original herd meal.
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
    keeperCare();
    std::cout<<"Exploration, flight, combat, recovery, trapping and herd food passed\n";
}
