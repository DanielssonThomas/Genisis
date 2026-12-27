#pragma once
#include "Sculpt.h"
#include "Tailoring.h"

namespace Meadow::Sculpt {
constexpr int Trim=0x354854,Hide=0x553729,Brass=0xd3a05b,Fleece=0xeed6aa;

inline void Torso(Shape& body,int skin,int cloth,bool winter,bool bare){
    Tailor(body,20,skin,{{115,12},{120,10},{124,8.5},{128,8},{132,9},{136,11}});
    if(bare){
        Tailor(body,24,skin,{{59,.1},{61,15},{65,21},{73,23},{87,19},{101,22},
            {111,23},{116,22},{120,18},{123,8}});
        return;
    }
    const double hem=winter?54:64;
    auto fabric=[&](double a,double z){
        double x=cos(a),y=sin(a);
        double hip=FMath::Clamp((86-z)/(86-hem),0.,1.);
        double tension=.95*Bell((z-96-9*y)/2.5)*Bell((y-.5)/.43)
            -.6*Bell((z-99-9*y)/2)*Bell((y-.5)/.43)
            +1.1*Bell((z-81+7*y)/2.7)*Bell((y+.47)/.42);
        tension*=.35+.65*FMath::Max(0.,x);
        double r=22+4.4*Bell((z-111)/13)+hip*5.7+tension+
            hip*(.84*sin(5*a+.11*z)+.61*sin(8*a-.06*z))+(winter?2.:0.);
        return V((r-2)*x,r*y,z+hip*hip*(1.15*sin(3*a+.3)+.53*cos(5*a)));
    };
    auto yoke=[&](double a,double t){
        V rim(10*cos(a),11*sin(a),123-4*FMath::Max(0.,cos(a)));
        return FMath::Lerp(fabric(a,115),rim,t)+V(0,0,2.4*sin(PI*t));
    };
    body.Sweep(32,30,cloth,[&](double a,double t){
        return t<.8?fabric(a,FMath::Lerp(hem,115.,t/.8)):yoke(a,(t-.8)*5);
    });
    body.Sweep(32,5,winter?Fleece:Trim,[&](double a,double t){
        double curve=sin(t*PI);
        V p=yoke(a,FMath::Lerp(winter?.43:.735,1.,t));
        p.Z+=.35+(winter?2.2:.65)*curve;
        if(t>.8) p+=V(-cos(a)*2.5,-sin(a)*2.5,.4);
        return p;
    });
    auto band=[&](double bottom,double top,int colour,double thickness){
        body.Sweep(32,5,colour,[&](double a,double t){
            double bevel=.4+.6*FMath::SmoothStep(0.,.21,FMath::Min(t,1-t));
            return fabric(a,FMath::Lerp(bottom,top,t))+V(cos(a),sin(a),0)*thickness*bevel;
        });
    };
    band(hem,hem+(winter?3.:1.65),winter?Fleece:Hide,.85);
    band(84,91,Hide,1.3);
    body.Sweep(32,1,Hide,[&](double a,double t){
        V p=fabric(a,hem);
        return V(p.X*t,p.Y*t,p.Z);
    });
    V buckle=fabric(0,87.5)+V(1.7,0,0);
    body.Oval(buckle,{1.45,5.6,3.55},Brass,14);
    body.Oval(buckle+V(1.1,0,0),{.6,3.8,2.2},Hide,12);
    body.Beam(buckle+V(1.7,-4,0),buckle+V(1.7,1,0),.55,Brass);
    if(winter){
        body.Oval({-13,0,114},{20,26,14},cloth,18);
        for(double z:{66.,77.,98.,107.}){
            V clasp=fabric(0,z);
            body.Oval(clasp+V(.4,0,0),{1.5,5,1.3},Hide,12);
        }
    } else {
        auto cord=[&](double t){
            double u=2*t-1;
            double z=105+22*u*u;
            double a=.94*u;
            V point=z>115?yoke(a,(z-115)/12):fabric(a,z);
            return point+V(.83*cos(a),.83*sin(a),z>115?.62:0.);
        };
        Ribbon(body,Trim,30,{0,0,103},1.28,1.07,cord);
        V pin=cord(.5);
        body.Oval(pin+V(1,0,-1),{1.3,3.3,4},Brass,12);
        body.Oval(pin+V(2,0,-1),{.65,2,2.6},0x317571,10);
    }
}

inline void Arms(Shape& upper,Shape& lower,int skin,int cloth,bool winter,bool bare){
    int textile=bare?skin:cloth;
    Tailor(upper,18,textile,{{-26,5},{-23,7},{-18,8},{-11,8.6},{-4,9.1},{0,9.6},{4,8.5},{7,5.8},{9,.3}});
    if(!bare && !winter) Tailor(upper,18,Trim,{{-23,7.3},{-22.6,7.7},{-20,8.1},{-19.6,7.95}});
    int hand=winter?Hide:skin;
    // The overlap at the elbow keeps the joint covered through flexion.
    if(!winter) Tailor(lower,16,skin,{{-24,4.7},{-20,5.1},{-14,6.1},{-8,7.2},{-3,7},{1,6.5},{5,4},{6,.2}});
    if(winter){
        Tailor(lower,18,cloth,{{-22,7},{-13,8},{-6,8.8},{-4,8.1},{0,8.4},{4,6},{6,.5}});
        Tailor(lower,18,Fleece,{{-23,6.5},{-22,7.6},{-19,7.9},{-18,7.4}});
    }
    lower.Oval({1,0,-26},{6.7,4.8,6.1},hand,14);
    for(int digit=0;digit<4;digit++){
        double x=-2.9+digit*2.7;
        double length=3.35+.85*sin(PI*digit/3);
        lower.Oval({x,-1,-30.7},{1.78,2.9,length},hand,10);
    }
    lower.Oval({6,-2.8,-26.5},{2.5,2.8,4.3},hand,12);
}

inline void Legs(Shape& thigh,Shape& shin,Shape& foot,int skin,bool bare){
    constexpr int wool=0x443c38;
    Tailor(thigh,20,bare?skin:wool,{{-35,3},{-33,7},{-29,9.1},{-25,9.3},{-23,9.9,1.4},
        {-20,9.6,-.5},{-12,10.5},{0,11.5},{6,10}});
    if(bare){
        Tailor(shin,16,skin,{{-33,6},{-26,6.3},{-16,8.5},{-7,8},{0,8.8},{5,6},{7,.3}});
        foot.Oval({5,0,-32},{15,8,6},skin,16);
        return;
    }
    Tailor(shin,18,wool,{{-22,7},{-16,8.8},{-12,9.3,1},{-10,9,-1},{-8,9.7,-1.4},
        {-6,9.1},{-2,9.4},{1,9.2},{5,6},{7,.1}});
    Tailor(shin,18,0x714832,{{-31,9},{-24,8.7},{-22,9.3,1},{-20,9},{-13,10},{-12,9.9}});
    Tailor(shin,18,Hide,{{-15,10},{-14.5,10.6},{-12,10.6},{-11.6,9.2}});
    foot.Oval({0,0,-27},{8.9,8.7,6.6},0x714832,16);
    auto shoe=[&](double a,double t){
        double toe=FMath::Max(0.,cos(a));
        double r=1-.1*t-.9*pow(t,3);
        return V(5+(15.5+1.4*toe)*r*cos(a),10.1*r*sin(a)*(1+.08*cos(a)),
            -35+t*(11-4*toe));
    };
    foot.Sweep(22,8,0x69412c,shoe);
    foot.Sweep(22,5,0x39271f,[&](double a,double t){
        V p=shoe(a,0);
        double r=1.015-.035*pow(2*t-1,2);
        return V(5+(p.X-5)*r,p.Y*r,-38+3.4*t);
    });
    foot.Sweep(22,1,0x39271f,[&](double a,double t){
        V p=shoe(a,0);
        return V(p.X*t,p.Y*t,-38);
    });
}
}
