#pragma once
#include "Family.h"

namespace Motion {
// Combat uses point positions. Stop a charging muzzle short of the target silhouette.
// Keep the incoming side even if a single charge passed the centre of the opponent.
inline Clearing::Point approach(const Clearing::Storm::Beast& beast,Clearing::Point target,Clearing::Point origin){
    const double gap=beast.kind==Clearing::Storm::Bear?1.54:1.10;
    auto to=beast.pos;
    const double d=target.distance(to);
    if(d>=gap) return to;
    if(d<.01 || (to.x-target.x)*(origin.x-target.x)+(to.y-target.y)*(origin.y-target.y)<0)
        to=origin;
    if(target.distance(to)<.01) to.x-=1;
    const double w=gap/target.distance(to);
    return {target.x+(to.x-target.x)*w,target.y+(to.y-target.y)*w};
}

enum class Action { Idle, Lift, Haul, Chop, Mine, Hammer, Craft, Tend, Sip, Bite, Rest, Sleep, Guard, Teach, Release };
// The original stand array precedes inventory appended by Storm::drop.
inline constexpr int standingTrees=90;
inline bool stroke(Action a){return a==Action::Chop || a==Action::Mine || a==Action::Hammer;}
inline Action work(const Clearing::Storm& s,int i,const Appearance* look=nullptr){
    using namespace Clearing;
    const auto& p=s.people[i];
    if(p.collapse) return Action::Sleep;
    if(s.tactical() && (i==s.combatant || i==s.helper || i==s.rival)) return Action::Guard;
    if(p.load) return Action::Haul;
    if((look?look->patient:attending(s,i))>=0) return Action::Tend;
    if(p.task==Carry){
        if(p.partner<0 || p.partner>=s.size()) return Action::Idle;
        const auto& owner=s.people[p.partner];
        return owner.task==Carry && owner.partner==i && owner.load==3?Action::Haul:Action::Idle;
    }
    if(p.project.claimed() && (p.task==Build || p.job.type>=100)){
        auto point=s.constructionAnchor(i);
        if(!point.active) return Action::Idle;
        if(point.height<.68) return Action::Tend;
        if(point.phase==Construction::Walls && point.tool==Construction::Tool::Axe)
            return Action::Hammer;
        return Action::Craft;
    }
    if(p.job.type>=100) return Action::Hammer;
    if(p.job.type==Lesson || p.job.type==Design) return Action::Teach;
    if(p.job.type==77 || p.job.type==80 || Storm::preservationJob(p.job.type)) return Action::Craft;
    switch(p.task){
    case Build:return Action::Hammer;
    case Sleep:return Action::Sleep;
    case Rest:return Action::Rest;
    case Eat:return Action::Bite;
    case Drink:return Action::Sip;
    case Study:
        if(p.trip==2) return !s.canTakeStone(p)?Action::Idle:s.needsPick()?Action::Mine:Action::Lift;
        if(p.trip==3) return Action::Tend;
        if(p.trip!=4) return Action::Idle;
        [[fallthrough]];
    case Gather:case Lift:
        if(p.source<0 || p.source>=int(s.trees.size()) || !s.trees[p.source].stock) return Action::Idle;
        return p.source<standingTrees && (p.tool || p.skills[StoneAxe])?Action::Chop:Action::Lift;
    default:return Action::Idle;
    }
}

enum class Feeling { Neutral, Agree, Disagree, Disapprove, Anger, Disbelief, Confused, Concern, Happy, Sad, Fear, Explain };
inline Feeling feeling(const Clearing::Storm& s,int i){
    if(s.transcript.empty()) return Feeling::Neutral;
    const auto& l=s.transcript.back();
    const auto& p=s.people[i];
    int other=l.actor==i?l.other:l.actor;
    const Clearing::Bond neutral;
    const auto& bond=other>=0?p.ties[other]:neutral;
    if(s.tactical() || p.collapse) return Feeling::Fear;
    const auto& c=l.choice;
    const bool speaker=i==l.actor;
    if(speaker && (l.tone>0 || c.starts_with("Accept"))) return Feeling::Agree;
    if(bond.anger>.4) return Feeling::Anger;
    if(p.injury || p.cold>.7 || s.wound[i]) return Feeling::Concern;
    if(i!=l.actor){
        if(l.tone<0) return bond.trust<0?Feeling::Disapprove:Feeling::Concern;
        if(l.proposal && s.workPlan[i] && s.workPlan[i]!=l.proposal) return Feeling::Confused;
        return bond.trust>.18 || l.tone>0?Feeling::Agree:Feeling::Neutral;
    }
    if(c=="dislike") return Feeling::Disapprove;
    if(c=="disagree" || c.starts_with("Counter")) return Feeling::Disagree;
    if(l.tone<0) return Feeling::Disagree;
    if(c.starts_with("ask")) return Feeling::Confused;
    if(l.proposal || l.ballot || (s.workPlan[i] && c==s.duty(s.workPlan[i])) ||
       c.starts_with("order") || c.starts_with("lead") || c.starts_with("tell")) return Feeling::Explain;
    // Legacy unstructured speech hints only. Resolve once per line, outside the pose sampler.
    if(c!="say" && c!="reply" && !c.empty()) return Feeling::Neutral;
    const auto words=Clearing::Storm::foldedSpeech(l.words);
    auto says=[&](const char* w){return words.find(w)!=std::string::npos;};
    if(says("afraid") || says("danger") || says("scared")) return Feeling::Fear;
    if(says("angry") || says("furious")) return Feeling::Anger;
    if(says("really?") || says("can'tbelieve") || says("impossible")) return Feeling::Disbelief;
    if(says("worried") || says("careful") || says("areyouokay")) return Feeling::Concern;
    if(says("unacceptable")) return Feeling::Disapprove;
    if(p.joy>.65 || says("thanks") || says("great!")) return Feeling::Happy;
    if(p.mood<.2 || says("sorry")) return Feeling::Sad;
    if(says("?")) return Feeling::Confused;
    return Feeling::Neutral;
}

struct Beat {
    int session=-1,turn=-1,variant=-1;
    double at=0,length=0;
    Feeling mood=Feeling::Neutral;
    void start(int scene,int line,int id,double clock,double duration,double delay){
        if(session==scene && turn==line) return;
        session=scene; turn=line;
        int choice=(id*7+line*5+scene)%3;
        variant=(choice==variant)?(choice+1)%3:choice;
        at=clock+delay;
        length=duration;
    }
};
struct Stride {
    double cycles=0;
    void advance(double distance,double length,double dt,int rate){
        if(rate && dt>0) cycles+=std::min(distance/length,dt*(rate==1?3.:2.2));
    }
};
}
