#include "../Source/Genisis/Storm.h"
#include <cassert>
#include <cstdio>
int main(){
 for(int mode=0;mode<3;mode++){
    Storm s(731,true);
    assert(s.people.size()==8);
    for(auto& p:s.people) assert(!p.load && !p.wood && !p.seen);
    if(mode==1) for(auto& p:s.people) p.social=0;
    if(mode==2) for(auto& p:s.people) p.social=1;
    if(mode==2){
        Storm trial=s;
        while(!trial.pairs && trial.time<200){
            trial.step();
            for(auto& p:trial.people) if(p.task==Clearing::Carry && p.source>=0){
                auto& tree=trial.trees[p.source];
                trial.people[p.partner].tired=1;
                trial.step();
                assert(tree.owner<0 && tree.pos.distance(p.pos)<.01 && !p.load);
                goto checked;
            }
        }
        assert(false);
    }
    checked:
    for(int t=0;t<720;t++){
        s.step();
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




