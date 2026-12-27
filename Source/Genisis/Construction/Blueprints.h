#pragma once
#include "../Watershed.h"

namespace Clearing::Construction {
enum DesignId { Bough, Byre, Lodge, Stilt, Designs };
enum Stage { ClearingLot, Drain, Footing, Deck, Frame, Walls, Roof, Inspect, Occupied };
enum class Tool { Hands, Axe, Maul, Lash };
struct Course {
    const char* name;
    int end, timber; // cumulative effort and timber needed on entry
    Tool tool;
    double height;
    bool heavy;
};
inline constexpr Course sequence[]={
    {"Clear brush",12,0,Tool::Axe,.4,true},
    {"Prepare bed",30,0,Tool::Maul,.35,true},
    {"Lay footings",54,1,Tool::Maul,.48,true},
    {"Fit floor",78,2,Tool::Axe,.56,false},
    {"Raise frame",112,3,Tool::Hands,1.1,true},
    {"Fit walls",137,4,Tool::Axe,1.05,false},
    {"Bind roof",168,5,Tool::Lash,1.55,false},
    {"Check joints",180,6,Tool::Hands,1.1,false},
    {"Occupied",180,6,Tool::Hands,0,false}
};
struct Blueprint {
    const char *id,*label,*module;
    Item room;
    Technique knowledge;
    double effort, enclosure, insulation, strength, salvage;
    int patch;
    double door=2.44, staging=2.85, side=1.65;
};
inline constexpr Blueprint plans[]={
    {"bough","Bough shelter","Bough",Lean,Branches,.76,.32,.23,.72,.5,1},
    {"byre","Timber croft","Croft",Lean,Branches,1.,.61,.46,.91,.62,1},
    {"lodge","Gabled lodge","Lodge",Hut,Timber,1.16,.9,.71,1.,.72,1},
    {"stilt","Raised lodge","Stilt",Cabin,Footings,1.3,.96,.89,1.18,.8,2}
};
static_assert(std::size(plans)==Designs);
inline Stage stage(int work){
    for(int k=0;k<Occupied;k++) if(work<sequence[k].end) return Stage(k);
    return Occupied;
}
inline int used(int work){
    return work?sequence[stage(work-1)].timber:0;
}
struct GroundAssessment {
    double stability=.85,moisture=.2,drainage=.8,flood=0,slope=0,suitability=.9;
    double hazard() const {
        return std::clamp(.5*(1-stability)+.35*moisture*(1-drainage)+.4*flood+.25*slope,0.,1.);
    }
};
struct Project {
    int design=-1, orientation=0, revisit=0, lastChange=0;
    int fitted=0, stone=0, cord=0; // delivered upgrade or foundation components
    int practice=0, trips=0, defects=0, mending=0;
    double fraction=0, condition=1, risk=0;
    bool prepare=false, reinforced=false, repaired=false;
    std::string choice;
    static constexpr double evacuation=.25;
    bool safe() const {return condition>=evacuation;}
    bool claimed() const {return design>=0;}
    const Blueprint& plan() const {return plans[claimed()?design:Bough];}
    Point out() const {
        constexpr Point cardinal[]={{0,1},{-1,0},{0,-1},{1,0}};
        return cardinal[orientation];
    }
    Point local(Point site,double forward,double right=0) const {
        Point d=out();
        return {site.x+d.x*forward+d.y*right,site.y+d.y*forward-d.x*right};
    }
    Point entry(Point site) const {return local(site,plan().door);}
    Point pile(Point site) const {return local(site,plan().staging,plan().side);}
};
struct Shelter {
    double enclosure,roof,protection,insulation,condition;
    int occupants,capacity;
};
struct Anchor {
    bool active=false;
    Point contact{},outward{};
    double height=0,progress=0,effort=0;
    int phase=0;
    const char* interaction="";
    Tool tool=Tool::Hands;
};
}
