#include "../Source/Genisis/Storm.h"
#include <iostream>
using namespace Clearing;
int main(){
    {
        Storm sample(731,false,30),copy;
        auto& ledger=sample.usage;
        if(ledger.usedSubscription || ledger.lifetime.total() || ledger.on(1).total()) return 40;
        for(int i=0;i<30;i++) ledger.add(i,i,i+1,false,-1);
        if(ledger.usedSubscription || ledger.lifetime.local!=465 || ledger.on(15).total()) return 41;
        ledger.add(29,29,75,true,.125);
        if(!copy.restore(sample.snapshot())) return 42;
        auto& restored=copy.usage;
        if(!restored.usedSubscription || restored.missingPrice || restored.dollars!=.125 ||
           restored.lifetime.total()!=540 || restored.bySettler[29]!=105) return 43;
        long long period=0;
        for(int day=16;day<=29;day++) period+=restored.on(day).total();
        if(period!=404 || restored.on(29).subscription!=75 || restored.on(30).total()) return 44;
    }
    {
        Storm sample(731,false,2),copy;
        auto& person=sample.people[0];
        person.hunger=person.thirst=person.tired=0;
        if(sample.satisfied(0)) return 20;
        person.sleptWell=true;
        if(!sample.satisfied(0)) return 21;
        person.injury=1;
        if(sample.satisfied(0)) return 22;
        person.injury=0;person.thirst=.25;
        if(sample.satisfied(0)) return 23;
        sample.people[1].skills.set(Bucket);
        if(sample.knowledge().count()!=2) return 24;
        sample.usage.add(0,0,500,false,-1);
        sample.usage.add(14,1,300,true,.012);
        sample.usage.add(14,1,100,true,-1);
        if(!copy.restore(sample.snapshot()) || copy.usage.lifetime.total()!=900 ||
           copy.usage.on(0).total() || copy.usage.on(14).subscription!=400 ||
           copy.usage.bySettler[1]!=400 || !copy.usage.missingPrice || copy.usage.dollars!=.012 ||
           !copy.people[0].sleptWell) return 25;
    }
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
