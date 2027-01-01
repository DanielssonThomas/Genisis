#include "../Source/Genisis/Lakeside/Scenario.h"
#include <cassert>
#include <iostream>
#include "../Source/Genisis/Motion/Phrasing.h"
using namespace Clearing;
using namespace Motion;
int main(){
    Storm wild(731,false,1);
    wild.settle();
    auto doe=std::find_if(wild.beasts.begin(),wild.beasts.end(),
        [](const auto& animal){return std::string(animal.species())=="Deer";});
    assert(doe!=wild.beasts.end() && std::string(doe->threat())=="Flees");
    wild.beasts={*doe};
    wild.beasts.front().pos={101,0};
    wild.seedWildlife();
    wild.people.front().pos={100,0};
    wild.people.front().skills[Snaring]=true;
    wild.people.front().fibre=wild.people.front().sticks=1;
    wild.wildlifeStep();
    assert(!wild.tactical() && wild.beasts.front().activity=="Fleeing" && wild.beasts.front().keeper==-1);
    auto saved=wild.snapshot();
    assert(wild.restore(saved) && std::string(wild.beasts.front().species())=="Deer");
    assert(wild.beasts.front().pos.distance(wild.people.front().pos)>1);
    auto s=Lakeside::opening();
    auto before=s.snapshot();
    assert(feeling(s,0)==Feeling::Explain);
    assert(before==s.snapshot());
    auto& p=s.people[0];
    auto& l=s.transcript.back();
    l.choice="disagree"; l.tone=-1;l.proposal=0;l.other=1;
    assert(feeling(s,0)==Feeling::Disagree);
    p.ties[1].anger=.83;
    assert(feeling(s,0)==Feeling::Anger);
    p.ties[1].anger=0;l.choice="say";l.tone=0;p.mood=.5;
    for(auto [words,expected]:std::initializer_list<std::pair<const char*,Feeling>>{
        {"Good morning.",Feeling::Neutral},{"Great!",Feeling::Happy},{"Really?",Feeling::Disbelief},
        {"Be careful.",Feeling::Concern},{"Sorry.",Feeling::Sad},{"Danger.",Feeling::Fear},
        {"Which way?",Feeling::Confused},{"Unacceptable.",Feeling::Disapprove}}){
        l.words=words;
        assert(feeling(s,0)==expected);
    }
    // The structured agreement wins even when quoting a disapproving word.
    l.tone=1;
    assert(feeling(s,0)==Feeling::Agree && feeling(s,1)==Feeling::Agree);
    // Quoted words must not turn a delegation into a refusal or a question.
    l.tone=0; l.proposal=2; l.choice="order"; l.words="You said 'Really?'";
    if(feeling(s,0)!=Feeling::Explain){
        std::cerr<<"Structured work proposal lost to quoted speech\n";
        return 1;
    }
    l.proposal=0; l.choice="ask-group"; l.words="They said 'Danger.'";
    assert(feeling(s,0)==Feeling::Confused);
    l.choice="join"; l.tone=1; p.ties[1].anger=.6;
    assert(feeling(s,0)==Feeling::Agree);
    p.ties[1].anger=0;
    p.social=.15;
    auto quiet=phrasing(s,0,Feeling::Agree);
    p.social=.95;
    auto open=phrasing(s,0,Feeling::Agree);
    auto listen=phrasing(s,1,Feeling::Agree);
    assert(quiet.strength<open.strength && quiet.delay>open.delay);
    assert(!listen.gesture && listen.delay>quiet.delay);
    p.tired=1;
    assert(phrasing(s,0,Feeling::Agree).strength<open.strength);
    p.tired=0;
    assert(accent(0,.1,.3,.5,.9)==0 && accent(.4,.1,.3,.5,.9)==1 && accent(1,.1,.3,.5,.9)==0);
    Beat b;
    b.start(1,1,1,0,4,0);
    int last=b.variant;
    b.start(1,1,1,1,4,0);
    assert(b.variant==last && b.at==0);
    b.start(1,2,1,2,4,0);
    assert(b.variant!=last && b.at==2);
    s.hold=s.turns=0;
    p.task=Gather; p.source=0; p.tool=true;
    assert(work(s,0)==Action::Chop);
    for(auto a:{Action::Chop,Action::Hammer,Action::Mine}){
        assert(stroke(a) && toolPitch(a,0)==toolPitch(a,1));
        assert(toolPitch(a,.27)>toolPitch(a,.50));
    }
    assert(toolPitch(Action::Mine,.5)<toolPitch(Action::Chop,.5));
    assert(!stroke(Action::Rest) && !stroke(Action::Haul));
    // Dropped inventory occupies a stock slot beyond the standing forest.
    p.source=int(s.trees.size());
    s.trees.push_back({p.pos,1,-1});
    if(work(s,0)!=Action::Lift){
        std::cerr<<"Recollecting a dropped log incorrectly swings an axe\n";
        return 1;
    }
    p.source=0;
    p.task=Carry;p.partner=-1;
    assert(work(s,0)==Action::Idle);
    p.partner=1;s.people[1].load=3;s.people[1].task=Carry;s.people[1].partner=0;
    assert(work(s,0)==Action::Haul);
    s.people[1].load=0;p.partner=-1;
    p.load=2; p.task=Deliver;
    assert(work(s,0)==Action::Haul);
    p.load=0;p.task=Build;assert(work(s,0)==Action::Hammer);
    p.job={77,-1,Rope,5};assert(work(s,0)==Action::Craft);
    p.job={};p.task=Think;assert(work(s,0)==Action::Idle);
    p.task=Study;p.trip=2;s.bankStone=6;
    assert(work(s,0)==Action::Mine);
    s.bankStone=0;assert(work(s,0)==Action::Idle);
    p.task=Gather; p.source=-1;assert(work(s,0)==Action::Idle);
    p.source=0;s.trees[0].stock=0;assert(work(s,0)==Action::Idle);
    p.task=Think;p.job={Lesson,1,Rope,5};assert(work(s,0)==Action::Teach);
    p.job={};p.task=Eat;assert(work(s,0)==Action::Bite);
    p.task=Drink;assert(work(s,0)==Action::Sip);
    p.task=Sleep;assert(work(s,0)==Action::Sleep);
    p.task=Rest;assert(work(s,0)==Action::Rest);
    p.task=Walk;assert(work(s,0)==Action::Idle);
    // A close approach can end inside the settler's silhouette in the generated camp.
    Storm::Beast bear{p.pos,Storm::Bear};
    bear.opponent=0;
    auto entry=bear.pos;
    entry.x-=2;
    auto display=approach(bear,p.pos,entry);
    assert(display.distance(p.pos)>1.4 && display.x<p.pos.x && bear.pos.distance(p.pos)==0);
    bear.pos=entry;
    assert(approach(bear,p.pos,entry).distance(entry)<1e-6);
    bear.kind=Storm::Boar;bear.pos=p.pos;
    assert(approach(bear,p.pos,entry).distance(p.pos)>1.);
    Stride a,c;
    for(int i=0;i<60;++i)a.advance(2,120,1./60,1);
    for(int i=0;i<30;++i)c.advance(4,120,1./30,1);
    assert(std::abs(a.cycles-1)<1e-6 && std::abs(a.cycles-c.cycles)<1e-6);
    a.advance(300,120,0,0); assert(std::abs(a.cycles-1)<1e-6);
    a.advance(200,120,.04,25);assert(a.cycles>1 && a.cycles<=1.12);
    std::cout<<"Motion intent, recovery, beat history and displacement PASS\n";
}
