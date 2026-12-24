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
    for(int i=0;i<=10000;i++){
        if(i){
            world.time++;
            p.remember(i%2?"Cut reeds":"Carry reeds");
            world.decision(0,"Rules",p.story.back());
        }
        if(i==0 || i==1000 || i==10000)
            std::cout<<i<<" actions story="<<p.story.size()<<" events="<<world.events.size()
                     <<" bytes="<<world.snapshot().size()<<" prompt="<<world.options(0).size()<<std::endl;
    }
    Storm restored;
    if(!restored.restore(world.snapshot()) || restored.snapshot()!=world.snapshot() ||
       restored.people[0].obligation!=open || restored.people[0].ties[1].breach!=cause ||
       world.events.size()>1024 || world.snapshot().find("Obsolete task")!=std::string::npos) return 1;
}
