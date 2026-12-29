#include "../Source/Genisis/Households/BirthReview.h"
#include "../Source/Genisis/Motion/Intent.h"
#include <cassert>
#include <cstdio>

using namespace Clearing;

static void compareCare(const Storm& world){
    const Motion::Visits visits(world);
    for(int i=0;i<world.size();++i){
        auto look=Motion::appearance(world,i,&visits);
        assert(look.patient==Motion::appearance(world,i).patient);
        assert(Motion::work(world,i,&look)==Motion::work(world,i));
    }
}

static void assistance(){
    Storm world;
    assert(Households::careOpening(world));
    world.people[0].tired=1;
    world.controlled[2]=true;
    world.step();
    assert(world.commit(2,{"first-aid",1},world.options(2)));
    world.step();
    assert(world.people[0].careSeconds==1);
    assert(Motion::work(world,2)==Motion::Action::Tend);
    Storm loaded;
    assert(loaded.restore(world.snapshot()));
    assert(Motion::work(loaded,2)==Motion::Action::Tend);
    compareCare(loaded);
    // A prior second of treatment survives an interruption. Neither that
    // history nor a close bond with a patient is an active offer of help.
    auto interrupted=loaded;
    interrupted.controlled.fill(true);
    interrupted.people[2].task=Think;
    assert(interrupted.people[0].careSeconds && interrupted.household(0)==interrupted.household(2));
    compareCare(interrupted);
    assert(Motion::appearance(interrupted,2).patient<0);
    assert(Motion::work(interrupted,2)==Motion::Action::Idle);
    loaded.controlled=world.controlled;
    for(int tick=0;tick<18;++tick) loaded.step();
    assert(!loaded.people[0].collapse && Motion::work(loaded,2)!=Motion::Action::Tend);
}

static void automaticCare(){
    Storm world;
    assert(Households::careOpening(world));
    world.controlled[1]=world.controlled[3]=true;
    world.injureParticipant(0);
    world.step();
    assert(world.people[0].careSeconds==1 && world.people[2].task==Think);
    const auto saved=world.snapshot();
    assert(Motion::work(world,2)==Motion::Action::Tend);
    assert(Motion::appearance(world,2).patient==0);
    compareCare(world);
    assert(world.careActions.size()==1 && world.careActions.front()==std::make_pair(2,0));
    assert(Motion::appearance(world,1).patient<0 && Motion::appearance(world,3).patient<0);
    assert(world.snapshot()==saved);

    // Restore keeps promises, but does not replay a finished second of help.
    Storm loaded;
    assert(loaded.restore(saved) && loaded.snapshot()==saved);
    assert(Motion::appearance(loaded,2).patient<0);
    auto lost=world;
    lost.die(0,Person::Trauma);
    compareCare(lost);
    assert(Motion::appearance(lost,2).patient<0);
    lost=world;
    lost.die(2,Person::Starvation);
    assert(Motion::appearance(lost,2).patient<0);

    world.controlled[2]=true;
    loaded.controlled=world.controlled;
    world.step();
    loaded.step();
    assert(world.snapshot()==loaded.snapshot());
    compareCare(world);
    assert(world.people[0].careSeconds==1 && Motion::appearance(world,2).patient<0);
    loaded.controlled[2]=world.controlled[2]=false;
    world.step();
    loaded.step();
    assert(world.snapshot()==loaded.snapshot() && Motion::appearance(loaded,2).patient==0);
    for(int tick=0;tick<18;++tick){
        loaded.step();
        world.step();
        assert(world.snapshot()==loaded.snapshot());
    }
    assert(!world.people[0].collapse && Motion::appearance(world,2).patient<0);
}

static void rescue(){
    Storm world;
    assert(Households::careOpening(world));
    world.controlled.fill(true);
    world.people[2].consent=false;
    world.people[0].thirst=1.2;
    for(int tick=0;tick<36;++tick) world.step();
    assert(world.people[0].rescue==1);
    auto& helper=world.people[2];
    helper.consent=true;
    helper.skills[Bucket]=true;
    helper.water=1;
    helper.drinks.add(Inventory::WaterSource::Protected);
    assert(world.mayOfferCare(2,0));
    world.startCare(2,0);
    world.step();
    assert(!helper.water && !world.people[0].careSeconds && helper.task==Think);
    assert(Motion::appearance(world,2).patient==0 && world.careActions.size()==1);
    world.step();
    assert(world.member(0) && !world.people[0].collapse && Motion::appearance(world,2).patient<0);
}

static void progression(){
    Storm world;
    assert(Households::familyOpening(world) && world.tryFamily(0,2,true,true,0,0));
    const int start=world.time;
    const int stage=Storm::gestationStageSeconds;
    double previous=0;
    for(int t=0;t<=4*stage;++t){
        world.time=start+t;
        if(t==3*stage){
            --world.time;
            world.controlledBirths=true;
            world.step();
            world.controlledBirths=false;
            assert(world.size()==5 && world.people[0].gestation.delivered==5);
        }
        world.reviewFamilies();
        const auto look=Motion::appearance(world,0);
        assert(look.fit>=0 && look.fit<=1 && std::abs(look.fit-previous)<.002);
        assert(t<=3*stage?look.fit>=previous:look.fit<=previous);
        assert(look.recovering==(t>=3*stage && t<4*stage));
        if(t%stage==0 || t%stage==stage-1){
            auto save=world.snapshot();
            Storm loaded;
            assert(loaded.restore(save));
            assert(Motion::appearance(loaded,0).fit==look.fit);
            assert(loaded.snapshot()==save);
        }
        if(t==stage) assert(look.fit>.15 && look.fit<.4);
        if(t==2*stage) assert(look.fit>.5 && look.fit<.85);
        if(t==3*stage) assert(look.fit==1);
        previous=look.fit;
    }
    assert(!previous);
    int birth=world.people[4].bornAt;
    double last=0;
    for(int years:{0,6,13,18}){
        world.time=birth+years*Storm::yearSeconds;
        auto look=Motion::appearance(world,4);
        assert(look.scale>last && look.scale<=1 && look.child==(years<18));
        assert((look.outfit(Outfit::Unclothed)==Outfit::Summer)==look.child);
        last=look.scale;
    }
    assert(last==1);
    world.time=birth+18*Storm::yearSeconds-1;
    const auto prior=Motion::appearance(world,4);
    ++world.time;
    const auto adult=Motion::appearance(world,4);
    // Grove's pre-handoff rule snaps to the new heading (weight 1) for
    // any changed tick while paused. Only the birthday needs to defer it.
    auto weight=[](auto before,auto after,int rate,double normal){
        if constexpr(requires{after.turnWeight(before,rate,normal);})
            return after.turnWeight(before,rate,normal);
        else return normal;
    };
    assert(prior.child && !adult.child);
    assert(weight(prior,adult,0,1.)==0.);
    assert(weight(adult,adult,0,1.)==1.);
    assert(weight(prior,prior,0,1.)==1.);
    const double play=1-std::exp(-9./30);
    assert(weight(prior,adult,1,play)==play);
    double angle=90.;
    for(int frame=0;frame<15;++frame){
        const double turn=weight(adult,adult,1,play)*(180-angle);
        assert(turn>0 && turn<24);
        angle+=turn;
    }
    assert(angle>178 && angle<180);
    // At birth the dependent rests low. As the same child learns to move,
    // the pose blends into the ordinary upright gait without a stage jump.
    double previousCurl=1;
    for(int age=0;age<=3*Storm::yearSeconds;age+=60){
        world.time=birth+age;
        const double current=Motion::appearance(world,4).curl;
        if(!age) assert(current==1);
        assert(current>=0 && current<=previousCurl && previousCurl-current<.03);
        previousCurl=current;
    }
    assert(previousCurl==0);
}

static void losses(){
    Storm world;
    assert(Households::careOpening(world));
    int child=world.admitDependent(0,2);
    assert(child==4);
    for(int i=0;i<4;i++) world.people[i].consent=i==0;
    world.step();
    compareCare(world);
    assert(Motion::appearance(world,0).patient==child);
    world.die(0,Person::Starvation);
    assert(Motion::appearance(world,child).mourning>0);
    assert(Motion::appearance(world,0).patient<0);
    world.time+=Storm::mourningWindow;
    assert(!Motion::appearance(world,child).mourning);
}

static void wounds(){
    Storm world;
    assert(Households::careOpening(world));
    world.controlled.fill(true);
    world.injureParticipant(0);
    world.injureParticipant(0);
    auto patient=Motion::appearance(world,0);
    assert(patient.wounded && !patient.bandaged);
    world.startCare(2,0);
    world.step();
    assert(Motion::appearance(world,0).bandaged);
    for(int t=0;t<20 && world.people[0].collapse;t++) world.step();
    patient=Motion::appearance(world,0);
    assert(!patient.wounded && !patient.bandaged && patient.hurt>0);
    for(int t=0;t<16;t++){world.people[0].task=Rest;world.step();}
    assert(!Motion::appearance(world,0).hurt);
}

int main(){
    assistance();
    automaticCare();
    rescue();
    progression();
    losses();
    wounds();
    puts("Family motion / first aid, birth, recovery, loss, growth and wounds");
}
