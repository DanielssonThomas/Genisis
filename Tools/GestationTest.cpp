#include "../Source/Genisis/Households/GestationReview.h"
#include "../Source/Genisis/Storage/Replay.h"
#include <cassert>
#include <cstdio>

using namespace Clearing;

static Storm opening(){
    Storm world;
    assert(Households::familyOpening(world));
    assert(world.snapshot(45).starts_with("Genisis 2 45 "));
    assert(world.snapshot(46).starts_with("Genisis 2 46 "));
    assert(world.snapshot(47).starts_with("Genisis 2 47 "));
    assert(world.snapshot(48).starts_with("Genisis 2 48 0 0 "));
    assert(world.snapshot(49).starts_with("Genisis 2 49 0 0 "));
    assert(world.snapshot(50).starts_with("Genisis 2 50 0 0 "));
    assert(world.snapshot(73).starts_with("Genisis 2 73 0 0 "));
    assert(world.snapshot(78).starts_with("Genisis 2 78 0 0 "));
    assert(world.snapshot(79).starts_with("Genisis 2 79 0 0 "));
    assert(world.snapshot().starts_with("Genisis 2 80 0 0 "));
    Storm original,migrated;
    assert(Households::familyOpening(original,true));
    assert(migrated.restore(original.snapshot(35)));
    for(auto& id:original.plantIds) id=PlantSpecies::Unknown;
    assert(migrated.snapshot()==original.snapshot() && !migrated.people[0].project.extension.spacious);
    assert(world.people[0].project.extension.spacious && migrated.restore(world.snapshot()));
    assert(migrated.snapshot()==world.snapshot());
    return world;
}

static void eligibility(Storm& world){
    auto blocked=[](Storm& sample){
        assert(!sample.tryFamily(0,2,true,true,0,0));
        assert(sample.people[0].gestation.at==-1 && !sample.reservations());
    };
    for(int actor:{0,2}){
        assert(!world.tryFamily(0,2,actor!=0,actor!=2,0,0));
        auto young=world;
        young.people[actor].bornAt=young.time-18*Storm::yearSeconds+1;
        blocked(young);
        auto unwilling=world;
        unwilling.people[actor].consent=false;
        blocked(unwilling);
    }
    auto same=world;
    same.people[2].female=true;
    blocked(same);
    auto guest=world;
    assert(!guest.tryFamily(0,1,true,true,0,0));
    auto unsafe=world;
    unsafe.people[0].project.condition=.1;
    blocked(unsafe);
    auto kin=world;
    kin.people[2].parents={1,2};
    blocked(kin);
    kin.people[0].parents={4,5};
    kin.people[2].parents={4,6};
    blocked(kin);
    kin.people[2].parents={7,6};
    kin.resizeRoster(7);
    kin.people[3].parents={2,3};
    kin.people[6].parents={2,1};
    blocked(kin);
    auto full=world;
    while(full.size()<PublicPopulation) assert(full.join()>=0);
    blocked(full);
    auto attempt=world;
    auto sameRolls=world;
    attempt.tryFamily(0,2,true,true);
    sameRolls.tryFamily(0,2,true,true);
    assert(attempt.snapshot()==sameRolls.snapshot());
    auto failed=world;
    assert(!failed.tryFamily(0,2,true,true,0,90));
    assert(!failed.reservations() && failed.people[2].gestation.roll==90);
    Storm loaded;
    assert(loaded.restore(failed.snapshot()) && !loaded.tryFamily(0,2,true,true,0,0));
    loaded.time+=Storm::yearSeconds;
    assert(loaded.tryFamily(0,2,true,true,0,0));
    for(auto [age,woman,man]:{std::array{18,90,90},{34,90,90},{35,70,70},{39,70,70},{40,40,40},
         {44,40,40},{45,10,40},{49,10,40},{50,0,40},{59,0,40},{60,0,20}}){
        auto sample=world;
        for(int i:{0,2}) sample.people[i].bornAt=sample.time-age*Storm::yearSeconds;
        assert(sample.fertility(0)==woman && sample.fertility(2)==man);
        assert(sample.tryFamily(0,2,true,true,std::max(0,woman-1),man-1)==bool(woman));
        assert(sample.people[0].gestation.roll==std::max(0,woman-1));
        assert(sample.people[2].gestation.roll==man-1);
        assert(sample.reservations()==int(woman>0));
    }
}

static void competition(Storm& camp){
    auto world=camp;
    assert(world.join()==4 && world.join()==5);
    auto& owner=world.people[4];
    auto& visitor=world.people[5];
    // Two consenting members share a separate repaired home. They could
    // succeed independently with the same draws before the last claim.
    owner.project=world.people[0].project;
    owner.work=180;
    owner.house=Hut;
    owner.wood=6;
    owner.site=world.people[0].site;
    owner.furniture[Roll]=true;
    owner.female=true;
    visitor.female=false;
    for(int actor:{4,5}){
        auto& p=world.people[actor];
        p.consent=true;
        p.pos=world.people[0].pos;
        p.social=p.trust=1;
        p.hunger=p.thirst=p.tired=.1;
        p.bornAt=world.time-20*Storm::yearSeconds;
        p.task=Think;
    }
    int gift=world.promise(4,5,Gift);
    world.fact(gift)->outcome=1;
    world.fact(gift)->finished=world.time;
    world.controlled.fill(true);
    assert(world.formHousehold(4,5));
    while(world.size()<PublicPopulation-1) assert(world.join()>=0);
    auto otherFirst=world;
    assert(otherFirst.tryFamily(4,5,true,true,0,0));
    assert(!otherFirst.tryFamily(0,2,true,true,0,0));
    assert(world.tryFamily(0,2,true,true,0,0));
    assert(!world.tryFamily(4,5,true,true,0,0));
    assert(world.reservations()==1 && world.size()==PublicPopulation-1);
}

static void boundaries(Storm& world){
    const int start=world.time;
    int agreement=world.household(0)->id;
    NameOffer proposal{"Alder","Alder"};
    assert(world.proposeName(agreement,1,proposal));
    assert(world.proposeName(agreement,3,proposal));
    assert(world.tryFamily(0,2,true,true,0,0));
    assert(world.size()==4 && world.reservations()==1);
    Storm old;
    assert(old.restore(world.snapshot(35)) && !old.reservations());
    for(int stage=1;stage<=4;++stage){
        world.time=start+stage*2160-1;
        assert(world.familyStage(0)==stage);
        assert(!world.tryFamily(0,2,true,true,0,0));
        auto paused=world.snapshot();
        Storm copy;
        assert(copy.restore(paused) && copy.snapshot()==paused);
        std::stringstream tape;
        tape<<std::setprecision(17)<<"ClearingReplay 7 "<<std::quoted(paused)<<"\n";
        auto frame=[&](char verb){
            tape<<verb<<" "<<world.time<<" "<<world.start<<" "<<world.end<<" "<<int(world.weather)<<" "<<world.intensity
                <<" "<<world.phaseIndex<<" "<<Replay::mask(world.controlled)<<" ";
        };
        frame('S');
        tape<<Replay::mask(world.waiting)<<" "<<Replay::mask(world.fallback)<<" 0\n";
        world.step();
        assert(world.time==start+stage*2160);
        assert(world.familyStage(0)==(stage==4?0:stage+1));
        assert(world.reservations()==1 && world.size()==4);
        assert(world.people[0].gestation.pending==(stage>=3));
        frame('E');
        tape<<std::quoted(world.snapshot());
        Storm replayed;
        assert(Replay::play(tape,replayed));
        assert(world.snapshot()==replayed.snapshot());
        assert(replayed.people[0].surname()=="Alder" && replayed.people[2].surname()=="Alder");
    }
    world.step();
    assert(std::count_if(world.events.begin(),world.events.end(),[](auto& event){
        return event.text=="Birth pending / place reserved";
    })==1);
    assert(world.people[0].gestation.pending && world.reservations()==1);
    assert(!world.tryFamily(0,2,true,true,0,0));
}

static void changes(Storm& world){
    auto baseline=world;
    assert(world.tryFamily(0,2,true,true,0,0));
    const int start=world.time;
    for(int stage=1;stage<=4;++stage){
        auto test=world;
        test.time=start+(stage-1)*2160;
        auto plain=baseline;
        plain.time=test.time;
        auto& p=test.people[0];
        auto& q=plain.people[0];
        test.refreshDemand();
        test.metabolism(0);
        plain.metabolism(0);
        double factor=1.+std::min(stage,3)*.05;
        assert(std::abs((p.hunger-.1)-(q.hunger-.1)*factor)<1e-10);
        assert(std::abs((p.tired-.1)-(q.tired-.1)*factor)<1e-10);
        assert(p.effective()<q.effective());
        assert(test.canWork(0,Carry)==(stage<3) && test.canWork(0,Build)==(stage<3));
        assert(test.canWork(0,Eat) && test.canWork(2,Carry));
        if(stage>=3){
            assert(!test.reserveDelivery(0,0));
            assert(!test.startExtension(0));
            assert(!test.study(0,4,0));
            assert(!test.canWork(0,Study) && test.canWork(0,Walk));
        }
    }
    auto& p=world.people[0];
    auto& peer=world.people[2];
    auto regular=baseline;
    auto matched=world;
    for(int tick=0;tick<360;++tick){
        regular.step();
        matched.step();
    }
    assert(regular.time==start+360 && matched.time==regular.time);
    assert(matched.modelDecisions==regular.modelDecisions && !matched.modelDecisions);
    printf("Matched offline seconds 360 / decisions %d vs %d / model calls 0 vs 0\n",matched.decisions,regular.decisions);
    peer.skills[Bucket]=true;
    peer.water=2;
    p.water=0;
    p.thirst=.55;
    assert(world.homeDuty(0,2).supplier==2);
    auto refusal=world;
    refusal.people[2].consent=false;
    refusal.step();
    assert(!refusal.people[0].water && refusal.people[2].water==2);
    world.step();
    assert(world.household(0)->deliveriesMade==1);
    assert(peer.water==1 && (p.water==1 || p.thirst<.1));
    assert(world.time==start+1 && refusal.time==world.time);
    assert(!world.modelDecisions && !refusal.modelDecisions);
    for(bool damage:{false,true}){
        auto changed=world;
        if(damage) changed.people[0].project.condition=.1;
        else for(int i:{1,2,3}) changed.people[i].consent=false;
        changed.step();
        auto& plan=changed.people[0].gestation;

        assert((plan.shelter==0)==damage && (plan.helper==0)==!damage);
        assert(plan.at==start && changed.reservations()==1);
        Storm copy;
        assert(copy.restore(changed.snapshot()) && changed.snapshot()==copy.snapshot());
        copy.time=start+6479;
        copy.step();
        assert(copy.people[0].gestation.pending && copy.reservations()==1 && copy.size()==4);
        assert(copy.people[0].gestation.at==start);
    }
    auto helper=opening();
    helper.time=start;
    assert(helper.tryFamily(0,2,true,true,0,0));
    auto& volunteer=helper.people[3];
    helper.people[2].consent=false;
    helper.people[1].consent=false;
    helper.people[0].thirst=.55;
    volunteer.water=2;
    volunteer.skills[Bucket]=true;
    volunteer.pos=helper.people[0].pos;
    helper.reviewFamilies();
    assert(helper.homeDuty(0,3).supplier==3);
    assert(helper.people[0].gestation.helper==4);
    auto declines=helper;
    declines.people[3].consent=false;
    declines.step();
    assert(!declines.people[0].gestation.helper && declines.people[3].water==2);
    helper.step();
    assert(volunteer.water==1 && !helper.modelDecisions);
    auto gate=opening();
    assert(gate.tryFamily(0,2,true,true,0,0));
    gate.time+=2*Storm::gestationStageSeconds;
    assert(!gate.canAssign(0,1));
    assert(!gate.canTrade(2,0,"hire-wood"));
    gate.controlled.fill(true);
    for(auto& c:gate.menu(0)) assert(c.action!="build" && c.action!="stone" && c.action!="sticks" &&
        c.action!="gather" && c.action!="haul" && !c.action.starts_with("make-") && !c.action.starts_with("party-wood"));
    gate.people[0].task=Carry;
    gate.people[0].load=3;
    gate.limitWork(0);
    assert(gate.people[0].task==Rest && !gate.people[0].load);
    auto late=world;
    late.time=start+4319;
    late.people[0].task=Build;
    late.step();
    assert(late.people[0].task!=Build);
    auto damageOnly=opening();
    assert(damageOnly.tryFamily(0,2,true,true,0,0));
    damageOnly.people[0].project.condition=.1;
    damageOnly.reviewFamilies();
    assert(!damageOnly.people[0].gestation.shelter);
    damageOnly.people[0].project.condition=1;
    damageOnly.reviewFamilies();
    assert(damageOnly.people[0].gestation.shelter==1);
    auto invalid=world;
    Storm copy;
    invalid.people[0].gestation.pending=true;
    assert(!copy.restore(invalid.snapshot()));
    invalid=world;
    invalid.people[2].gestation.peer=2;
    assert(!copy.restore(invalid.snapshot()));
    invalid=world;
    invalid.people[0].gestation.roll=99;
    assert(!copy.restore(invalid.snapshot()));
    auto loss=world;
    assert(loss.leave(0) && !loss.reservations());
    assert(copy.restoreRoster(loss.snapshot()) && copy.people[0].gestation.lost);
    assert(std::none_of(loss.events.begin(),loss.events.end(),[](auto& event){
        return event.text.find("Family loss")!=std::string::npos;
    }));
    auto alone=world;
    assert(alone.leave(2) && alone.reservations()==1);
    assert(copy.restoreRoster(alone.snapshot()) && copy.reservations()==1);
    copy.time=start+6479;
    copy.step();
    assert(copy.people[0].gestation.pending && copy.reservations()==1);
    assert(loss.people[0].story.back()=="Family loss / place released");
    while(world.size()<PublicPopulation-1) assert(world.join()>=0);
    assert(world.join()<0 && world.admitDependent(0,2)<0);
    assert(world.size()==PublicPopulation-1 && world.reservations()==1);
}

static bool supportRegressions(){
    auto camp=opening();
    assert(camp.tryFamily(0,2,true,true,0,0));
    auto lesson=camp;
    lesson.time+=2*Storm::gestationStageSeconds-1;
    lesson.people[2].skills.reset(Rope);
    lesson.people[2].fibre=4;
    assert(lesson.beginLesson(0,2,Rope));
    lesson.step();
    bool interrupted=lesson.people[0].job.type!=Lesson && lesson.people[2].job.type!=Lesson;
    if(!interrupted) puts("FAIL joint lesson continued into stage three");

    auto edit=[](Person& p){
        p.female=!p.female;
        p.style^=1;
        p.assignVoice(p.voiceId);
    };
    auto edited=camp;
    for(int actor:{0,2}) edit(edited.people[actor]);
    Storm restored;
    bool retained=restored.restore(edited.snapshot()) && restored.snapshot()==edited.snapshot();
    edited.people[2].gestation.femaleAtAttempt=true;
    assert(!restored.restore(edited.snapshot()));
    auto failed=opening();
    failed.people[0].bornAt=failed.time-45*Storm::yearSeconds;
    assert(!failed.tryFamily(0,2,true,true,15,0));
    edit(failed.people[0]);
    bool preservedOdds=restored.restore(failed.snapshot()) && restored.people[0].gestation.odds==10 &&
        !restored.reservations() && restored.fertility(0)==40;
    if(!retained || !preservedOdds) puts("FAIL profile changes invalidated an existing family record");

    auto& host=camp.people[3];
    host.project=camp.people[0].project;
    host.work=180;
    host.house=Hut;
    host.site=camp.people[0].site;
    host.pos=camp.people[0].pos;
    host.furniture[Roll]=true;
    camp.people[0].project.condition=.1;
    camp.reviewFamilies();
    auto& attempt=camp.people[0].gestation;
    assert(camp.place(0)<0 && attempt.shelter==4 && attempt.helper==3);
    auto willing=camp;
    assert(willing.arrangeHousing(3,0));
    camp.step();
    bool housed=camp.place(0)==3;
    if(!housed) puts("FAIL selected shelter provider never invited the parent");
    return interrupted && housed && retained && preservedOdds;
}

int main(){
    auto camp=opening();
    eligibility(camp);
    competition(camp);
    changes(camp);
    auto schedule=opening();
    boundaries(schedule);
    if(!supportRegressions()) return 1;
    puts("PASS gestation eligibility, draws, migration, support, capacity and offline boundaries");
}
