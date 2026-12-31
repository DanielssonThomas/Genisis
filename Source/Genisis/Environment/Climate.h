#pragma once
#include "Products.h"
#include "../Construction/Blueprints.h"

namespace Clearing {
struct SunPosition {double arc,height,day;};
inline SunPosition daylight(int time){
    double arc=unit((time%720/720.-.215)/.57);
    double height=std::max(0.,sin(3.141592653589793*arc));
    return {arc,height,Terrain::ramp(0,.31,height)};
}
using ShelterSample=Construction::Shelter;
struct Exposure {
    double air,felt,soaking,drying,chill,fatigue,recovery,heat,cover;
};
// One second of stylized weather exposure. External temperatures in Celsius.
struct ThermalBalance {
    double mean=15,amplitude=7,peakHour=15,fireGain=13;
    double air(int time,double rain,double wind,double frost) const {
        return mean+amplitude*cos((time%720-30*peakHour)*.00872664626)-4*rain-2*wind-12*frost;
    }
    Exposure sample(double airC,double rain,double wind,double wet,double clothes,
                    double effort,bool asleep,double heat,ShelterSample room) const {
        double cover=unit(room.roof)*unit(room.condition);
        double block=unit(room.enclosure*room.protectionNow());
        double space=room.occupants?unit(double(room.capacity)/room.occupants):1.;
        double soak=rain*(1-cover)*(.014-.005*clothes);
        double dry=.003+.005*cover+.022*heat+.001*effort;
        double felt=airC+(1-wet*.4)*clothes*5+4*effort+heat*fireGain+block*4+
            room.insulationNow()*(asleep?6:2)-wet*6-(1-block)*wind*(4+5*wet)-(asleep?2:0);
        double chill=std::clamp((10-felt)*.00057-.011*heat,-.015,.009);
        double fatigue=.00135+.00088*effort+.001*wet+.001*unit((9-felt)/12);
        double recovery=(.54+.46*unit((felt+2)/19))*(.84+.16*space);
        return {airC,felt,soak,dry,chill,fatigue,recovery,heat,cover};
    }
};
inline constexpr ThermalBalance climateBalance{};

// Quarter order matches the catalogue masks. Terrain is permanent, while
// available water and exposure are samples of the current regional event.
struct SeasonProfile {
    const char* name;
    double warming,rainFactor,windFactor,waterChange;
};
inline constexpr SeasonProfile seasons[]={
    {"Spring",0,1,1,0},
    {"Summer",3,.7,.85,-.25},
    {"Autumn",-1,1.15,1.2,.16},
    {"Winter",-8,.8,1.4,-.12}
};
inline constexpr SeasonProfile regionalWeather{"Regional",0,1,1,0};
struct LocalClimate {
    SeasonProfile season;
    double air,rain,wind;
    bool frozen;
    double moisture(const GroundAssessment& soil) const {
        return unit(soil.moisture+season.waterChange*soil.drainage+.15*rain*(1-soil.drainage));
    }
};
inline LocalClimate localClimate(int time,const SeasonProfile& season,Terrain::Sample land,
                                 double shower,double breeze,double frost){
    // Wet valleys retain rain. Bare ridges catch wind, trees shelter the ground.
    // Spring is the baseline. Seasonal shifts amplify terrain differences.
    double rain=unit(shower*(1+(season.rainFactor-1)*(1-.5*land.wet)));
    double wind=breeze*(1+(season.windFactor-1)*(1+.35*land.stone-.45*land.canopy));
    double air=climateBalance.air(time,rain,wind,frost)+season.warming*(1-.35*land.wet)
        -.08*land.elevation*.01-land.wet*1.3-land.canopy*daylight(time).day*1.7;
    bool frozen=frost>0 || air<=0;
    return {season,air,frozen?0.:rain,wind,frozen};
}
}
