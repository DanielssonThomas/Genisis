#pragma once
#include "Facets.h"

namespace Meadow {
// Each ring carries height, radius and a diagonal fabric fold.
struct Section {double Z,Radius,Fold=0;};
inline void Tailor(Shape& shape,int sides,int color,std::initializer_list<Section> sections){
    int rows=int(sections.size())-1;
    shape.Sweep(sides,rows,color,[&](double a,double t){
        double index=t*rows;
        int k=FMath::Min(rows-1,int(index));
        auto ring=[&](Section s){
            return V(s.Radius*cos(a),s.Radius*sin(a),s.Z+s.Fold*sin(a+.45));
        };
        return FMath::Lerp(ring(sections.begin()[k]),ring(sections.begin()[k+1]),index-k);
    });
}

// Generated outfits have a single face, bodice and belt mesh. Fit those
// surfaces together while keeping the arms and gait pivots unchanged.
inline void FitBody(Shape& shape,double fit,double youth){
    if(!fit && !youth) return;
    auto points=shape.Mesh.GetVertexPositions();
    for(auto id:shape.Mesh.Vertices().GetElementIDs()){
        auto& p=points[id];
        if(youth && p.Z>125){
            const float size=1+.22*youth*FMath::SmoothStep(125.f,136.f,p.Z);
            p.X*=size;p.Y*=size;p.Z=132+(p.Z-132)*size;
        }
        if(fit && p.X>0 && p.Z>50 && p.Z<123){
            const double front=FMath::Min(1.,p.X/16.)*FMath::Max(0.,1-FMath::Square(p.Y/27.));
            p.X+=16*fit*front*exp(-FMath::Square((p.Z-86.)/23.));
            p.Z-=3*fit*front*(1-FMath::SmoothStep(62.f,78.f,p.Z));
        }
    }
}

inline void Portrait(Shape& body,int skin,int hair,int style,int sides){
    // Fuller temples, tapered jaw and a swept hairline flowing towards the crown.
    bool tied=style%2!=0;
    body.Sweep(sides,22,skin,[](double a,double t){
        double lat=(t-.5)*(PI-.002),r=cos(lat);
        double jaw=FMath::SmoothStep(.05,.52,t);
        return V(3-4*t+(21+3*jaw)*r*cos(a),(16+6*jaw)*r*sin(a),151+26*sin(lat));
    });
    body.Sweep(sides*2,22,hair,[&](double a,double t){
        double front=cos(a);
        double edge=-.18+.59*front+.10*sin(a*2+.6)+.06*cos(3*a);
        double lat=FMath::Lerp(edge,PI*.5-.001,t);
        double wave=cos(9*a+15*t+1.6*sin(a)-2*sin(t*PI));
        double r=cos(lat)*(1+.044*wave+.045*sin(t*PI));
        // Roll the lower edge back into the temples so the underside is closed.
        r*=.72+.28*FMath::SmoothStep(0.,.09,t);
        return V(-2-3*t+29*r*cos(a),26*r*sin(a),153+28*sin(lat)+1.4*wave*cos(lat));
    });
    if(tied){
        body.Sweep(sides*2,20,hair,[](double a,double t){
            double lat=(t-.5)*(PI-.002);
            double r=cos(lat)*(1+.05*cos(10*a+4*t));
            return V(-17+16*r*cos(a),15*r*sin(a),179+14*sin(lat));
        });
        body.Oval({-23,0,162},{10,13,16},hair);
    } else body.Oval({-21,0,153},{11,19,17},hair);
    for(double side:{-1.,1.}){
        body.Oval({1,side*21,146},{5,4,6},skin);
        body.Oval({4,side*23,146},{2.5,1.8,3.8},0x804632);
        body.Oval({23,side*8,152},{2.4,2.4,2.65},0x32221d);
        body.Oval({25.1,side*8-.7,152.9},{.58,.65,.65},0xffedcd,12);
        body.Beam({23.6,side*5.,157},{21.7,side*11.,157.7},.9,hair,10);
    }
    body.Oval({24.1,0,146},{2.7,2.4,2.6},skin);
    body.Oval({23.6,0,141},{.95,2.9,.7},0x743c30);
}

inline void Tunic(Shape& body,int sides,int cloth){
    Tailor(body,sides,0x52372b,{{63,1},{63,28},{64,29},{67,29}});
    Tailor(body,sides,cloth,{{66,29},{68,29.3},{70,28.7},{75,26,2},{76,26.6,2},
        {78,26,2},{82,24.5,-1},{86,23},{91,23},{94,25,-1},{96,25.6,-2},{98,25.1,-2},
        {103,26.5,1},{111,27},{115,26},{119,23},{122,18},{122,10}});
    Tailor(body,sides,0x593929,{{84,24.5},{85,25},{91,24.8},{92,24.3}});
}
inline void Sleeve(Shape& arm,int sides,int cloth,int skin){
    Tailor(arm,sides,cloth,{{-23,9},{-18,9.5},{-13,10},{-11,10.6,1},{-10,10,1},
        {-7,11},{-5,11.4},{-4,10.9},{0,11.5},{4,10.6},{7,8},{9,5},{10,.1}});
    Tailor(arm,sides,0x354854,{{-24,8},{-23.8,9.8},{-20,10},{-19.5,9.5}});
    Tailor(arm,sides,skin,{{-46,5.6},{-42,6},{-31,7.8},{-22,8}});
    arm.Oval({1,0,-49},{7,6,9},skin);
    arm.Oval({6,0,-48},{3.6,4.2,5.2},skin);
}
inline void Boot(Shape& leg,int sides){
    Tailor(leg,sides,0x443d39,{{-48,9},{-37,10},{-35,10.6},{-33,10.1},{-29,11},{-14,11.6},{1,12}});
    Tailor(leg,sides,0x69432e,{{-62,11},{-54,10.4},{-44,11.5},{-43,12.5},{-40,12.5},{-39,10}});
    leg.Oval({6,0,-60},{17,11.5,8},0x6a4530,sides);
    leg.Oval({6,0,-65},{17,11.6,3},0x412d25,sides);
}

inline void WinterCoat(Shape& body,Shape& arm,int sides,int cloth){
    constexpr int fleece=0xeed6aa,leather=0x513328;
    Tailor(body,sides,cloth,{{53,26},{55,32},{65,32},{82,27},{90,27},{97,29},{111,30},{117,29},{123,19},{124,10}});
    Tailor(body,sides,fleece,{{52,29},{53,33},{58,33},{59,31}});
    Tailor(body,sides,leather,{{83,27},{84,28},{91,28},{92,27}});
    body.Oval({28,0,88},{2,6,4},0xe4b45c);
    body.Oval({-13,0,116},{21,29,17},cloth,sides);
    for(int k=0;k<18;k++){
        double a=2*PI*k/18;
        body.Oval({24*cos(a),23*sin(a),122-4*cos(a)},{7,7,7},fleece,12);
    }
    for(double z:{68.,77.,98.,107.}) body.Beam({30,-5,z},{30,5,z},1.7,leather,8);
    Tailor(arm,sides,cloth,{{-43,9},{-30,11},{-24,10.5},{-11,12},{0,13},{6,11},{10,7},{12,.1}});
    Tailor(arm,sides,fleece,{{-45,8},{-44,11},{-38,11},{-37,10}});
    arm.Oval({1,0,-49},{8,7.5,10},leather);
    arm.Oval({7,0,-48},{4,5,6},leather);
}

// A neutral, featureless doll form with the same joint pivots as the outfits.
inline void BareFigure(Shape& body,Shape& arm,Shape& leg,int sides,int skin){
    Tailor(body,sides,skin,{{59,.1},{61,15},{65,21},{73,23},{87,19},{101,22},
        {111,23},{116,22},{120,18},{123,11}});
    Tailor(arm,sides,skin,{{-47,5},{-35,7},{-26,6.6},{-9,8.5},{0,9},{6,6},{8,.1}});
    arm.Oval({1,0,-49},{7,6,9},skin);
    arm.Oval({6,0,-48},{3.6,4.2,5.2},skin);
    Tailor(leg,sides,skin,{{-62,6},{-54,6},{-42,8.5},{-32,8},{-17,10},{0,11},{6,9}});
    leg.Oval({5,0,-62},{15,8,6},skin,sides);
}
}
