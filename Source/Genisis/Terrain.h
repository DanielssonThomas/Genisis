#pragma once
#include <algorithm>
#include <cmath>

namespace Clearing {
// Deterministic analytic samples in metres. Only the sample coordinates and the
// world's key affect the result. No terrain query consumes the decision RNG.
struct Terrain {
    unsigned seed;
    bool continental=false;
    static constexpr int halfExtent=2048;
    // |channel| <= 301, channel >= -177 and tributary >= -1051.
    // The springs therefore start inside the 1617 m minimum shoreline,
    // with more than 190 m left for the shelf even on the deepest bend.
    static constexpr int source=-896;
    static constexpr int mouth=1792;
    static constexpr int confluence=1024;
    static constexpr double seaLevel=-108-.54*mouth;
    // Signed metres inland. The angular perturbation keeps exactly one
    // continuous shore on every ray, including at the river mouth.
    double inland(double x,double y) const {
        const double radius=hypot(x,y);
        if(radius<1) return mouth-radius;
        double angle=atan2(y,x);
        const double outlet=ramp(.83,.96,x/radius);
        double contour=mouth+sin(angle)*(115*sin(5*angle+corner(0,0,80)*3)+
            60*cos(9*angle+corner(0,0,81)*3))-radius;
        return contour+(mouth-x-contour)*outlet;
    }
    bool ocean(double x,double y) const {return continental && inland(x,y)<=0;}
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
    // The headwaters end in rounded springs. A second valley narrows
    // smoothly into the main stem, sharing its downhill water level.
    double tributary(double x) const {
        return channel(x)-(780+94*bend(x,324,82))*ramp(0,790,confluence-x);
    }
    double riverDistance(double x,double y) const {
        double dy=fabs(y-channel(x));
        if(!continental) return dy;
        if(x<confluence) dy=std::min(dy,fabs(y-tributary(x)));
        return hypot(dy,std::max(0.,source-x));
    }
    double tropical(double x,double y) const {
        return ramp(500,1100,y+110*noise(x,y,340,86))*ramp(300,820,-x+135*noise(x,y,455,87));
    }
    double torrid(double x,double y) const {
        return ramp(350,1180,y+170*noise(x,y,380,84))*ramp(28,92,riverDistance(x,y))*(1-tropical(x,y));
    }
    double polar(double x,double y) const {
        return ramp(420,1220,-y+170*noise(x,y,480,85));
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
        double d=riverDistance(x,y);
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
        if(continental){
            double coast=inland(x,y);
            double distance=hypot(x,y);
            // Long granite ridges flank the drainage network. Broad dry and
            // humid belts share the same climate inputs as camps and plots.
            double ridge=ramp(160,450,distance)*ramp(18,225,d)*
                (1-ramp(0,.35,fabs(noise(x,y,530,83))));
            double heat=torrid(x,y);
            double frost=polar(x,y);
            double humid=tropical(x,y);
            wet=wet+(.64-wet)*humid;
            canopy=canopy+(.92-canopy)*humid;
            stone=std::max(stone,ridge);
            wet=wet*(1-heat)+heat*.02;
            canopy=canopy*(1-.93*heat)*(1-.9*frost)*(1-.85*ridge);
            ground+=ridge*2300;
            // Keep the banks above the sea until the channel meets it.
            // A continuous shelf slopes below zero freeboard offshore.
            double blend=ramp(0,190,coast);
            ground=seaLevel+std::min(0.,coast*4)+blend*(ground-seaLevel);
            double spray=1-ramp(0,40,coast);
            wet=std::max(wet,spray);
            canopy*=1-spray;
            stone*=blend;
        }
        return {ground+(camp-ground)*local,stone,wet,canopy};
    }
};
}
