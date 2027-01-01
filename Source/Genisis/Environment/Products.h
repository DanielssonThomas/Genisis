#pragma once
#include "Ground.h"
#include "Timber.h"

namespace Clearing {
inline constexpr int allSeasons=15;
constexpr int seasonIndex(int now,int year){
    return (now%year)*4/year;
}
constexpr bool growsIn(int mask,int now,int year){
    return (mask & (1<<seasonIndex(now,year)))!=0;
}
struct TimberSpec {
    const char *name,*use;
    double hardness,effort,quality,durability;
    int yield,renew;
    Habitat habitat=Habitat::Meadow;
    int seasonMask=allSeasons;
};
inline constexpr TimberSpec timberKinds[]={
    {"Oak","Durable beams",.91,.92,.95,.96,9,2700,Habitat::Woodland},
    {"Spruce","Straight frames",.58,.53,.80,.69,8,1580,Habitat::Upland},
    {"Birch","Light craft",.49,.42,.71,.55,6,1080},
    {"Willow","Flexible weave",.28,.25,.58,.35,5,780,Habitat::Shore},
    {"Unsorted","General timber",.5,.5,.75,.70,6,0}
};
inline constexpr const TimberSpec& timber(Wood species){
    return timberKinds[species];
}
inline Wood woodAt(const GroundAssessment& g,double draw){
    if(g.moisture>.62 && draw<.86) return Willow;
    if(draw<.16+.38*g.stone+.22*g.drainage) return Spruce;
    if(draw>.64+.17*g.canopy) return Birch;
    return Oak;
}
// Product indexes the four persistent sites. Species IDs travel with a
// harvest and never encode a settler's experience or assessment of safety.
// Only wild products index site arrays. Garden crops grow on tended plots.
enum Product { Berries=0, Reeds=1, Herbs=2, Fungi=3, ProductCount, CultivatedPulses, CultivatedRoots };
enum class PlantSpecies : int {
    Unknown=0, Blackberry=1, Bilberry=2, Lingonberry=3, Cloudberry=4,
    CommonReed=5, Yarrow=6, Embercap=7, Pea=8, Turnip=9, Taro=10, Bean=11, Mossbell=12,
    Apple=13, Plum=14, Coconut=15, Banana=16, Mango=17, Count
};
enum class Preparation { Fresh, Fibre, Restorative, WoodlandFood, Unknown, FireCooked, Dried, Smoked, Stewed };
struct CropSpec {
    const char *name,*use;
    int capacity,interval,flush=1;
    Product product=Berries;
    Habitat habitat=Habitat::Meadow;
    int seasonMask=allSeasons; // Four quarters of a settlement year, spring first.
    Preparation preparation=Preparation::Fresh;
    int yield=1; // Maximum units per visit, including the first serving.
    constexpr bool valid() const {
        return name && *name && use && *use && capacity>0 && interval>0 && flush>0 &&
               flush<=capacity && yield>0 && yield<=capacity && seasonMask>0 && seasonMask<=allSeasons &&
               habitat>=Habitat::Meadow && habitat<=Habitat::Upland &&
               ((product==Berries && preparation==Preparation::Fresh) ||
                (product==Reeds && preparation==Preparation::Fibre) ||
                (product==Herbs && preparation==Preparation::Restorative) ||
                (product==Fungi && preparation==Preparation::WoodlandFood) ||
                ((product==CultivatedPulses || product==CultivatedRoots) && preparation==Preparation::Fresh));
    }
};
// Historical sites retain their original stock and renewal rules.
inline constexpr CropSpec crops[]={
    {"Berries","Fresh food",36,10,5,Berries,Habitat::Meadow,allSeasons,Preparation::Fresh,6},
    {"Reeds","Fibre",20,12,1,Reeds,Habitat::Shore,allSeasons,Preparation::Fibre,4},
    {"Herbs","Restorative greens",3,130,1,Herbs,Habitat::Meadow,allSeasons,Preparation::Restorative},
    {"Fungi","Woodland food",4,90,1,Fungi,Habitat::Woodland,allSeasons,Preparation::WoodlandFood}
};
inline constexpr CropSpec plantKinds[]={
    {"Blackberry","Fresh food",36,10,5,Berries,Habitat::Meadow,7,Preparation::Fresh,6},
    {"Bilberry","Fresh food",36,10,5,Berries,Habitat::Woodland,3,Preparation::Fresh,6},
    {"Lingonberry","Fresh food",36,10,5,Berries,Habitat::Upland,7,Preparation::Fresh,6},
    {"Cloudberry","Fresh food",36,10,5,Berries,Habitat::Shore,3,Preparation::Fresh,6},
    {"Common reed","Fibre",20,12,1,Reeds,Habitat::Shore,allSeasons,Preparation::Fibre,4},
    {"Yarrow","Restorative greens",3,130,1,Herbs,Habitat::Meadow,7,Preparation::Restorative},
    {"Embercap","Woodland food",4,90,1,Fungi,Habitat::Woodland,5,Preparation::WoodlandFood},
    {"Peas","Garden pulses",3,180,1,CultivatedPulses,Habitat::Meadow,7,Preparation::Fresh,3},
    {"Turnips","Garden roots",2,180,1,CultivatedRoots,Habitat::Meadow,7,Preparation::Fresh,2},
    {"Taro","Garden roots",3,210,1,CultivatedRoots,Habitat::Shore,3,Preparation::Fresh,3},
    {"Beans","Garden pulses",2,210,1,CultivatedPulses,Habitat::Shore,3,Preparation::Fresh,2},
    {"Mossbell","Woodland food",4,90,1,Fungi,Habitat::Meadow,5,Preparation::WoodlandFood},
    {"Apple","Orchard fruit",8,100,2,Berries,Habitat::Woodland,4,Preparation::Fresh,3},
    {"Plum","Orchard fruit",6,80,2,Berries,Habitat::Meadow,3,Preparation::Fresh,3},
    {"Coconut","Palm fruit",5,160,1,Berries,Habitat::Shore,allSeasons,Preparation::Fresh,2},
    {"Banana","Bunch fruit",12,120,4,Berries,Habitat::Meadow,7,Preparation::Fresh,4},
    {"Mango","Canopy fruit",9,130,3,Berries,Habitat::Woodland,3,Preparation::Fresh,3}
};
constexpr const CropSpec& plantSpec(PlantSpecies id){
    return plantKinds[int(id)-1];
}
static_assert([]{
    if(sizeof(plantKinds)/sizeof(*plantKinds)!=int(PlantSpecies::Count)-1) return false;
    for(auto& plant:plantKinds) if(!plant.valid()) return false;
    for(int k=0;k<ProductCount;++k) if(!crops[k].valid() || crops[k].product!=k) return false;
    for(int k=0;k<Unsorted;++k){
        auto& type=timber(Wood(k));
        if(!type.name || !*type.name || type.yield<=0 || type.renew<type.yield ||
           type.seasonMask<=0 || type.seasonMask>allSeasons ||
           type.habitat<Habitat::Meadow || type.habitat>Habitat::Upland) return false;
    }
    return true;
}());
// Stable lot IDs follow catalogue order. Append new waters to keep old IDs.
struct FishSpec {
    const char* name;
    int capacity,interval,seasonMask,practice,shelfLife;
};
inline constexpr FishSpec fishKinds[]={
    {"Lake perch",6,180,7,2,480},
    {"Brown trout",4,240,5,4,420},
    {"Sea bass",5,210,7,3,450}
};
inline constexpr int coastBank=2;
inline constexpr int fishCount=int(std::size(fishKinds));
inline constexpr int castingLimit=std::max(fishKinds[0].practice,fishKinds[1].practice);
struct Growth {
    int units=0,ready=0;
    bool take(int now,int interval,int count=1){
        if(count<=0 || units<count) return false;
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
