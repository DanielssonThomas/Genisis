#include "../Source/Genisis/Storm.h"
#include <cassert>
#include <cstdio>
int main(){
    Storm beds;
    auto& owner=beds.people[0];
    auto& guest=beds.people[1];
    guest.bed=0;
    owner.guest=1;
    guest.pos=owner.site;
    guest.task=Clearing::Sleep;
    assert(!beds.covered(1));
    owner.work=180;
    assert(beds.covered(1));
    assert(!beds.covered(2));
    beds.time=beds.start;
    guest.tired=.8;
    beds.step();
    assert(guest.wet==0 && guest.tired<.8);
    Storm emergency;
    emergency.people[0].task=Clearing::Build;
    emergency.people[0].hunger=1.1;
    emergency.step();
    assert(emergency.people[0].task==Clearing::Eat);
 for(int mode=0;mode<3;mode++){
    Storm s(731,true);
    assert(s.people.size()==8);
    for(auto& p:s.people) assert(!p.load && !p.wood && !p.seen);
    assert(!s.people[0].known.any());
    for(auto& p:s.people){
        for(auto point:s.resources) assert(p.pos.distance(point)<=26);
    }
    if(mode==1) for(auto& p:s.people) p.social=0;
    if(mode==2) for(auto& p:s.people) p.social=1;
    if(mode==2){
        Storm trial=s;
        while(!trial.pairs && trial.time<200){
            trial.step();
            for(auto& p:trial.people) if(p.task==Clearing::Carry && p.source>=0){
                int source=p.source;
                auto tree=trial.trees[source];
                auto origin=tree.pos;
                int remaining=tree.stock;
                trial.people[p.partner].tired=1;
                trial.step();
                assert(trial.trees[source].owner<0 && trial.trees[source].pos.distance(origin)<.01 && trial.trees[source].stock==remaining && trial.trees.back().pos.distance(p.pos)<.01 && trial.trees.back().stock==3 && !p.load);
                goto checked;
            }
        }
        assert(false);
    }
    checked:
    for(int t=0;t<720;t++){
        auto before=s.people[3].task;
        s.step();
        auto& d=s.people[3];
        if(!mode && before!=d.task && (t<60 || t==599))
            printf("D %d %s %s bed=%d helped=%d at=%d trust=%.2f\n",s.time,d.reason.c_str(),d.last.c_str(),d.bed,d.helped,d.helpedAt,d.trust);
        int stock=0;
        for(auto& tree:s.trees) stock+=tree.stock;
        for(int i=0;i<8;i++){
            auto& p=s.people[i];
            stock+=p.load+p.wood;
            if(p.bed>=0) assert(s.people[p.bed].guest==i);
            if(p.guest>=0) assert(s.people[p.guest].bed==i);
            if(p.source>=0) assert(s.trees[p.source].owner==i);
            assert(p.wood<=6);
        }
        assert(stock==540);
        if(mode==0 && t==359) assert(s.roofs()>0 && s.roofs()<8 && s.people[0].wet>.5);
        if(t%60==59) printf("%d %d roofs %d carries %d wet %.2f memory %d\n",mode,t+1,s.roofs(),s.pairs,s.people[0].wet,s.people[0].memory);
    }
    assert(s.mud>0 && s.mud<.5 && !s.rain());
    assert(s.roofs() && s.people[0].memory);
    if(mode==1) assert(!s.pairs);
    if(mode==2){
        assert(s.pairs);
        bool recalled=false;
        for(auto& p:s.people) recalled |= p.helped>=0 && p.helpedAt>0 && p.helpedAt<600;
        assert(recalled);
    }
 }
}
