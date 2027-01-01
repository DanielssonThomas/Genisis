#pragma once
#include "../Watershed.h"
#include "../Interiors/Layout.h"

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
    Wood preferred=Unsorted;
};
inline constexpr Course sequence[]={
    {"Clear brush",12,0,Tool::Axe,.4,true},
    {"Prepare bed",30,0,Tool::Maul,.35,true},
    {"Lay footings",54,1,Tool::Maul,.48,true,Oak},
    {"Fit floor",78,2,Tool::Axe,.56,false,Birch},
    {"Raise frame",112,3,Tool::Hands,1.1,true,Spruce},
    {"Fit walls",137,4,Tool::Axe,1.05,false,Spruce},
    {"Bind roof",168,5,Tool::Lash,1.55,false,Willow},
    {"Check joints",180,6,Tool::Hands,1.1,false,Oak},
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
inline Wood fittingWood(int item){
    return item==Cabin?Oak:item==Hut?Spruce:item==Screen?Willow:Birch;
}
inline Stage stage(int work){
    for(int k=0;k<Occupied;k++) if(work<sequence[k].end) return Stage(k);
    return Occupied;
}
inline int used(int work){
    return work?sequence[stage(work-1)].timber:0;
}
struct Section {
    double condition=1, moisture=0, mold=0, rot=0;
    bool valid() const {
        for(double value:{condition,moisture,mold,rot}) if(!(value>=0 && value<=1)) return false;
        return true;
    }
    void weather(double water,double drying,double loss,double durability){
        moisture=unit(moisture*(1-drying)+water);
        mold=unit(mold+.12*(moisture-.6));
        rot=unit(rot+.012*mold*moisture*(1.4-durability));
        condition=std::max(0.,condition-loss-.012*rot);
    }
};
// The load-bearing footing carries the historical condition field.
struct RoomStructure : Section {
    Section supports,walls,roof;
    bool shored=false; // emergency cover, no beds until permanent repair
    int braces=0; // reusable fittings on this room
    bool validSections() const {return valid() && supports.valid() && walls.valid() && roof.valid();}
    double weakest() const {return std::min({condition,supports.condition,walls.condition,roof.condition});}
    void damageJoint(Stage course){
        if(course==Frame) supports.condition-=.086;
        else if(course==Roof) roof.condition-=.086;
        else condition-=.086;
    }
    double damp() const {return std::max({moisture,supports.moisture,walls.moisture,roof.moisture});}
    double moldLevel() const {return std::max({mold,supports.mold,walls.mold,roof.mold});}
    double decay() const {return std::max({rot,supports.rot,walls.rot,roof.rot});}
    void brace(){
        for(Section* part:{static_cast<Section*>(this),&supports,&walls,&roof}){
            part->condition=std::max(.98,part->condition);
            part->rot=part->mold=0;
        }
    }
};
struct Extension : RoomStructure {
    // A single sleeping bay shares the host's kit, repairs and stockpile.
    static constexpr double offset=5;
    bool spacious=false;
    int side=0, work=0, wood=0, guest=-1, defects=0;
    Wood deliveries[6]={Unsorted,Unsorted,Unsorted,Unsorted,Unsorted,Unsorted};
    bool building() const {return side && work<180;}
};
struct HearthFire {
    enum Source { None, Cooking, Boiling };
    enum Phase { Out, RackFlame, RoofFlame, BayFlame };
    int number=0,source=None,phase=Out,seconds=0;
    bool mainDamage=false,bayDamage=false;
    static constexpr int roofAt=10,bayAt=18,burnout=26;
    bool active() const {return phase!=Out;}
    std::string label(int owner) const {
        return "Fire #"+std::to_string(number)+" / home "+std::to_string(owner);
    }
};
struct Project : RoomStructure {
    HearthFire fire;
    Extension extension;
    // Chosen separately at each reservation. A new bay can join an old home.
    bool spacious=false;
    // Metres from the Survey module origin, in its door frame.
    static constexpr double stakeForward=1.17,stakeSide=1.50,cordHeight=.34;
    int design=-1, orientation=0, revisit=0, lastChange=0;
    int fitted=0, stone=0, cord=0; // delivered upgrade or foundation components
    TimberBatch fittings;
    int practice=0, trips=0, defects=0, mending=0;
    double fraction=0, risk=0;
    bool prepare=false, reinforced=false, repaired=false;
    std::string choice;
    // Bind labour to the room and the stage at which work began.
    enum Repair { Idle, ShoreMain, ShoreBay, RestoreMain, RestoreBay };
    int repairJob=Idle;
    bool masonry=false;
    bool historicalRepairs=false; // transient, only while playing pre-28 tapes
    static constexpr double evacuation=.25;
    static constexpr double braceAt=.72,leakingAt=.42;
    static constexpr int shoreTicks=12,restoreTicks=24;
    bool safe() const {return !shored && weakest()>=evacuation;}
    bool bayOpen() const {
        return extension.work==180 && !extension.shored && condition>=braceAt && extension.weakest()>=braceAt;
    }
    Repair repair() const {
        if(weakest()<evacuation) return ShoreMain;
        if(extension.work==180 && extension.weakest()<evacuation) return ShoreBay;
        if(shored || weakest()<braceAt) return RestoreMain;
        if(extension.work==180 && (extension.shored || extension.weakest()<braceAt)) return RestoreBay;
        return Idle;
    }
    bool needsShore() const {
        auto job=repair();
        return !historicalRepairs && (job==ShoreMain || job==ShoreBay);
    }
    bool atBay() const {
        auto job=repair();
        return !historicalRepairs && (job==ShoreBay || job==RestoreBay);
    }
    int effort() const {
        return needsShore()?shoreTicks:restoreTicks;
    }
    double repairCondition() const {return extension.work==180?std::min(weakest(),extension.weakest()):weakest();}
    bool validRepair(int work) const {
        if(braces<0 || braces>2 || extension.braces<0 || extension.braces>2 ||
           (shored && (!braces || weakest()>=braceAt)) || (extension.shored && (!extension.braces || extension.weakest()>=braceAt)) ||
           (extension.braces && extension.work!=180)) return false;
        if(design>=Designs || (braces+extension.braces)*plan().patch>fitted) return false;
        if((braces || extension.braces || mending) && (!claimed() || work!=180)) return false;
        return mending?repairJob==repair() && repairJob!=Idle && mending<effort():repairJob==Idle;
    }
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
    Point bay(Point site) const {return local(site,0,Extension::offset*extension.side);}
    Point stake(bool extra) const {
        if(!(extra?extension.spacious:spacious)) return {stakeForward,stakeSide};
        Interiors::Layout layout{extra};
        return {(layout.depth()/2+layout.stakeInset)*.01,(layout.width()/2+layout.stakeInset)*.01};
    }
    Point entry(Point site) const {return local(site,plan().door);}
    Point pile(Point site) const {return local(site,plan().staging,plan().side);}
};
#include "Footprint.h"
struct Shelter {
    double enclosure=0,roof=0,protection=0,insulation=0,condition=0;
    int occupants=0,capacity=0;
    // Components are nominal. Leaks reduce resistance once, here.
    double integrity() const {return condition<.35?.44*condition:condition;}
    double protectionNow() const {return protection*integrity();}
    double insulationNow() const {return insulation*integrity();}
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
