// Deliberately controlled boundary cases. See Lifecycle.cpp for ordinary play.
#include "../../Source/Genisis/Motion/Intent.h"
#include <iostream>
#include <cassert>
using namespace Clearing;
namespace C=Clearing::Construction;

static Storm lot(){
    Storm s(97,false,1);
    s.settle();
    s.turns=0;
    s.beasts.clear();
    auto& p=s.people.front();
    p.thirst=p.hunger=p.tired=p.wet=p.cold=0;
    p.project.design=C::Byre;
    p.site={8,8};
    p.pos=p.project.entry(p.site);
    p.strength=80;
    p.known.set();
    p.task=Think;
    return s;
}
static bool provenance(){
    for(Wood type:{Willow,Spruce,Birch,Oak}){
        auto s=lot();
        auto& p=s.people.front();
        auto& t=s.trees.front();
        t.species=type;t.stock=3;t.ready=0;t.owner=0;
        p.pos=t.pos;p.task=Gather;p.source=0;
        s.step();
        assert(p.load==1 && t.stock==2 && t.owner<0 && p.task==Deliver);
        Storm copy;
        assert(copy.restore(s.snapshot()) && copy.snapshot()==s.snapshot());
        copy.release(0);
        auto& drop=copy.trees.back();
        if(drop.species!=type || drop.stock!=1 || drop.ready){
            std::cerr<<"Dropped "<<timber(type).name<<" became "<<timber(drop.species).name<<'\n';
            return false;
        }
        assert(!copy.people.front().load && copy.trees.front().stock==2);

        // A successful delivery reaches the pile before it is abandoned.
        p.pos=p.project.pile(p.site);
        s.step();
        assert(p.wood==1 && !p.load && s.materials(0).loose==1);
        assert(copy.restore(s.snapshot()) && copy.snapshot()==s.snapshot());
        copy.retireSite(0,false);
        assert(copy.trees.back().species==type && copy.trees.back().stock==1);
        assert(!copy.people.front().wood && copy.trees.front().stock==2);
        auto count=copy.trees.size();
        copy.retireSite(0,false);
        assert(copy.trees.size()==count);
    }
    return true;
}
static bool protection(){
    auto s=lot();
    auto& p=s.people.front();
    p.work=180;p.wood=6;p.wet=.6;p.cold=.55;p.tired=.6;p.task=Sleep;
    s.stormNow();
    auto good=s.exposureAt(0);
    p.work=151;
    auto partial=s.exposureAt(0);
    assert(!s.shelter(0).capacity && s.place(0)<0 && partial.cover>0 &&
           partial.cover<good.cover && partial.soaking>good.soaking);
    p.work=180;
    p.project.condition=.43;
    auto worn=s.exposureAt(0);
    p.project.condition=.22;p.furniture.set(Hearth);
    auto unsafe=s.exposureAt(0);
    auto shelter=s.shelter(0);
    if(s.covered(0) || s.place(0)>=0 || unsafe.heat || unsafe.cover ||
       shelter.protection || shelter.insulation || shelter.enclosure || shelter.capacity ||
       good.soaking>=worn.soaking || worn.soaking>=unsafe.soaking || good.felt<=worn.felt){
        std::cerr<<"Evacuated dwelling still provides shelter or a hearth, heat="<<unsafe.heat
                 <<" insulation="<<shelter.insulation<<" enclosure="<<shelter.enclosure<<'\n';
        return false;
    }
    s.retireSite(0,true);
    auto collapsed=s.exposureAt(0);
    assert(!s.covered(0) && !s.shelter(0).capacity && !collapsed.cover && !collapsed.heat);
    return true;
}
static bool intent(){
    auto s=lot();
    auto& p=s.people.front();
    p.task=Build;p.tool=true;p.wood=4;p.work=115;
    auto a=s.constructionAnchor(0);
    assert(a.active && a.phase==C::Walls && a.tool==C::Tool::Axe);
    if(Motion::work(s,0)==Motion::Action::Idle) return false;
    p.pos={1,1};
    if(s.constructionAnchor(0).active || Motion::work(s,0)!=Motion::Action::Idle){
        std::cerr<<"Inactive construction anchor still produces work\n";return false;
    }
    return true;
}
int main(){
    const bool wood=provenance(),room=protection(),action=intent();
    if(!(wood && room && action)) return 1;
    std::cout<<"Seams PASS species on interrupted haul, evacuation, anchor invalidation\n";
}
