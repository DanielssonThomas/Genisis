#include "../../Source/Genisis/Storm.h"
#include <iostream>
using namespace Clearing;

// Recreate the same snapshot for every candidate, including the rules run.
int main(int argc, char** argv){
    if(argc < 3 || argc > 4) return 1;
    std::string kind=argv[1];
    bool interrupt=kind=="interrupt";
    if(!interrupt && kind!="routine") return 1;
    Storm world(std::stoi(argv[2]),false,1);
    world.settle();
    auto& person=world.people[0];
    person.hunger=.81;
    person.thirst=person.tired=.1;
    person.provisions=1;
    person.foodExpiry=500;
    if(interrupt){
        person.task=Walk;
        person.reason="Searching for timber";
        world.destination[0]=world.waypoint(0,0);
    }
    if(!world.boundary(0) || world.reconsider(0)!=interrupt) return 2;
    auto prompt=world.options(0);
    auto menu=world.menu(0);
    if(argc==3){
        std::cout<<prompt<<"\n";
        for(auto& choice:menu) std::cout<<choice.token()<<"\n";
        return 0;
    }
    std::string token=argv[3];
    if(token=="offline"){
        world.controlled.fill(false);
        world.step();
        if(world.time!=1 || world.modelDecisions || world.reconsider(0) || person.hunger!=0) return 3;
        std::cout<<"hunger "<<person.hunger<<" models "<<world.modelDecisions<<"\n";
        return 0;
    }
    for(auto& choice:menu){
        if(choice.token()!=token) continue;
        world.controlled[0]=true;
        if(!world.commit(0,choice,prompt)) return 4;
        std::cout<<(person.task==Eat?"eat":"other")<<"\n";
        return 0;
    }
    return 4;
}
