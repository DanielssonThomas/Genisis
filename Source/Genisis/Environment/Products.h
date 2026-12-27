#pragma once
#include "Ground.h"
#include "Timber.h"

namespace Clearing {
struct TimberSpec {
    const char *name,*use;
    double hardness,effort,quality,durability;
    int yield,renew;
};
inline const TimberSpec& timber(Wood species){
    static constexpr TimberSpec kinds[]={
        {"Oak","Durable beams",.91,.92,.95,.96,9,2700},
        {"Spruce","Straight frames",.58,.53,.80,.69,8,1580},
        {"Birch","Light craft",.49,.42,.71,.55,6,1080},
        {"Willow","Flexible weave",.28,.25,.58,.35,5,780},
        {"Unsorted","General timber",.5,.5,.75,.70,6,0}
    };
    return kinds[species];
}
inline Wood woodAt(const GroundAssessment& g,double draw){
    if(g.moisture>.62 && draw<.86) return Willow;
    if(draw<.16+.38*g.stone+.22*g.drainage) return Spruce;
    if(draw>.64+.17*g.canopy) return Birch;
    return Oak;
}
enum Product { Berries, Reeds, Herbs, Fungi, ProductCount };
struct CropSpec {
    const char *name,*use;
    int capacity,interval,flush=1;
};
inline constexpr CropSpec crops[]={
    {"Berries","Fresh food",36,10,5},{"Reeds","Fibre",20,12},
    {"Herbs","Restorative greens",3,130},{"Fungi","Woodland food",4,90}
};
struct Growth {
    int units=0,ready=0;
    bool take(int now,int interval,int count=1){
        if(units<count) return false;
        units-=count;
        if(!ready) ready=now+interval;
        return true;
    }
    bool grow(int now,int capacity,int interval,int flush=1){
        if(!ready || now<ready) return false;
        units=std::min(capacity,units+flush);
        ready=units<capacity?now+interval:0;
        return true;
    }
};
}
