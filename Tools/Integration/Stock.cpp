// Track every unit in a six-board shell and a separate construction kit.
// The controlled positions skip travel. All debits use normal transactions.
#include "Storm.h"
#include <cassert>
#include <iostream>
using namespace Clearing;
namespace C=Clearing::Construction;

static Storm lot(){
    Storm s(97,false,1);
    s.settle();
    s.turns=0;s.beasts.clear();
    auto& p=s.people[0];
    p.project.design=C::Byre;p.site={8,8};
    p.task=Think;p.strength=80;p.thirst=p.hunger=p.wet=p.tired=p.cold=0;
    p.skills.reset(StoneAxe);p.tool=false;
    p.known.set();p.discovered={0};p.discoveredMask.assign(s.trees.size(),false);p.discoveredMask[0]=true;
    s.trees[0]={{10,0},6,-1,Oak,0};
    s.rebuild();
    return s;
}

static void reload(const Storm& original){
    Storm before=original,copy;
    auto raw=before.snapshot();
    assert(copy.restore(raw) && copy.snapshot()==raw);
    for(int k=0;k<8;++k){before.step();copy.step();}
    assert(before.snapshot()==copy.snapshot());
}

static void fittings(Wood type){
    auto s=lot();
    auto& p=s.people[0];
    p.pack=true;
    s.trees[0].species=type;
    s.trees[0].stock=4;
    for(int i=1;i<=4;i++){
        p.pos=s.trees[0].pos;
        assert(s.study(0,4,0));
        s.step();
        assert(p.sticks==i && s.trees[0].stock==4-i && p.packWood.count[type]==i);
    }
    p.wood=6;p.work=180;
    p.skills.set(Timber);p.skills.set(Rope);p.fibre=2;
    p.pos=p.project.entry(p.site);
    assert(s.upgrade(0,Hut));
    assert(!s.upgrade(0,Hut) && p.sticks==1 && p.packWood.count[type]==1 && p.jobWood.count[type]==3);
    reload(s);
    s.cancelJob(0);
    s.cancelJob(0);
    assert(p.sticks==4 && p.packWood.count[type]==4 && !p.jobWood.count[type] && !p.project.fitted);
    assert(s.upgrade(0,Hut));
    for(int k=0;k<32 && p.job.type>=0;++k) s.advanceJob(0);
    assert(p.house==Hut && p.project.fitted==3 && p.project.fittings.count[type]==3 && !p.jobWood.count[type]);
    p.project.condition=.61;
    for(int k=0;k<24;++k) s.mend(0);
    assert(p.project.repaired && p.project.fitted==4 && p.project.fittings.count[type]==4 && !p.sticks && !p.packWood.count[type]);
    reload(s);
    auto first=s.trees.size();
    s.retireSite(0,true);
    int known=0,unknown=0;
    for(auto k=first;k<s.trees.size();++k){
        auto t=s.trees[k];
        assert(t.stock>0 && t.stock<=9 && !t.ready && t.owner<0);
        if(t.species==type) known+=t.stock;
        else {assert(t.species==Unsorted);unknown+=t.stock;}
    }
    assert(known==int(4*C::plans[C::Lodge].salvage) && unknown==int(6*C::plans[C::Lodge].salvage));
    assert(!p.project.claimed() && p.project.fittings.valid(0));
    reload(s);
}

static Storm shell(Wood type){
    auto s=lot();
    auto& p=s.people[0];
    s.trees[0].species=type;
    s.trees[0].stock=5;
    p.wood=1;p.deliveries[0]=type;
    int attempts=0;
    while(p.wood<6 && ++attempts<20){
        p.pos=s.trees[0].pos;
        assert(s.reserveDelivery(0,0));p.task=Gather;
        s.step();
        assert(p.task==Deliver && p.cargo==type);
        reload(s);
        p.pos=p.project.pile(p.site);
        s.step();
        assert(!p.load && p.cargo==Unsorted && p.wood+s.trees[0].stock==6);
        for(int k=0;k<p.wood;++k) assert(p.deliveries[k]==type);
    }
    assert(!s.trees[0].stock && p.wood==6);
    p.task=Build;p.pos=p.project.entry(p.site);
    for(int k=0;k<500 && p.work<180;++k) s.advanceBuild(0);
    assert(p.work==180 && s.materials(0).used==6 && !s.materials(0).loose);
    reload(s);
    return s;
}

static void mixed(){
    auto s=lot();
    auto& p=s.people[0];
    p.task=Build;p.wood=6;p.pos=p.project.entry(p.site);
    Wood delivered[]={Willow,Birch,Spruce,Oak,Oak,Spruce};
    std::copy(std::begin(delivered),std::end(delivered),p.deliveries);
    int before=0;
    for(int tick=0;tick<600 && p.work<180;++tick){
        s.advanceBuild(0);
        auto stock=s.materials(0);
        assert(stock.used>=before && stock.used+stock.loose==6);
        if(stock.used!=before){
            for(int j=0;j<stock.used;++j)
                assert(p.deliveries[j]==C::sequence[C::Footing+j].preferred);
            reload(s);
        }
        before=stock.used;
    }
    assert(before==6 && p.work==180);
    auto old=s.trees.size();
    s.retireSite(0,true);
    int recovered[Unsorted+1]{};
    for(auto k=old;k<s.trees.size();++k) recovered[s.trees[k].species]+=s.trees[k].stock;
    assert(recovered[Oak]==1 && recovered[Birch]==1 && recovered[Spruce]==1 &&
           !recovered[Willow] && !recovered[Unsorted]);
    // Unknown inventory stays unknown, even when known and old stock mix.
    p.sticks=5;p.packWood.add(Birch,2);p.packWood.add(Oak,1);
    auto spent=p.spendSticks(2,Oak);
    assert(spent.count[Oak]==1 && spent.count[Birch]==1 && p.packWood.count[Birch]==1);
    p.spendSticks(2);
    assert(p.sticks==1 && p.packWood.valid(0));
}

static void invalid(){
    auto s=lot(),bad=s;
    auto before=s.snapshot();
    auto reject=[&](){assert(!s.restore(bad.snapshot()) && before==s.snapshot());bad=s;};
    bad.people[0].cargo=Oak;reject();
    bad.people[0].deliveries[3]=Spruce;reject();
    bad.people[0].packWood.count[Birch]=-1;reject();
    bad.people[0].jobWood.count[Willow]=1;reject();
    bad.people[0].project.fittings.count[Oak]=2;reject();
    bad.trees[0].species=Unsorted;reject();
    bad.trees[0].species=Wood(88);reject();
}

int main(){
    for(Wood type:{Oak,Spruce,Birch,Willow}){fittings(type);shell(type);}
    auto oak=shell(Oak),willow=shell(Willow);
    for(auto* world:{&oak,&willow}){
        auto& a=world->people[0].project;
        a.condition=1;a.defects=0;a.risk=.3;
        world->time=30;
        world->inspectStructure(0);
    }
    assert(oak.people[0].project.condition>willow.people[0].project.condition);
    invalid();mixed();
    std::cout<<"Stock PASS four species, staged and fitted timber, debit, refund, mending, salvage, wear, corrupt receipt rejection\n";
}
