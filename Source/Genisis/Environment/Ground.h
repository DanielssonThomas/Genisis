#pragma once
#include "../Terrain.h"

namespace Clearing {
enum class Habitat { Meadow, Shore, Woodland, Upland };
struct GroundAssessment {
    double elevation,slope,moisture,drainage,fertility,stability,flood,planting,suitability,preparation;
    double stone,canopy;
    Habitat habitat;
    double temperature=0; // Celsius in the current local survey
    enum class SoilType { Loam, SandyLoam, Silt, Gravel };
    SoilType soilType() const {
        if(stone>.56) return SoilType::Gravel;
        if(moisture>.71) return SoilType::Silt;
        return drainage>.78?SoilType::SandyLoam:SoilType::Loam;
    }
    double hazard() const {
        return std::clamp(.5*(1-stability)+.35*moisture*(1-drainage)+.4*flood+.25*slope,0.,1.);
    }
    static double rating(double strength,double grade,double water){
        return strength*(1-.67*grade)*(1-.69*water);
    }
    // Potential footing after cutting drainage and tamping a shallow bed.
    // This local estimate never alters the terrain or suppresses flood risk.
    bool canDrain() const {
        return slope<=.12 && flood<.62 && stability>.1 && drainage>.2 && moisture<.95;
    }
    double footing(bool prepared) const {
        if(!prepared || !canDrain())
            return suitability;
        const double compact=stability+(1-stability)*std::min(.44,1.35*drainage);
        const double drained=flood*(1-std::min(.4,1.6*drainage));
        return std::max(suitability,rating(compact,std::min(1.,4*slope),drained));
    }
    const char* restriction(bool prepared=true) const {
        if(slope>.46) return "Slope too steep";
        if(flood>.78) return "Flood risk too high";
        if(footing(prepared)<.34) return "Weak footing";
        return nullptr;
    }
    bool supports(bool prepared) const {return !restriction(prepared);}
    bool marginalCorner() const {return canDrain() && footing(true)>=.29 && !supports(true);}
    const char* zone() const {
        switch(habitat){
            case Habitat::Shore:return "Wet shore";
            case Habitat::Woodland:return "Mixed woodland";
            case Habitat::Upland:return "Rocky upland";
            default:return "Meadow";
        }
    }
    const char* soil() const {
        switch(soilType()){
            case SoilType::Gravel:return "Gravel";
            case SoilType::Silt:return "Silt";
            case SoilType::SandyLoam:return "Sandy loam";
            default:return "Loam";
        }
    }
    const char* geology() const {return stone>.72?"Quartz / possible ore":stone>.4?"Fractured granite":flood>.56?"River gravel":"Covered bedrock";}
    const char* prepare() const {return flood>.62?"Raise above flood":stability<.51?"Drain and compact":slope>.12?"Level footing":stone>.6?"Cut rock":"Clear topsoil";}
};
inline double unit(double v){return std::clamp(v,0.,1.);}
inline GroundAssessment ground(Terrain t,double x,double y,double bank){
    auto land=t.sample(x,y);
    double z=land.elevation;
    if(t.ocean(x,y)) return {z*.01,0,1,0,0,0,1,0,0,1,0,0,Habitat::Shore};
    double slope=unit(hypot(t.sample(x+3,y).elevation-z,t.sample(x,y+3).elevation-z)/300.);
    double grade=unit(slope*4);
    double rock=unit(land.stone+.24*grade);
    double margin=1-Terrain::ramp(0,8,bank);
    double flood=unit(std::max(margin,land.wet*(1-Terrain::ramp(1,6,(z-t.surface(x))*.01)))*(1-.55*grade));
    double drainage=unit(.62+.29*grade+.25*rock-.49*flood-.2*land.wet);
    double moisture=unit(.37+.44*land.wet+.45*flood-.27*drainage-.1*rock);
    double fertility=unit((1-1.42*fabs(moisture-.49))*(1-.83*rock)*(1-.48*grade)+.12*land.canopy);
    double stability=unit(.53+.33*drainage+.23*rock-.42*flood-.25*moisture-.24*grade);
    double planting=unit(fertility*(1-.62*grade)*(1-.57*flood)*(1-.46*land.canopy));
    double suitability=GroundAssessment::rating(stability,grade,flood);
    double canopy=land.canopy*(1-.8*margin)*(1-.42*grade);
    Habitat zone=moisture>.67?Habitat::Shore:rock>.53?Habitat::Upland:canopy>.43?Habitat::Woodland:Habitat::Meadow;
    return {z*.01,slope,moisture,drainage,fertility,stability,flood,planting,suitability,
            unit(1-suitability+.21*rock),rock,canopy,zone};
}
}
