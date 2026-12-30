#include "../Source/Genisis/Storage/Replay.h"
#include <cassert>
#include <cstdio>
using namespace Clearing;

static Storm settlement(){
    Storm world(731,false,6);
    world.settle();
    for(int tick=0;world.talking() && tick<200;++tick) world.step();
    assert(!world.talking());
    for(auto& p:world.people){
        p.consent=true;
        p.social=p.trust=p.giving=1;
        for(auto& tie:p.ties) tie.trust=tie.thanks=tie.anger=0;
    }
    world.civicDuty(0);
    assert(!world.charterReady(0));
    world.time+=60;
    world.civicDuty(0);
    return world;
}
int main(){
    auto natural=Storm(731,false,8);
    natural.settle();
    for(int tick=0;tick<2800 && !natural.charterReady(0);++tick) natural.step();
    printf("Offline duties %d at %d seconds\n",natural.charter.duties,natural.time);
    assert(natural.charterReady(0) && !natural.charter.form && !natural.modelDecisions);
    auto camp=settlement();
    assert(camp.charterReady(0));
    auto young=settlement();
    young.charter={};
    assert(!young.convene(0,Charter::Council));
    Storm old;
    assert(old.restore(young.snapshot(50)) && !old.charter.form && !old.charterReady(0));
    camp.leader=0;
    assert(!camp.civicPower(0,Charter::Work));
    for(int i=3;i<6;++i) camp.people[i].consent=false;
    assert(camp.convene(0,Charter::Assembly));
    assert(!camp.charter.form && camp.charter.yes==3);
    assert(camp.authorizedPlanner(0));
    auto skeptical=settlement();
    for(auto& p:skeptical.people) p.trust=0;
    assert(skeptical.convene(0,Charter::Nominee) && !skeptical.charter.form);
    assert(skeptical.convene(0,Charter::Assembly) && skeptical.charter.form);
    assert(skeptical.convene(0,Charter::Work) && skeptical.charter.work);
    for(auto& p:skeptical.people) p.giving=0;
    assert(skeptical.convene(0,Charter::Stock) && !skeptical.charter.stock);
    auto opening=settlement();
    auto invalid=opening;
    invalid.charter.form=Charter::Council;
    invalid.charter.officers={0,0};
    invalid.charter.question=Charter::Appoint;
    assert(!opening.restore(invalid.snapshot()));
    auto initial=opening.snapshot();
    Replay recorder;
    recorder.out.open("Intermediate/CharterReplay.txt");
    assert(opening.convene(0,Charter::Council,3));
    recorder.civic(opening,0,Charter::Council,3);
    assert(recorder.finish(opening));
    std::ifstream saved("Intermediate/CharterReplay.txt");
    std::stringstream tape;
    tape<<"ClearingReplay 8 "<<std::quoted(initial)<<'\n'<<saved.rdbuf();
    Storm played;
    assert(Replay::play(tape,played) && played.charter.form==Charter::Council);
    auto small=settlement();
    assert(small.leave(5) && small.leave(4) && small.leave(3));
    small.people[0].consent=false;
    assert(small.convene(1,Charter::Assembly) && small.charter.form && small.charter.yes==2);
    assert(small.leave(2) && old.restoreRoster(small.snapshot()) && old.charter.enrolled==3);
    for(int form=Charter::Assembly;form<=Charter::Crown;++form){
        for(int rules=0;rules<4;++rules){
            auto s=settlement();
            assert(s.convene(0,form,rules));
            assert(s.charter.form==form && s.charter.unanimous==bool(rules&1) && s.charter.pause==bool(rules&2));
            assert(!s.civicPower(0,Charter::Work));
            if(form!=Charter::Assembly) assert(s.convene(0,Charter::Appoint));
            assert(s.convene(0,Charter::Work) && s.convene(0,Charter::Stock));
            assert(s.convene(1,Charter::ContestWork));
            Storm back;
            assert(back.restore(s.snapshot()) && back.snapshot()==s.snapshot());
            assert(back.civicPower(0,Charter::Work)==!(rules&2));
            assert(back.civicPower(0,Charter::Stock));
            for(auto& voter:back.people){
                voter.social=0;
                voter.trust=.2;
            }
            assert(back.convene(1,Charter::Resolve));
            assert(!back.civicPower(0,Charter::Work) && back.civicPower(0,Charter::Stock));
            if(form!=Charter::Assembly){
                assert(!back.convene(1,Charter::Recall,0,2));
                assert(back.convene(1,Charter::Recall,0,0));
                assert(back.charter.target==0 && back.events.back().actor==1 && back.events.back().other==0);
                assert(back.convene(1,Charter::Resolve));
                assert(s.restore(back.snapshot()));
                assert(!s.civicPower(0,Charter::Stock));
                for(auto& voter:s.people) voter.trust=.8;
                assert(s.convene(1,Charter::Appoint) && s.civicPower(1,Charter::Stock));
                assert(!s.civicPower(0,Charter::Stock));
            }
        }
    }
    puts("Optional charters, separate grants, recall and succession passed");
}
