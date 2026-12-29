#pragma once
#include "ExtensionReview.h"

namespace Clearing::Construction {
inline bool masonryOpening(Storm& s){
    if(!fullHousehold(s)) return false;
    s.controlled.fill(true);
    auto& p=s.people[0];
    p.project.extension={};
    p.task=Think;
    p.skills[Masonry]=p.skills[StoneAxe]=true;
    p.stone=2;
    p.sticks=1;
    return s.commit(0,{"dress-stone",Storm::DressStone},s.options(0));
}
inline bool masonryStage(Storm& s){
    auto& p=s.people[0];
    for(int tick=0;tick<120 && p.job.type>=0;++tick) s.step();
    return p.job.type<0 && !s.modelDecisions;
}
inline bool masonryFitting(Storm& s){
    if(!masonryStage(s)) return false;
    auto& p=s.people[0];
    if(!p.dressedStone || p.stone || p.project.masonry ||
       !s.commit(0,{"fit-masonry",Storm::FitMasonry},s.options(0))) return false;
    for(int tick=0;tick<60 && p.job.remaining>12;++tick) s.step();
    s.controlled.fill(false);
    return p.job.type==Storm::FitMasonry && p.job.remaining==12 && p.sticks==1 && !p.project.masonry;
}
inline bool masonryComplete(Storm& s){
    auto& p=s.people[0];
    return masonryStage(s) && p.project.masonry && !p.dressedStone && !p.sticks && !p.stone;
}
}
