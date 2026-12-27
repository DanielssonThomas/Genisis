#pragma once
#include <algorithm>
#include <cmath>

namespace Clearing {
// Deterministic analytic samples in metres. Only the sample coordinates and the
// world's key affect the result. No terrain query consumes the decision RNG.
struct Terrain {
    unsigned seed;
    static double ramp(double a,double b,double v){
        double t=std::clamp((v-a)/(b-a),0.,1.);
        return t*t*(3-2*t);
    }
    double corner(int i,int j,unsigned field) const {
        unsigned n=seed+field*0x85ebca6bu+unsigned(i)*0x9e3779b9u+unsigned(j)*0x27d4eb2du;
        n=(n^(n>>16))*0x7feb352du;
        n=(n^(n>>15))*0x846ca68bu;
        return double((n^(n>>16))>>8)/8388608.-1.;
    }
    double noise(double x,double y,double span,unsigned field) const {
        double u=(.864*x+.503*y)/span+14.28;
        double v=(.864*y-.503*x)/span-7.53;
        int i=int(floor(u)),j=int(floor(v));
        auto row=[&](int k){
            double a=corner(i,k,field);
            return a+(corner(i+1,k,field)-a)*ramp(0,1,u-i);
        };
        double a=row(j);
        return a+(row(j+1)-a)*ramp(0,1,v-j);
    }
    double bend(double x,double span,unsigned field) const {
        double t=x/span+.387;
        int i=int(floor(t));
        double a=corner(i,0,field);
        return a+(corner(i+1,0,field)-a)*ramp(0,1,t-i);
    }
    double channel(double x) const {
        // Keep the starting bank open, then let bends widen down the valley.
        double t=x+22*bend(x,122,12);
        double broad=156*bend(t,219,7)+68*bend(t,103,8);
        return 62+(.05+.95*ramp(22,245,fabs(x)))*broad+12*bend(t,51,9)+3*bend(t,23,10);
    }
    double crossing(double x) const {
        int reach=int(floor((x+44)/88));
        return reach*88.+24*corner(reach,1,11);
    }
    double surface(double x) const {return -108-.54*x;}
    struct Sample {double elevation,stone,wet,canopy;};
    Sample sample(double x,double y) const {
        double u=x+79*noise(x,y,145,1)+18*noise(x,y,52,2);
        double v=y+73*noise(x,y,171,3)+23*noise(x,y,61,4);
        double divide=.71*noise(u,v,191,21)+.36*noise(v,-u,89,22)+.15*noise(x,y,35,23);
        double folds=1.-fabs(noise(v,u,86,24)+.26*noise(x,y,38,25));
        double d=fabs(y-channel(x));
        double upland=ramp(11,134,d);
        double stone=ramp(.055,.56,divide+.21*(folds-.47))*upland;
        double wet=std::max(1.-ramp(7,28+13*noise(x,y,63,26),d),
            (1.-ramp(-.55,-.09,divide))*(.8+.19*noise(u,v,83,27)));
        double canopy=ramp(-.40,.33,.79*noise(u,v,95,28)+.46*noise(v,-u,46,29)+.27*noise(x,y,18,30));
        canopy=(.12+.88*canopy)*(1.-stone*.94)*(1.-wet*.89);
        // Heights meet the downhill water plane on the channel axis. Side
        // valleys taper towards it without forcing every cross section flat.
        double slope=140+295*std::max(0.,divide+.37)+stone*(930+470*folds);
        double banks=80*ramp(0,12,d)+slope*ramp(5,160,d);
        double ground=surface(x)+banks+upland*(63*noise(x,y,47,31)+21*noise(x,y,21,32));
        double camp=35+23*noise(x,y,23,33)+8*noise(x,y,8,34);
        double local=(1.-ramp(25,75,hypot(x,y)))*ramp(10,34,d);
        return {ground+(camp-ground)*local,stone,wet,canopy};
    }
};
}
