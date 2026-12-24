#include "../Source/Genisis/Storm.h"
#include <iostream>
using namespace Clearing;
int main(){
    Storm world(731,false,2);
    auto& p=world.people[0];
    world.observe(p);
    world.interact(0,1,Broken);
    int cause=p.ties[1].breach;
    p.obligation=world.promise(0,1,Ask);
    p.remember("Obsolete task");
    int open=p.obligation;
    size_t plateau=0,prompt=0;
    for(int i=0;i<=10000;i++){
        if(i){
            world.time++;
            p.remember(i%2?"Cut reeds":"Carry reeds");
            world.decision(0,"Rules",p.story.back());
        }
        if(i==1000){plateau=world.snapshot().size();prompt=world.options(0).size();}
        if(i==0 || i==12 || i==1000 || i==10000)
            std::cout<<i<<" actions story="<<p.story.size()<<" events="<<world.events.size()
                     <<" bytes="<<world.snapshot().size()<<" prompt="<<world.options(0).size()<<std::endl;
    }
    Storm restored;
    if(!restored.restore(world.snapshot()) || restored.snapshot()!=world.snapshot() ||
       restored.people[0].obligation!=open || restored.people[0].ties[1].breach!=cause ||
       world.events.size()>960 || world.snapshot().size()>plateau+2048 || world.options(0).size()!=prompt ||
       p.story.size()!=12 || world.decisions!=10000 || p.skills.count()!=1 ||
       world.options(0).find("Obsolete task")!=std::string::npos || world.snapshot().find("Obsolete task")!=std::string::npos) return 1;
    // Churn unrelated resolved facts until the breach has left even the recent bond list.
    for(int i=0;i<10000;i++){
        world.time++;
        if(!world.interact(0,1,Kept)) return 2;
    }
    std::cout<<"After 10000 more interactions: "<<world.agreements.size()<<" compact facts, "
             <<world.snapshot().size()<<" bytes\n";
    if(world.agreements.size()>1200 || !restored.restore(world.snapshot()) ||
       !restored.fact(open) || restored.fact(open)->outcome || !restored.fact(cause) ||
       restored.fact(cause)->kind!=Broken || restored.people[0].ties[1].breach!=cause) return 3;
    restored.closePromise(0,1);
    if(restored.fact(open)->outcome!=1) return 4;
    for(int phase=0;phase<=5;phase++){
        Storm split(97,false,30,Marsh),control=split;
        for(int j=0;j<phase;j++) split.sense();
        if(!restored.restore(split.snapshot())) return 5;
        restored.step();
        control.step();
        if(restored.snapshot()!=control.snapshot()) return 6;
    }
    std::cout<<"PASS rotation, protected facts, phase reload\n";
}
