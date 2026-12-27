#pragma once
#include "Facets.h"

namespace Meadow::Sculpt {
inline double Bell(double x){return exp(-x*x);}

// A flattened, tapered cross section on a curve. The radial vector keeps
// the broad side against the underlying surface even when the path twists.
template<class Path>
void Ribbon(Shape& shape,int tint,int steps,V centre,double width,double depth,Path path){
    shape.Sweep(9,steps,tint,[&](double angle,double t){
        V p=path(t);
        V along=(path(FMath::Min(1.,t+.001))-path(FMath::Max(0.,t-.001))).GetSafeNormal();
        V across=((p-centre)^along).GetSafeNormal();
        V up=along^across;
        double taper=.025+.975*pow(FMath::Max(0.,sin(PI*t)),.56)*(1.13-.26*t);
        return p+(across*(width*cos(angle))+up*(depth*sin(angle)))*taper;
    });
}

inline void Hair(Shape& head,int hair,int style){
    const bool tied=style%2!=0;
    const int cut=style/2;
    const double sweep=cut==0 || cut==3?1.:-1.;
    const double lift[]={1.3,2.4,.65,1.8};
    const V centre(-1,0,152);
    // Each lock shares the same hairline and follows a meridian towards the
    // gathering point. Bending the whole field keeps neighbouring locks ordered.
    const double tilt=tied?.66:.32;
    auto flow=[&](double a,double t){
        double front=cos(a);
        double line=-.19+.65*front+.06*cos(3*a)+.055*sweep*sin(2*a)
            -.055*Bell((front-.43)/.31)+.046*Bell(front/.32);
        double latitude=FMath::Lerp(line,PI*.5-.001,t);
        double bend=sweep*(.24+.04*cut)*sin(t*PI)*(.6+.4*front);
        double azimuth=a+bend;
        double lean=tilt*t*t*(3-2*t);
        double x=cos(latitude)*cos(azimuth),z=sin(latitude);
        return V(x*cos(lean)-z*sin(lean),cos(latitude)*sin(azimuth),z*cos(lean)+x*sin(lean));
    };
    auto shell=[&](double a,double t,double depth){
        V d=flow(a,t);
        double volume=lift[cut]*FMath::Max(0.,d.X)*sin(PI*t);
        return centre+d*V(27+depth,24.5+depth,27+volume+depth);
    };
    // Shift the part across the brow. Sweep broad ridges from it across the
    // temple, blending to finer upward gathers behind the ear.
    auto contour=[&](double a,double t){
        double u=sweep*a;
        double front=FMath::SmoothStep(-.55,.65,cos(a));
        double part=.45+.075*cut;
        double offset=atan2(sin(u-part),cos(u-part));
        double root=sqrt(offset*offset+.025);
        double arc=root*(.31+.09*cut)+.14*sin(root*2.7);
        double phase=(tied?14.:11.)*a+1.23*sin(3*a+.32*cut)+.48*cos(5*a)
            +sweep*(1.55*sin(t*PI)+.57*sin(2*a+t*PI));
        double ridge=.5+.5*cos(phase+.32*sin(phase));
        double gathered=(1.65+.55*sin(2*a+.41))*pow(ridge,.62)*sin(PI*t);
        double fringe=FMath::SmoothStep(0.,.14,t)*FMath::SmoothStep(0.,.45,1-t);
        double f=22*t+5.8*arc+1.1*sin(6*t+arc)+.55*sin(2*u);
        double wave=.5+.5*cos(f+.54*sin(f));
        double volume=fringe*(1.8+.78*wave-1.15*Bell(offset/.16));
        double depth=FMath::Lerp(gathered,volume,front)-5*(1-FMath::SmoothStep(0.,.085,t));
        return depth;
    };
    head.Sweep(120,32,hair,[&](double a,double t){
        return shell(a,t,contour(a,t));
    });
    // Work in scalp coordinates so each lock sits flush from root to tip.
    for(int k=0;k<5;k++){
        double side=k>=3?1.:-1.;
        int row=k%3;
        double width=row==0?.099:row==1?.127:.089;
        head.Sweep(10,24,hair+(k%2+1)*0x030201,[&](double q,double v){
            double taper=pow(FMath::Max(.0001,sin(PI*v)),.64);
            double a=sweep*(.38+.075*cut+side*v*(2.28+row*.19));
            double t=.145+.19*row+.145*(1-v)-(.095+.035*row)*sin(PI*v)
                +(tied?.42:.23)*v*v+.032*cos(row*2.+5*v);
            t+=width*cos(q)*taper;
            double height=(1.34+.31*cos(k*2.7))*taper*side*sweep*sin(q)-.32;
            return shell(a,t,contour(a,t)+height);
        });
    }
    if(!tied) return;
    V knot(-18,0,178+cut*.75);
    // Gather the bun around a tilted axis. Sweep the ridges into the tuck
    // without placing a raised tube across the silhouette.
    head.Sweep(48,24,hair,[&](double a,double t){
        double lat=(t-.5)*(PI-.002),r=cos(lat);
        double wave=6*a+sweep*(8*t+1.6*sin(PI*t))+.87*sin(2*a+.5);
        double width=1+.092*cos(wave)*r+.042*cos(3*a)*r;
        V p(15*r*cos(a)*width,14*r*sin(a)*width,13.4*sin(lat)-1.6*pow(t,9));
        return knot+FRotator(32,0,24*sweep).RotateVector(p);
    });
}

inline void Head(Shape& head,int skin,int hair,int style){
    // Concentrate the lattice at the centre of the face for the nose and lips.
    head.Sweep(56,36,skin,[](double a,double t){
        a-=.65*sin(a);
        double lat=(t-.5)*(PI-.002),r=cos(lat);
        double jaw=FMath::SmoothStep(.05,.52,t);
        double y=(16+6*jaw)*r*sin(a),z=151+26*sin(lat);
        double x=3-4*t+(21+3*jaw)*r*cos(a);
        double nose=2.35*Bell(y/2.65)*Bell((z-146)/2.8)+1.15*Bell(y/1.6)*Bell((z-149)/4.3);
        double cheek=1.1*Bell((fabs(y)-10)/5)*Bell((z-146)/4);
        double chin=1.5*Bell(y/8)*Bell((z-133)/5);
        x+=FMath::Max(0.,cos(a))*(nose+cheek+chin+.45*Bell(y/4)*Bell((z-141)/2));
        return V(x,y,z);
    });
    Hair(head,hair,style);
    for(double side:{-1.,1.}){
        head.Oval({23,side*8,152},{2.4,2.4,2.65},0x32221d,16);
        head.Oval({25.1,side*8-.7,152.9},{.58,.65,.65},0xffedcd,10);
        Ribbon(head,hair,9,{0,0,151},.85,.68,[&](double t){
            double y=4.1+t*8.6;
            return V(24.65-.029*y*y,side*y,157+.8*t+.75*sin(t*PI));
        });
        V ear(1,side*21,146);
        head.Oval(ear,{4.2,3.9,5.8},skin,14);
        head.Oval(ear+V(2,side*2.7,.3),{1.7,1.1,3.3},0x91513e,12);
        Ribbon(head,skin,11,ear,1,.95,[&](double t){
            double a=4.1*t-.9;
            return ear+V(2+1.7*cos(a),side*3,3.9*sin(a));
        });
    }
    Ribbon(head,0x663426,12,{0,0,151},.53,.56,[](double t){
        double y=7*t-3.5;
        return V(24.12-.029*y*y,y,140.9+.068*y*y);
    });
}
}
