#pragma once
#include "Ground.h"

namespace Clearing {
struct SunPosition {double arc,height,day;};
inline SunPosition daylight(int time){
    double arc=unit((time%720/720.-.215)/.57);
    double height=std::max(0.,sin(3.141592653589793*arc));
    return {arc,height,Terrain::ramp(0,.31,height)};
}
struct ShelterSample {
    double enclosure=0,roof=0,protection=0,insulation=0,condition=0;
    int occupants=0,capacity=0;
};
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
        double intact=unit(room.condition);
        double cover=unit(room.roof)*intact;
        double block=unit(room.enclosure*room.protection)*intact;
        double space=room.occupants?unit(double(room.capacity)/room.occupants):1.;
        double soak=rain*(1-cover)*(.014-.005*clothes);
        double dry=.003+.005*cover+.022*heat+.001*effort;
        double felt=airC+(1-wet*.4)*clothes*5+4*effort+heat*fireGain+block*4+
            room.insulation*intact*(asleep?6:2)-wet*6-(1-block)*wind*(4+5*wet)-(asleep?2:0);
        double chill=std::clamp((10-felt)*.00057-.011*heat,-.015,.009);
        double fatigue=.00135+.00088*effort+.001*wet+.001*unit((9-felt)/12);
        double recovery=(.54+.46*unit((felt+2)/19))*(.84+.16*space);
        return {airC,felt,soak,dry,chill,fatigue,recovery,heat,cover};
    }
};
inline constexpr ThermalBalance climateBalance{};
}
