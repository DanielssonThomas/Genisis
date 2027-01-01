#include "../Source/Genisis/Households/CareReview.h"
#include "../Source/Genisis/Storage/Replay.h"
#include <cassert>
using namespace Clearing;

static void uncoveredWork(){
    Storm camp(731,false,4);
    camp.settle();
    camp.turns=0;
    camp.leader=0;
    camp.controlled.fill(true);
    for(auto& p:camp.people){
        p.task=Think;
        p.trust=1;
        p.consent=true;
        p.thirst=p.hunger=p.tired=0;
    }
    auto& worker=camp.people[1];
    assert(camp.proposePlan(0,{camp.people[0].id,4,{{worker.id,4,0,0,2}}}));
    camp.dispatchPlan();
    assert(worker.task==Walk && camp.assignmentFor(1)->running);
    auto protectedParty=camp;
    auto& other=protectedParty.people[2];
    protectedParty.groupPlan.members.push_back({other.id,4,0,0,2,protectedParty.waypoint(2,0)});
    protectedParty.people[1].tired=1;
    protectedParty.step();
    assert(protectedParty.scheduled(2) && protectedParty.planCovered());
    assert(!protectedParty.proposePlan(0,{protectedParty.people[0].id,4,{{protectedParty.people[3].id,4,0,protectedParty.time,2}}}));
    auto start=worker.pos;
    worker.tired=1;
    camp.step();
    assert(worker.collapse && worker.task==Rest && worker.pos.distance(start)==0);
    assert(!camp.scheduled(1) && !camp.assignmentFor(1));
    assert(camp.proposePlan(0,{camp.people[0].id,4,{{camp.people[2].id,4,0,camp.time,2}}}));
    camp.dispatchPlan();
    assert(camp.assignmentFor(2) && camp.assignmentFor(2)->running);
    for(int tick=0;tick<20;++tick) camp.step();
    assert(!worker.collapse && !camp.assignmentFor(1));

    Storm logger(731,false,4);
    logger.settle();
    logger.turns=0;
    logger.beasts.clear();
    auto& cutter=logger.people[0];
    cutter.task=Think;
    cutter.pos=logger.trees[0].pos;
    logger.observe(cutter);
    int tree=logger.nearestWood(0);
    assert(logger.reserveWood(0,tree));
    cutter.task=Gather;
    cutter.tired=1;
    logger.controlled.fill(true);
    logger.step();
    assert(cutter.collapse && cutter.source==-1 && logger.trees[tree].owner==-1);

    Storm builders(882,false,3,Forest);
    auto& a=builders.people[0];
    auto& b=builders.people[1];
    a.skills.set(Timber);
    b.skills.set(Masonry);
    a.stone=b.stone=1;
    b.social=1;
    assert(builders.design(0,1));
    b.tired=1;
    builders.step();
    assert(b.collapse && a.job.type<0 && b.job.type<0 && !a.obligation && !b.obligation);
    assert(!a.skills[Footings] && !b.skills[Footings]);
}

static Storm patient(){
    Storm camp;
    assert(Households::careOpening(camp));
    camp.people[0].tired=1;
    return camp;
}

static void assistedRecovery(){
    auto camp=patient();
    auto alone=camp;
    auto unseen=camp;
    unseen.facing[2]=0;
    unseen.step();
    assert(!unseen.people[0].careSeconds);
    alone.people[2].consent=false;
    Storm prior;
    assert(prior.restore(camp.snapshot()));
    camp.step();
    alone.step();
    assert(alone.people[0].collapse==18);
    assert(camp.people[0].collapse<18);
    Storm restored;
    assert(restored.restore(camp.snapshot()));
    for(int tick=0;tick<18;++tick){
        camp.step();
        restored.step();
        alone.step();
        assert(restored.snapshot()==camp.snapshot());
        if(tick==13) assert(!camp.people[0].collapse && alone.people[0].collapse==4);
    }
    assert(!camp.people[0].collapse && !alone.people[0].collapse);
    assert(camp.people[0].careSeconds==0 && alone.people[0].careSeconds==0);
}

static void earlierTape(){
    auto camp=patient();
    std::stringstream tape;
    tape<<std::setprecision(17)<<"ClearingReplay 7 "<<std::quoted(camp.snapshot(28))<<"\n";
    auto input=[&](char verb){
        tape<<verb<<" "<<camp.time<<" "<<camp.start<<" "<<camp.end<<" "<<int(camp.weather)<<" "<<camp.intensity
            <<" "<<camp.phaseIndex<<" "<<Replay::mask(camp.controlled)<<" ";
    };
    input('S');
    tape<<Replay::mask(camp.waiting)<<" "<<Replay::mask(camp.fallback)<<" 0\n";
    camp.replayBeforeCare=true;
    // Generate the schema-28 recording under the same site rules as the
    // player of the historical tape, including any new claims in this step.
    camp.replayInventory(28);
    camp.step();
    camp.replayInventory(Storm::CurrentSchema);
    camp.replayBeforeCare=false;
    input('E');
    tape<<std::quoted(camp.snapshot(28));
    Storm replayed;
    assert(Replay::play(tape,replayed));
    assert(!replayed.replayBeforeCare && !replayed.historicalRooms && replayed.people[0].collapse==18);
}

static void interruptedTreatment(){
    auto camp=patient();
    camp.people[0].tired=.1;
    camp.controlled[1]=camp.controlled[3]=true;
    camp.injureParticipant(0);
    auto distant=camp;
    distant.people[2].pos.x+=9;
    distant.step();
    assert(!distant.people[0].careSeconds && distant.people[0].collapse==17);
    camp.step();
    assert(camp.people[0].careSeconds==1 && camp.people[0].collapse==16);
    camp.controlled[2]=true;
    camp.step();
    assert(camp.people[0].careSeconds==1 && camp.people[0].collapse==15);
    Storm loaded;
    assert(loaded.restore(camp.snapshot()));
    loaded.controlled=camp.controlled;
    loaded.controlled[2]=camp.controlled[2]=false;
    for(int tick=0;tick<12;++tick){
        loaded.step();
        camp.step();
        assert(camp.snapshot()==loaded.snapshot());
    }
    assert(!camp.people[0].collapse && camp.people[0].injury==8);
    auto invalid=camp;
    invalid.people[0].careSeconds=1;
    assert(!loaded.restore(invalid.snapshot()));
}

static void offeredCare(){
    auto camp=patient();
    camp.controlled[2]=true;
    camp.step();
    assert(camp.people[0].collapse==18 && camp.boundary(2));
    auto prompt=camp.options(2);
    Storm::Choice care{"first-aid",1};
    auto moved=camp;
    moved.people[2].pos.x+=9;
    assert(!moved.commit(2,care,prompt));
    assert(camp.commit(2,care,prompt));
    assert(!camp.commit(2,care,prompt));
    auto interrupted=camp;
    interrupted.people[2].consent=false;
    interrupted.step();
    assert(interrupted.boundary(2) && !interrupted.people[0].careSeconds);
    Storm resumed;
    assert(resumed.restore(camp.snapshot()));
    resumed.controlled=camp.controlled;
    for(int tick=1;tick<=4;++tick){
        camp.step();
        resumed.step();
        assert(camp.boundary(2)==(tick==4) && camp.people[0].careSeconds==tick);
        assert(camp.snapshot()==resumed.snapshot());
    }
    assert(camp.people[0].collapse==10 && camp.boundary(2));
}

int main(){
    offeredCare();
    earlierTape();
    auto disk=patient();
    disk.people[0].tired=.1;
    disk.injureParticipant(0);
    disk.step();
    assert(disk.people[0].careSeconds==1);
    Storm loaded;
    assert(loaded.restore(disk.snapshot()) && loaded.snapshot()==disk.snapshot());
    for(int tick=0;tick<13;++tick){
        loaded.step();
        disk.step();
        assert(disk.snapshot()==loaded.snapshot());
    }
    assert(!disk.people[0].collapse && disk.people[0].injury==8);
    interruptedTreatment();
    assistedRecovery();
    uncoveredWork();
    printf("Care #36 / uncovered work / offline treatment / resumed recovery\n");
}
