#pragma once
#include "../Storm.h"

namespace Meadow {
// Grove's horizontal axes are in centimetres. The simulation owns the signed
// grid spacing. These indices carry no stocks, visibility history or residents.
inline int coverCell(double cm){return Clearing::Storm::resourceCell(cm*.01);}

// For faded grass the material defines the last possible visible distance.
// For shadow casters use conservative forward depth and a projected diameter.
inline bool groundDetail(double nearest,double fadeEnd,double shadowReach,double diameter,double focal){
    if(fadeEnd>0) return nearest<=fadeEnd;
    constexpr double minimumPixels=2.25;
    return nearest<=shadowReach || nearest*minimumPixels<=diameter*focal;
}
// Compare the entire bounding sphere with the two side planes of a perspective
// view. Both planes are unnormalised, so expand the margin with the same scale.
inline bool withinView(double depth,double sideways,double radius,double slope){
    return std::abs(sideways)<=depth*slope+radius*std::sqrt(1.+slope*slope);
}
}
