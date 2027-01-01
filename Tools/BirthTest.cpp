// #49. Only tryFamily supplies approval. Cross the due tick via the scheduler.
#include "../Source/Genisis/Households/BirthReview.h"
#include "../Source/Genisis/Storage/Replay.h"
#ifdef NDEBUG
#error Run the controlled birth regression with assertions enabled
#endif
#include <cassert>
#include <cstdio>

using namespace Clearing;

static Storm opening(){
    Storm world;
    assert(Households::familyOpening(world));
    return world;
}

static Storm reload(Storm& world){
    Storm loaded;
    auto save=world.snapshot();
    assert(loaded.restore(save) && loaded.snapshot()==save);
    return loaded;
}

// Replay the same offline input from two independent readers, including the
// post-step roster width. Compare the entire checkpoint, not just headcount.
static void crossBoundary(Storm& world){
    world=reload(world);
    if(world.reservations()){
        auto live=world;
        assert(!live.controlledBirths);
        live.step();
        assert(live.size()==world.size() && live.reservations()==world.reservations());
    }
    world.controlledBirths=true;
    std::stringstream tape;
    tape<<std::setprecision(17)<<"ClearingReplay 7 "<<std::quoted(world.snapshot())<<"\n";
    auto frame=[&](char verb){
        tape<<verb<<" "<<world.time<<" "<<world.start<<" "<<world.end<<" "<<int(world.weather)
            <<" "<<world.intensity<<" "<<world.phaseIndex<<" "<<Replay::mask(world.controlled)<<" ";
    };
    frame('S');
    tape<<Replay::mask(world.waiting)<<" "<<Replay::mask(world.fallback)<<" 0\n";
    const int before=world.time;
    world.step();
    assert(world.time==before+1 && !world.modelDecisions);
    frame('E');
    tape<<std::quoted(world.snapshot());
    world=reload(world);
    for(int pass=0;pass<2;++pass){
        std::istringstream input(tape.str());
        Storm replayed;
        assert(Replay::play(input,replayed,false,true));
        assert(!replayed.controlledBirths);
        assert(replayed.snapshot()==world.snapshot());
    }
}

static void noInitiation(){
    Storm camp;
    assert(Households::familyOpening(camp,true) && !camp.people[0].project.extension.spacious);
    const int residents=camp.size();
    Storm migrated;
    assert(migrated.restore(camp.snapshot(35)));
    for(auto& id:camp.plantIds) id=PlantSpecies::Unknown;
    assert(migrated.snapshot()==camp.snapshot());
    for(int refusal:{0,2}){
        auto declined=camp;
        assert(!declined.tryFamily(0,2,refusal!=0,refusal!=2,0,0));
        assert(declined.people[0].gestation.at<0 && declined.people[2].gestation.at<0);
        assert(!declined.reservations() && declined.size()==residents);
    }
    // Sharing a household and an available bay never supplies a plan.
    migrated.time+=3*Storm::gestationStageSeconds-1;
    crossBoundary(migrated);
    assert(migrated.size()==residents && !migrated.reservations());
    for(auto& p:migrated.people) assert(p.gestation.at<0);
}

static void identity(const Storm& world,int child,int due){
    auto& p=world.people[child];
    assert(p.id==child+1 && p.bornAt==due && world.ageSeconds(child)==world.time-due);
    assert((p.parents==std::array<int,2>{1,3}));
    assert(p.generation==1+std::max(world.people[0].generation,world.people[2].generation));
}

static int birth(Storm& world,bool withdraw=false){
    const int count=world.size();
    const int due=world.time+3*Storm::gestationStageSeconds;
    assert(world.tryFamily(0,2,true,true,0,0));
    assert(world.size()==count && world.reservations()==1);
    world.time=due-1;
    if(withdraw){
        world.people[0].project.condition=.1;
        for(auto& p:world.people) p.consent=false;
    }
    world.reviewFamilies();
    assert(world.familyStage(0)==3 && !world.people[0].gestation.pending);
    const int claimed=world.size()+world.reservations();
    crossBoundary(world);
    assert(world.time==due && world.size()==count+1 && !world.reservations());
    assert(world.people[0].gestation.delivered==count+1 && world.people[count].bornAt==due);
    assert(world.size()+world.reservations()==claimed && !world.people[0].gestation.pending);
    assert(world.familyStage(0)==4 && world.restrictedWork(0));
    identity(world,count,due);
    return count;
}

static void shortage(){
    auto world=opening();
    int child=birth(world,true);
    assert(world.support(child).needsHome && world.support(child).needsCare);
    assert(world.people[child].unmet && world.people[child].nameRecord);
    world.people[0].project.condition=1;
    auto& helper=world.people[3];
    helper.consent=true;
    helper.task=Think;
    world.controlled.fill(true);
    helper.pos=world.people[child].pos;
    world.people[0].consent=true;
    world.step();
    assert(!world.support(child).needsHome && !world.support(child).needsCare);
    assert(world.size()==child+1 && !world.reservations());
    identity(reload(world),child,world.time-1);
}

static void finalPlace(){
    auto world=opening();
    while(world.size()<PublicPopulation-1) assert(world.join()>=0);
    assert(world.tryFamily(0,2,true,true,0,0));
    world.time+=3*Storm::gestationStageSeconds-1;
    world.reviewFamilies();
    for(int edge=0;edge<=1;++edge){
        auto before=world.snapshot();
        world.controlledBirths=true;
        assert(world.join()<0 && world.admitDependent(0,2)<0);
        assert(world.snapshot()==before);
        world=reload(world);
        assert(world.size()==PublicPopulation-1+edge && world.reservations()==1-edge);
        if(!edge) crossBoundary(world);
    }
    identity(world,PublicPopulation-1,world.time);
    auto before=world.snapshot();
    for(int wrong:{0,1,PublicPopulation+1}){
        auto invalid=world;
        invalid.people[0].gestation.delivered=wrong;
        assert(!world.restore(invalid.snapshot()) && world.snapshot()==before);
    }
}

static void siblings(){
    auto world=opening();
    const int home=world.household(0)->id;
    const int firstStart=world.time;
    const int record=RosterReadLimit+1;
    assert(world.startChildName(home,record,1,3));
    assert(world.proposeName(home,1,{"Ari","Sky"},record));
    assert(world.proposeName(home,3,{"Kit","Oak"},record));
    // Keep adult naming open until after the first child arrives offline.
    assert(world.proposeName(home,1,{"Oak","Oak"}));
    int first=birth(world);
    const int born=world.time;
    assert(world.nameTalk(home,record).label()=="Pending");
    assert(world.people[first].fullName()=="Pending Name");
    assert(world.support(first).caregiver && world.people[first].lastCare==born);
    assert(world.guestPlace(first)==0);
    const int initial=world.people[first].carer;
    world.step();
    assert(world.size()==first+1 && world.people[first].lastCare==born && !world.reservations());
    assert(world.proposeName(home,1,{"Kit","Oak"},record));
    world=reload(world);
    identity(world,first,born);
    assert(world.previousName(first+1)=="Pending Name");
    assert(world.people[first].id==first+1 && world.people[first].lastCare==born);
    assert(world.people[first].name=="Kit" && world.people[first].surname()=="Oak");

    world.time=firstStart+Storm::yearSeconds-1;
    assert(world.restrictedWork(0) && !world.tryFamily(0,2,true,true,0,0));
    crossBoundary(world);
    assert(!world.restrictedWork(0) && world.familyStage(0)==0);
    const auto previous=world.people[0].fullName();
    assert(world.proposeName(home,3,{"Alder","Alder"}));
    assert(world.proposeName(home,1,{"Alder","Alder"}));

    // Free the original bay by moving the older sibling to a willing host.
    auto& host=world.people[3];
    host.task=Think;
    host.project=world.people[0].project;
    host.project.extension={};
    host.house=Hut;
    host.work=180;
    host.wood=6;
    host.site=world.people[0].site;
    host.pos=world.people[first].pos;
    host.furniture[Roll]=true;
    world.leaveBed(first);
    for(int i:{0,1,2}) world.people[i].consent=false;
    host.consent=true;
    host.task=Think;
    world.controlled.fill(true);
    world.step();
    assert(world.guestPlace(first)==3 && world.support(first).caregiver==host.id && host.id!=initial);
    world=reload(world);
    identity(world,first,born);
    assert(world.support(first).caregiver==4 && world.spareBed(0));
    for(int i:{0,2}) world.people[i].consent=true;
    world.time=firstStart+Storm::yearSeconds+720;
    assert(world.startChildName(home,record+1,1,3));
    assert(world.proposeName(home,1,{"Ari","Alder"},record+1));
    assert(world.proposeName(home,3,{"Ari","Alder"},record+1));
    int second=birth(world);
    world=reload(world);
    identity(world,first,born);
    identity(world,second,born+9360);
    assert(world.ageSeconds(first)==9360 && !world.ageSeconds(second));
    assert(world.people[first].nameRecord==record && world.people[second].nameRecord==record+1);
    assert(world.previousName(1)==previous && world.people[0].surname()=="Alder");
    assert(world.people[first].fullName()=="Kit Oak" && world.people[second].fullName()=="Ari Alder");
    assert(world.support(first).caregiver==4 && world.support(second).caregiver);
    assert(world.people[first].carer!=world.people[second].carer);

    world.leader=2;
    world.fireside=true;
    world.groupPlan={};
    assert(world.authorizedPlanner(2));
    assert(!world.canWork(first,Build,0));
    assert(!world.proposePlan(2,{3,1,{{first+1,1,0,world.time,2}}}));
    auto& objection=world.events.back();
    assert(objection.actor==0 && objection.other==first && objection.topic==Storm::Refused);
    assert(objection.text.find("care duty")!=std::string::npos);
    assert(world.groupPlan.members.empty());
    assert(reload(world).events.back().text==objection.text);
}

static bool profileEdits(){
    auto camp=opening();
    int child=birth(camp,true);
    auto& p=camp.people[child];
    assert(p.fullName()=="Pending Name" && !p.locked);
    bool passed=true;
    for(bool reroll:{false,true}){
        auto edited=camp;
        auto& profile=edited.people[child];
        if(reroll){
            edited.rerollProfile(child);
            assert(profile.giving!=p.giving);
        }else edited.changeName(child);
        Storm copy;
        if(!copy.restore(edited.snapshot()) || copy.snapshot()!=edited.snapshot() ||
           profile.fullName()!="Pending Name" || profile.nameRecord!=p.nameRecord){
            fprintf(stderr,"Pending child lost identity on %s: %s\n",reroll?"reroll":"name edit",profile.fullName().c_str());
            passed=false;
        }
    }
    const int home=camp.household(0)->id;
    assert(camp.proposeName(home,1,{"Lee","Oak"},p.nameRecord));
    assert(camp.proposeName(home,3,{"Lee","Oak"},p.nameRecord));
    camp.changeName(child);
    assert(p.name!="Lee" && p.surname()=="Oak" && p.formerName=="Pending Name");
    reload(camp);
    return passed;
}

static bool laterPartner(){
    auto world=opening();
    const int start=world.time;
    int child=birth(world);
    int born=world.time;
    world.die(0,Person::Dehydration);
    world.time=start+Storm::yearSeconds;
    auto& host=world.people[3];
    host.task=Think;
    host.project=world.people[0].project;
    host.project.extension={};
    host.house=Hut;
    host.work=180;
    host.wood=6;
    host.site=world.people[0].site;
    host.furniture[Roll]=true;
    host.female=true;
    host.style|=1;
    host.assignVoice(host.voiceId);
    world.controlled.fill(true);
    int gift=world.promise(3,2,Gift);
    world.fact(gift)->outcome=1;
    world.fact(gift)->finished=world.time;
    assert(world.formHousehold(3,2));
    world=reload(world);
    assert(world.tryFamily(3,2,true,true,0,0));
    Storm loaded;
    if(!loaded.restore(world.snapshot())){
        fprintf(stderr,"Failed to reload completed birth after surviving parent's new attempt\n");
        return false;
    }
    assert(loaded.snapshot()==world.snapshot() && loaded.reservations()==1);
    assert(loaded.people[0].gestation.delivered==child+1);
    identity(loaded,child,born);
    auto invalid=loaded;
    invalid.people[0].gestation.roll=invalid.people[0].gestation.odds;
    assert(!world.restore(invalid.snapshot()));
    invalid=loaded;
    --invalid.people[child].bornAt;
    assert(!world.restore(invalid.snapshot()));
    assert(world.snapshot()==loaded.snapshot());
    return true;
}

int main(){
    noInitiation();
    finalPlace();
    shortage();
    siblings();
    Storm panel;
    assert(Households::siblingOpening(panel));
    const bool profiles=profileEdits();
    const bool history=laterPartner();
    assert(profiles && history);
    puts("PASS isolated controlled births, capacity, care, siblings and offline replay");
}
