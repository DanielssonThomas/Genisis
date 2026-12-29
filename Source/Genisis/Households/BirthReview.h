#pragma once
#include "GestationReview.h"

namespace Clearing::Households {
// Reuse the same family, shelter and care actions as the offline replay.
inline bool siblingOpening(Storm& s){
    if(!familyOpening(s)) return false;
    const int home=s.household(0)->id;
    const int start=s.time;
    const int record=RosterReadLimit+1;
    auto due=[&](){
        if(!s.tryFamily(0,2,true,true,0,0)) return false;
        int count=s.size();
        s.time+=3*Storm::gestationStageSeconds-1;
        s.reviewFamilies();
        s.controlledBirths=true;
        s.step();
        s.controlledBirths=false;
        return s.size()==count+1 && !s.reservations();
    };
    if(!s.startChildName(home,record,1,3) ||
       !s.proposeName(home,1,{"Ari","Sky"},record) ||
       !s.proposeName(home,3,{"Kit","Oak"},record) ||
       !s.proposeName(home,1,{"Oak","Oak"}) || !due()) return false;
    int first=s.size()-1;
    if(!s.support(first).caregiver || !s.proposeName(home,1,{"Kit","Oak"},record)) return false;
    s.time=start+Storm::yearSeconds-1;
    s.step();
    if(s.restrictedWork(0) || !s.proposeName(home,3,{"Alder","Alder"}) ||
       !s.proposeName(home,1,{"Alder","Alder"})) return false;
    auto& host=s.people[3];
    host.project=s.people[0].project;
    host.project.extension={};
    host.house=Hut;
    host.work=180;
    host.wood=6;
    host.site=s.people[0].site;
    host.pos=s.people[first].pos;
    host.furniture[Roll]=true;
    s.leaveBed(first);
    for(int i:{0,1,2}) s.people[i].consent=false;
    host.consent=true;
    host.task=Think;
    s.controlled.fill(true);
    s.step();
    if(s.guestPlace(first)!=3 || s.support(first).caregiver!=4) return false;
    for(int i:{0,2}) s.people[i].consent=true;
    s.time=start+Storm::yearSeconds+720;
    if(!s.startChildName(home,record+1,1,3) ||
       !s.proposeName(home,1,{"Ari","Alder"},record+1) ||
       !s.proposeName(home,3,{"Ari","Alder"},record+1) || !due()) return false;
    auto save=s.snapshot();
    return s.restore(save) && s.snapshot()==save && s.ageSeconds(first)==9360 &&
        !s.ageSeconds(first+1) && s.support(first).caregiver==4 && s.support(first+1).caregiver &&
        s.support(first+1).caregiver!=4;
}
}
