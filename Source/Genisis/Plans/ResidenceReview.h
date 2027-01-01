#pragma once
#include "../Households/CareReview.h"

namespace Clearing::Plans {
// The scout has reached and observed a real vein. The full lodge and its
// invited guest remain behind. No relocation action or lot is scripted.
inline bool workOpening(Storm& s,bool distant,bool withBed=true){
    if(!Households::careOpening(s,distant?Point{78,18}:Point{})) return false;
    auto& owner=s.people[0];
    auto& scout=s.people[2];
    if(withBed){
        if(!s.startExtension(0)) return false;
        owner.project.extension.work=180;
        owner.project.extension.wood=6;
        owner.task=Think;
        if(!s.spareBed(0)) return false;
        s.welcomeGuest(0,2);
    }
    scout.discover(StoneAxe);
    scout.discover(Branches);
    scout.completeTrial(Pack);
    scout.discover(Bucket);
    scout.gatherFood(s.time);
    scout.water=1;
    scout.pos=s.deposits[0].pos;
    s.facing[2]=0;
    s.observe(scout);
    s.controlled.fill(false);
    return s.knowsSeam(scout,0) && s.household(2) && (!withBed || s.place(2)==0);
}
inline bool splitOpening(Storm& s){
    if(!workOpening(s,true)) return false;
    s.people[0].consent=false;
    s.step();
    return s.separateHome(2) && s.residence(2)->choice==Storm::Residence::Village &&
        s.place(2)<0 && s.people[2].site.distance(s.deposits[0].pos)<=Storm::sightRange;
}
}
