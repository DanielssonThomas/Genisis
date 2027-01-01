#include "../Source/Genisis/Storage/Replay.h"
#include <cassert>
#include <cstdio>

using namespace Clearing;

static Storm councilWorld(int rules=0){
    Storm s(731,false,6);
    s.settle();
    for(int tick=0;s.talking() && tick<200;++tick) s.step();
    s.civicDuty(0);
    s.time+=60;
    s.civicDuty(0);
    s.leader=-1;
    s.groupPlan={};
    for(int i=0;i<s.size();++i){
        s.release(i);
        auto& p=s.people[i];
        p.pos={};
        p.task=Think;
        p.tired=p.hunger=p.thirst=0;
        p.social=p.trust=p.giving=1;
        p.consent=true;
        s.workPlan[i]=0;
    }
    assert(s.convene(0,Charter::Council,rules));
    for(int i=0;i<3;++i) assert(s.convene(i,Charter::Appoint));
    assert(s.convene(0,Charter::Work) && s.convene(0,Charter::Stock));
    s.people[2].consent=false;
    auto& p=s.people[5];
    p.sticks=2;
    p.packWood={};
    p.packWood.add(Oak,2);
    return s;
}

int main(){
    auto care=councilWorld();
    care.people[4].collapse=4;
    care.startCare(1,4);
    assert(care.convene(0,Charter::SurveyVote,4));
    assert(!care.scheduled(1) && care.people[1].last.find("urgent care")!=std::string::npos);
    auto challenge=councilWorld(2);
    challenge.people[3].pos={20,0};
    assert(challenge.convene(0,Charter::SurveyVote,4));
    assert(challenge.convene(5,Charter::Recall,0,0));
    assert(challenge.people[1].ties[0].trust==0);
    for(auto& p:challenge.people) p.trust=.1;
    challenge.people[1].ties[0].trust=0;
    assert(challenge.convene(5,Charter::Resolve));
    assert(challenge.groupPlan.members.empty());
    assert(challenge.people[1].ties[0].trust<0 && challenge.people[3].ties[0].trust==0);
    assert(challenge.people[1].last.find("cancelled")!=std::string::npos);
    for(auto& p:challenge.people) p.trust=1;
    challenge.people[3].pos={};
    assert(challenge.convene(0,Charter::Appoint));
    assert(challenge.convene(0,Charter::SurveyVote,5));
    assert(!challenge.scheduled(1) && challenge.people[1].last.find("distrust")!=std::string::npos);
    assert(challenge.scheduled(3));

    auto hunt=councilWorld(1);
    assert(hunt.convene(3,Charter::GameReport) && !hunt.heardGame(0));
    hunt.people[3].poorHunts=2;
    hunt.people[5].pos={20,0};
    assert(!hunt.convene(0,Charter::HuntLimit));
    assert(hunt.convene(3,Charter::GameReport));
    assert(hunt.people[0].gameReport==hunt.time && hunt.people[5].gameReport==-1);
    assert(hunt.convene(0,Charter::HuntLimit));
    assert(!hunt.gameLimit.until);
    hunt.people[2].consent=true;
    hunt.people[2].hunger=.62;
    hunt.people[3].pos={20,0};
    hunt.people[3].social=hunt.people[3].giving=0;
    hunt.people[4].hunger=.95;
    assert(hunt.convene(0,Charter::HuntLimit) && !hunt.gameLimit.until);
    assert(hunt.convene(0,Charter::HuntLimit,1) && hunt.gameLimit.until-hunt.time==60);
    assert(!hunt.gameLimit.witnesses.contains(3) && !hunt.spareHare(3));
    assert(hunt.gameLimit.until>hunt.time && hunt.spareHare(1) && !hunt.spareHare(4));
    assert(hunt.convene(3,Charter::ContestWork) && hunt.convene(3,Charter::Resolve));
    Storm back;
    assert(back.restore(hunt.snapshot()) && back.snapshot()==hunt.snapshot());
    assert(hunt.snapshot(70).empty());
    back.gameLimit.witnesses.remove(0);
    assert(!back.restore(back.snapshot()));
    assert(back.restore(hunt.snapshot()));
    auto obey=back;
    // Without a witnessed vote this listener would dismiss an informal warning.
    obey.people[1].social=obey.people[1].giving=0;
    assert(obey.spareHare(1));
    back.time=back.gameLimit.until;
    back.refreshSurvey(0);
    assert(!back.limitActive(1) && !back.gameLimit.until);
    auto informal=councilWorld();
    informal.charter={};
    informal.people[3].poorHunts=2;
    assert(informal.convene(3,Charter::GameReport) && informal.spareHare(0));
    assert(!informal.convene(0,Charter::HuntLimit));
    for(auto [world,hunter]:{std::pair{&informal,0},std::pair{&obey,1},std::pair{&hunt,4}}){
        auto& p=world->people[hunter];
        world->controlled[hunter]=false;
        p.pos={25,0};
        p.lastHunt=-1;
        if(world==&hunt) p.hunger=.8;
        p.skills[Snaring]=true;
        p.sticks=p.fibre=1;
        world->beasts={{p.pos,Storm::Hare}};
        world->beasts[0].activity="Resting";
        world->wildlifeStep();
        assert(p.lastHunt==world->time && !world->tactical());
        assert(world->beasts[0].keeper==(world==&hunt?hunter:-1));
        assert(p.fibre==(world==&hunt?0:1));
        if(world==&hunt) assert(hunt.people[4].last.find("hungry")!=std::string::npos);
        else assert(p.last.find(world==&obey?"honour":"recover")!=std::string::npos);
    }
    for(int rules=0;rules<4;++rules){
        auto world=councilWorld(rules);
        assert(world.pledgeMarker(5,0));
        assert(world.approveSurvey(0,4));
        auto& book=world.trailSurvey;
        assert(book.yes==2 && book.voters==3);
        if(rules&1){
            assert(world.groupPlan.members.empty() && !world.people[5].offer.claimant);
            continue;
        }
        assert(world.groupPlan.members.size()>=2 && world.groupPlan.members.size()<=4 && book.reserved);
        assert(!world.collectStock(1,6));
        for(auto& a:world.groupPlan.members) assert(a.actor!=3);
        assert(world.convene(3,Charter::ContestStock));
        Storm resumed;
        assert(resumed.restore(world.snapshot()) && resumed.snapshot()==world.snapshot());
        resumed.time+=5;
        resumed.dispatchPlan();
        assert(!resumed.groupPlan.members.empty() && resumed.groupPlan.members.front().running);
        assert(resumed.trailSurvey.used==!(rules&2));
        assert(resumed.people[5].carriedStock(Storm::Good::Stick)==1+(rules>>1));
        assert(resumed.convene(3,Charter::Resolve));
        resumed.dispatchPlan();
        assert(resumed.trailSurvey.used==1);
        assert(resumed.people[5].carriedStock(Storm::Good::Stick)==1);
    }
    auto frozen=councilWorld(2);
    assert(frozen.pledgeMarker(5,0) && frozen.approveSurvey(0,4));
    assert(frozen.convene(4,Charter::ContestWork));
    frozen.time+=5;
    frozen.dispatchPlan();
    assert(!frozen.groupPlan.members.front().running && frozen.trailSurvey.reserved==6);
    assert(frozen.convene(4,Charter::Resolve));
    frozen.dispatchPlan();
    assert(frozen.trailSurvey.used==1 && frozen.groupPlan.members.front().running);
    auto invalid=frozen;
    invalid.trailSurvey.used=2;
    Storm copy;
    assert(!copy.restore(invalid.snapshot()));
    assert(frozen.convene(4,Charter::Recall,0,0));
    for(auto& voter:frozen.people) voter.trust=.1;
    assert(frozen.convene(4,Charter::Resolve));
    assert(frozen.groupPlan.members.empty() && frozen.trailSurvey.used==1);
    assert(copy.restore(frozen.snapshot()) && copy.trailSurvey.markers.count[Oak]==1);
    for(int removal=0;removal<2;++removal){
        auto reviewed=councilWorld(2);
        assert(reviewed.pledgeMarker(5,0) && reviewed.approveSurvey(0,4));
        assert(reviewed.convene(4,Charter::Recall,0,1));
        reviewed.time+=5;
        reviewed.dispatchPlan();
        assert(!reviewed.groupPlan.members.front().running && !reviewed.trailSurvey.used);
        assert(copy.restore(reviewed.snapshot()));
        if(removal){
            assert(copy.leave(1));
        }else{
            for(auto& p:copy.people) p.trust=.1;
            assert(copy.convene(4,Charter::Resolve));
        }
        assert(copy.groupPlan.members.empty() && copy.people[5].sticks==2);
    }
    auto ledger=councilWorld();
    assert(ledger.pledgeMarker(5,0) && ledger.approveSurvey(0,4));
    ledger.time+=5;
    ledger.dispatchPlan();
    assert(ledger.trailSurvey.used && ledger.trailSurvey.installed==1);
    ledger.time=ledger.trailSurvey.until;
    ledger.dispatchPlan();
    ledger.people[1].consent=false;
    assert(ledger.approveSurvey(0,4));
    assert(!ledger.trailSurvey.used && ledger.trailSurvey.installed==1 && ledger.trailSurvey.markers.count[Oak]==1);
    assert(copy.restore(ledger.snapshot()) && copy.trailSurvey.installed==1);
    auto restored=councilWorld(2);
    assert(restored.pledgeMarker(5,0) && restored.approveSurvey(0,4));
    assert(restored.convene(4,Charter::Recall,0,1));
    assert(restored.convene(3,Charter::Resolve));
    restored.time+=5;
    restored.dispatchPlan();
    assert(restored.trailSurvey.used==1);
    auto timed=councilWorld();
    timed.time=timed.charter.workUntil-3;
    assert(timed.pledgeMarker(5,0) && timed.approveSurvey(0,3));
    timed.time=timed.charter.workUntil;
    timed.expireGrants(0);
    assert(!timed.charter.work && !timed.charter.stock && timed.groupPlan.members.empty());
    assert(timed.people[5].sticks==2 && !timed.approveSurvey(0,3));
    auto partial=councilWorld();
    assert(partial.pledgeMarker(5,0));
    for(int j:{0,1}) partial.people[j].giving=partial.people[j].trust=0;
    assert(partial.approveSurvey(0,4));
    assert(!partial.trailSurvey.allowance && !partial.trailSurvey.reserved && !partial.groupPlan.members.empty());
    assert(!partial.reserveStock(1,6));
    auto revoked=councilWorld();
    assert(revoked.pledgeMarker(5,0) && revoked.approveSurvey(0,4));
    assert(revoked.convene(3,Charter::ContestStock));
    for(auto& p:revoked.people) p.giving=p.trust=0;
    assert(revoked.convene(3,Charter::Resolve));
    assert(!revoked.charter.stock && revoked.charter.work && revoked.people[5].sticks==2);
    revoked.time+=5;
    revoked.dispatchPlan();
    assert(!revoked.trailSurvey.used && !revoked.groupPlan.members.empty());
    auto withdrawn=councilWorld();
    assert(withdrawn.pledgeMarker(5,0) && withdrawn.approveSurvey(0,4));
    assert(withdrawn.revokeStock(6) && !withdrawn.trailSurvey.reserved && withdrawn.people[5].sticks==2);
    withdrawn.people[1].consent=false;
    withdrawn.time+=5;
    withdrawn.dispatchPlan();
    assert(!withdrawn.scheduled(1) && !withdrawn.trailSurvey.used);
    auto far=councilWorld();
    assert(far.pledgeMarker(5,0) && far.approveSurvey(0,4));
    far.people[5].pos={20,20};
    far.time+=5;
    far.dispatchPlan();
    assert(!far.trailSurvey.used && far.trailSurvey.reserved);
    far.time=far.trailSurvey.until;
    far.dispatchPlan();
    assert(far.people[5].sticks==2 && !far.trailSurvey.used);
    auto late=councilWorld();
    assert(late.pledgeMarker(5,0) && late.approveSurvey(0,3));
    late.time=late.trailSurvey.until;
    late.dispatchPlan();
    assert(late.groupPlan.members.empty() && !late.trailSurvey.used && late.people[5].sticks==2);
    assert(!late.people[5].offer.goods.units);
    auto privateCamp=councilWorld();
    assert(privateCamp.offerStock(6,{1},Storm::Good::Stick,1));
    assert(privateCamp.approveSurvey(0,3));
    privateCamp.time+=5;
    privateCamp.dispatchPlan();
    assert(!privateCamp.trailSurvey.used && !privateCamp.people[5].offer.claimant);
    assert(privateCamp.people[5].sticks==1 && privateCamp.people[5].offer.goods.units==1);
    auto live=councilWorld();
    live.people[3].sticks=2;
    live.people[3].packWood={};
    live.people[3].packWood.add(Oak,2);
    Storm previous;
    assert(previous.restore(live.snapshot(70)) && previous.snapshot()==live.snapshot());
    Replay recorder;
    recorder.out.open("Intermediate/SurveyReplay.txt");
    live.people[3].poorHunts=2;
    auto initial=live.snapshot();
    assert(live.convene(3,Charter::GameReport));
    recorder.civic(live,3,Charter::GameReport,0);
    assert(live.convene(0,Charter::HuntLimit,1) && live.limitActive(0));
    recorder.civic(live,0,Charter::HuntLimit,1);
    assert(live.convene(3,Charter::Pledge,0,0));
    recorder.civic(live,3,Charter::Pledge,0,0);
    assert(live.convene(0,Charter::SurveyVote,5) && live.groupPlan.members.size()==4);
    recorder.civic(live,0,Charter::SurveyVote,5);
    assert(recorder.finish(live));
    std::ifstream saved("Intermediate/SurveyReplay.txt");
    std::stringstream tape;
    tape<<"ClearingReplay 8 "<<std::quoted(initial)<<'\n'<<saved.rdbuf();
    assert(Replay::play(tape,copy) && live.snapshot()==copy.snapshot());
    for(int tick=0;tick<45 && !copy.trailSurvey.used;++tick){
        live.step();
        copy.step();
    }
    assert(copy.snapshot()==live.snapshot());
    assert(!live.modelDecisions && live.trailSurvey.used==1);
    puts("Project council splits, stock permission, refusal, expiry and reload passed");
}
