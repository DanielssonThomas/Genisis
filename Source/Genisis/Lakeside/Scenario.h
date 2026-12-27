#pragma once
#include "../Storm.h"

namespace Clearing::Lakeside {
inline constexpr Point Meeting{-12.45,3.2};
inline Storm opening(int time=360){
    Storm s(731,false,2,Forest,false,1);
    s.settle();
    s.explored.set();
    s.time=time;
    s.start=605;
    s.end=699;
    s.bankStone=Storm::Shelves*Storm::ShelfUnits+Storm::Loose;
    s.resources[Storm::StoneNode]={-9.3,4.85};
    s.resources[3]={-16.4,1.3};
    auto& a=s.people[0];
    auto& b=s.people[1];
    a.pos={-11.84,3.2}; b.pos={-13.06,3.2};
    a.site={-8.8,-1.7}; b.site={-4.2,-4.6};
    a.wood=5;
    a.style=1; b.style=0;
    a.female=true; b.female=false;
    a.known.set(0); b.social=.74;
    for(int k=0;k<2;k++){
        s.tickStart[k]=s.people[k].pos;
        s.facing[k]=k?.53:2.61;
    }
    for(int k=2;k<90;k++) if(s.trees[k].pos.distance(Meeting)<8) s.trees[k].pos={double(k),-25.};
    s.trees[0].pos={-14.6,-1.25};
    s.trees[1].pos={-7.3,7.3};
    s.rebuild();
    s.beasts={{Point{-12.54,3.97},Storm::Hare}};
    s.delegateWork(0,2,0,0,"I'll get water from the lake. Could you gather wood for the shelter?",1);
    return s;
}
}
