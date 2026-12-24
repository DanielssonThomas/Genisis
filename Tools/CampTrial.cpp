#include "../Source/Genisis/Storm.h"
#include <cstdio>
#include <cassert>
using namespace Clearing;
int main(){
    for(int count:{1,8,30}){
        Storm s(731,false,count,Marsh);
        s.stormNow();
        for(int tick=1;tick<=1200;tick++){
            s.step();
            if(tick==600){
                auto checkpoint=s.snapshot();
                Storm test;
                assert(test.restore(checkpoint));
                assert(test.snapshot()==checkpoint);
                test.step();
                Storm expected=s;expected.step();
                assert(test.snapshot()==expected.snapshot());
            }
        }
        int changes=0,learning=0,jobs=0,detours=0,teaching=0;
        for(auto& p:s.people){
            changes+=int(p.furniture.count());
            learning+=int(p.skills.count())-1;
            jobs+=p.job.type>=0;
            detours+=p.detours;
            for(int k=1;k<TechniqueCount;k++) teaching+=p.skills[k] && p.teacher[k]>=0;
        }
        printf("%d people / %d roofs / %d pairs / %d personal unlocks / %d furnishings / %d active tasks / %d diversions / %d agreements / %d supervised\n",s.size(),s.roofs(),s.pairs,learning,changes,jobs,detours,int(s.agreements.size()),teaching);
        assert(s.roofs()>0 && learning>0 && detours>0);
        if(count==30){
            auto& a=s.people[0];
            printf("A detours %d wet %.2f injuries %d worked %d story %zu\n",a.detours,a.wet,a.injury,a.work,a.story.size());
            for(auto& event:s.agreements) if(event.kind==Ask && event.outcome==1){
                auto& helper=s.people[event.to];
                assert(helper.memory>0);
                printf("Event %d completed %d / %d delivered to %d / stance %.2f remembered %d\n",event.id,event.finished,event.to+1,event.from+1,helper.assist(event.from),helper.helpedAt);
                break;
            }
        }
    }
}
