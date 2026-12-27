// Known starting values for one rules second. Sample the portable climate
// function on the two sides of metabolism. Never advance the comparison copy.
#include "Storm.h"
#include <cassert>
#include <cmath>
#include <iostream>

using namespace Clearing;

static bool close(double a,double b){return std::abs(a-b)<1.e-10;}

static Storm fixture(Task action,Climate weather){
    Storm s(473,false,1);
    s.settle();
    s.beasts.clear();
    s.time=87;
    s.stormNow();s.weather=weather;
    auto& p=s.people[0];
    p.hunger=p.thirst=.05;p.tired=.52;p.cold=.24;p.wet=.26;
    p.task=action;
    p.pos=p.site={8,6};
    p.work=action==Sleep?180:0;
    p.wood=action==Sleep?6:0;
    if(action==Sleep) p.furniture.set(Hearth);
    if(action==Gather){
        p.known.set();p.source=0;
        auto& tree=s.trees[0];
        tree.owner=0;tree.pos=p.pos;tree.stock=3;tree.species=Spruce;tree.ready=0;
        p.skills.reset(StoneAxe);p.tool=false;
    }
    return s;
}

static double oneSecond(Task action,Climate weather,bool collapse=false){
    auto s=fixture(action,weather);
    if(collapse) s.people[0].collapse=2;
    auto comparison=s;
    auto& q=comparison.people[0];
    comparison.advanceWeather();
    const auto climate=comparison.exposureAt(0);
    double cost=climate.fatigue+q.mass()*.000065;
    q.tired+=cost;
    q.wet+=climate.soaking-climate.drying;
    q.cold+=climate.chill;
    const auto rest=comparison.exposureAt(0).recovery;
    double recovered=collapse?.025:action==Rest?.011*rest:action==Sleep?.025*rest:0;
    double cutting=action==Gather?.011*timber(Spruce).effort:0;
    s.step();
    auto& p=s.people[0];
    assert(s.time==88 && close(p.wet,q.wet) && close(p.cold,q.cold));
    assert(close(p.tired,q.tired-recovered+cutting));
    if(collapse) assert(p.collapse==1 && p.task==Rest);
    if(action==Gather) assert(p.load==1 && s.trees[0].stock==2 && p.task==Deliver);
    return p.tired;
}

int main(){
    for(auto climate:{Fair,Shower,Gale,Frost}){
        auto sleep=oneSecond(Sleep,climate);
        auto rest=oneSecond(Rest,climate);
        auto cut=oneSecond(Gather,climate);
        oneSecond(Rest,climate,true);
        assert(sleep<rest && rest<cut);
    }
    Storm talk(473,false,8);
    talk.settle();
    assert(talk.talking());
    auto before=talk.people[0].tired;
    talk.step();
    assert(!talk.time && before==talk.people[0].tired);
    std::cout<<"Fatigue PASS 16 exact deltas for shelter, recovery, collapse, cutting and weather. Conversation held the clock\n";
}
