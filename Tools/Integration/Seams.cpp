// Deliberately controlled boundary cases. See Lifecycle.cpp for ordinary play.
#include "../../Source/Genisis/Motion/Intent.h"
#include <iostream>
#include <cassert>
using namespace Clearing;
namespace C=Clearing::Construction;

static Storm lot(int count=1){
    Storm s(97,false,count);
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
    for(int design=0;design<C::Designs;++design) for(int turn=0;turn<4;++turn){
        p.project.design=design;p.project.orientation=turn;
        p.pos=p.project.entry(p.site);
        p.wood=6;
        for(int work:{1,13,31,55,79,115,144,170}){
            p.work=work;
            auto k=C::stage(work);
            auto anchor=s.constructionAnchor(0);
            auto action=Motion::work(s,0);
            assert(anchor.active && anchor.phase==k && anchor.height>0 && anchor.effort>0);
            assert(anchor.outward.distance(p.project.out())<.001);
            if(k==C::Walls){
                auto contact=design==C::Bough?p.project.local(p.site,1.09,1.26):p.project.local(p.site,1.07,.54);
                assert(action==Motion::Action::Hammer && anchor.contact.distance(contact)<.005);
                p.tool=false;
                assert(Motion::work(s,0)!=Motion::Action::Hammer);
                p.tool=true;
            }else assert(action==Motion::Action::Craft || action==Motion::Action::Tend);
        }
        p.work=180;p.task=Think;p.job={100+Rack,-1,0,9};
        assert(s.constructionAnchor(0).active && Motion::work(s,0)!=Motion::Action::Idle);
        p.job={};p.task=Build;
        assert(!s.constructionAnchor(0).active);
    }
    return true;
}
static void builderDuringWait(){
    auto s=lot(2);
    auto& p=s.people[0];
    p.project.design=C::Bough;
    p.pos=p.project.entry(p.site);
    p.task=Build;
    p.wood=6;
    assert(s.constructionAnchor(0).active && Motion::work(s,0)!=Motion::Action::Idle);

    auto committed=s;
    committed.beasts={{{p.pos.x+1,p.pos.y},Storm::Bear}};
    committed.beginEncounter(0,0,-1);
    assert(committed.committedToTurn(0) && !committed.constructionAnchor(0).active);
    assert(Motion::work(committed,0)==Motion::Action::Guard);

    s.people[1].pos={100,0};
    s.people[1].hunger=s.people[1].thirst=s.people[1].tired=.1;
    s.controlled[1]=true;
    s.beasts={{{101,0},Storm::Bear}};
    s.beginEncounter(1,0,-1);
    assert(s.turnActor()==1 && !s.committedToTurn(0));
    const auto start=s.time;
    s.step();
    assert(s.time==start && !p.work && !p.project.fraction);

    s.waiting[1]=true;
    for(int tick=1;tick<=4;++tick){
        s.step();
        assert(s.time==start+tick && s.turnActor()==1 && s.waiting[1]);
    }
    assert(p.work>0);
    assert(s.constructionAnchor(0).active);
    assert(Motion::work(s,0)!=Motion::Action::Idle);
}
static bool originalStand(){
    Storm s(731,false,8,Forest,false,1),copy;
    // A valid historical list can predate today's bank clearance. Restore
    // keeps the exact position and stock, even if a fresh generator would move it.
    s.trees[3].pos={-21,4};
    Record old;
    old.data<<"Genisis 2 17 0 0 ";
    s.archive(old,17);
    if(!copy.restore(old.data.str()+" EndOfCamp") || copy.snapshot()!=s.snapshot()){
        std::cerr<<"Stand moved during historical reload\n";
        return false;
    }
    return true;
}
int main(){
    builderDuringWait();
    const bool wood=provenance(),room=protection(),original=originalStand(),action=intent();
    if(!(wood && room && original && action)) return 1;
    std::cout<<"Seams PASS species on interrupted haul, evacuation, anchor invalidation\n";
}
