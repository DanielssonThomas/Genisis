#pragma once
#include "../Storm.h"

namespace CampUI {
// The observer cycles roster slots. Person IDs and council membership belong
// to the simulation, including when a new resident joins while following.
inline int cycleResident(const Clearing::Storm& world,int selected,int direction){
    return (selected+world.size()+direction)%world.size();
}

inline bool distantTimber(const Clearing::Storm& world,const Clearing::Person& resident){
    const int source=resident.journey.source;
    return source>=0 && source<int(world.trees.size()) &&
        world.trees[source].pos.distance(resident.site)>Clearing::Storm::sightRange;
}
}
