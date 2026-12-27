#pragma once
#include "Facets.h"

namespace Meadow::Woodland {
inline int Blend(int a,int b,double t){
    t=FMath::Clamp(t,0.,1.);
    auto channel=[&](int bit){return int(FMath::Lerp(double((a>>bit)&255),double((b>>bit)&255),t))<<bit;};
    return channel(16)|channel(8)|channel(0);
}
inline V Radial(double a,double r,double z){return {r*cos(a),r*sin(a),z};}

// Low-frequency lobes break the outline. Tilt individual whorls to keep light
// and dark planes readable at both observer and follow distances.
inline void Cluster(Shape& shape,V origin,V radius,double twist,int color,int sides=10){
    shape.Sweep(sides,6,color,[&](double a,double t){
        double lat=(t-.5)*(PI-.005);
        double r=cos(lat)*(1+.12*cos(3*a+twist)+.055*sin(5*a+2*t));
        return origin+radius*V(r*cos(a),r*sin(a),sin(lat)+.16*r*cos(a+twist));
    });
}
inline void Tree(Shape& tree,int k,bool full,bool ultra){
    constexpr int leaves[]={0x19604b,0x285e41,0x427b3c,0x5e853b,0x31743a,0x739442};
    double r=19+k%3*3,h=1+.09*sin(2*k);
    V joint=Radial(k,11,166*h),top=Radial(k+.67,23,350*h);
    tree.Beam({0,0,-38},joint,r,0x69402c,full?9:6,.76);
    tree.Beam(joint,top,r*.78,0x795037,full?9:6,.49);
    if(full) for(int j=0;j<5;j++)
        tree.Beam(Radial(j*1.257,48,-7),{0,0,45},9,0x5c3928,5,.65);
    if(k<2){
        for(int layer=0;layer<5;layer++){
            V base=Radial(k+.67,22,145*h+layer*72*h);
            double span=(153-layer*22)*(1+.07*k);
            int tint=Blend(leaves[k],0x77ae54,layer*.115);
            if(!full){tree.Beam(base,base+V(0,0,170*h),span,tint,8,0);continue;}
            tree.Sweep(24,5,tint,[&](double a,double t){
                double needle=cos(8*a+layer*.85);
                double size=span*(1+.15*needle+.09*sin(3*a+layer))*(1-.996*t);
                return base+Radial(a,size,t*165*h+(1-t)*(9*needle+9*sin(2*a)));
            });
            for(int j=0;j<8;j++){
                double a=j*PI/4+layer*.66;
                V tip=base+Radial(a,span*(.88+.12*sin(2*j+layer)),15+12*sin(3*a));
                V stem=base+V(0,0,73);
                if(layer<2) tree.Beam(stem,tip,5,0x573822,5,.28);
                Cluster(tree,FMath::Lerp(stem,tip,.71),{span*.36,span*.36,29},a,
                    Blend(tint,0x8db85b,.09*(j%3)),7);
            }
        }
        return;
    }
    for(int j=0;j<5;j++){
        double a=j*2.4+k;
        V tip=top+Radial(a,77+23*sin(5*a),-48+22*j);
        tree.Beam(joint+V(0,0,13.*j),tip,12,0x71442b,6,.45);
        int tint=Blend(leaves[k],0x98b658,j*.071);
        if(!full){tree.Crown(tip,{111,98,105},tint,6);continue;}
        Cluster(tree,tip,{103,99,94},a,tint);
        int lobes=ultra?5:3;
        for(int l=0;l<lobes;l++){
            double direction=a+2*PI*l/lobes;
            V end=tip+Radial(direction,64,18+37*sin(l*2+a));
            Cluster(tree,end,{61,57,58},direction,Blend(tint,0xa4c568,.15+.12*sin(direction)),8);
        }
    }
    V peak=top+V(0,0,100);
    if(full) Cluster(tree,peak,{114,108,93},k,Blend(leaves[k],0x8db85a,.41),12);
    else tree.Crown(peak,{110,105,90},leaves[k]);
}
inline void Blade(Shape& s,V p,V reach,double w,int tint,int segments=4){
    V across=V(-reach.Y,reach.X,0).GetSafeNormal()*w;
    auto edge=[&](double t,double side){
        return p+V(reach.X*t*t,reach.Y*t*t,reach.Z*(1.55*t-.55*t*t))+
            across*(side*(1-t)*(.7+.6*sin(PI*t)));
    };
    for(int j=0;j<segments;j++){
        double t=double(j)/segments,u=double(j+1)/segments;
        int shade=Blend(0x244528,tint,.48+.52*t);
        s.Face(edge(t,-1),edge(t,1),edge(u,-1),shade);
        if(j+1<segments) s.Face(edge(t,1),edge(u,1),edge(u,-1),shade);
    }
}
inline void Shrub(Shape& s){
    for(int j=0;j<9;j++){
        double a=j*2.4;
        V tip=Radial(a,24+j*2,36+14*sin(a*3));
        s.Beam({0,0,-3},tip,2.4,0x5c4225,4,.35);
        Cluster(s,tip,{26,25,24},a,j%2?0x417932:0x538b31,7);
        for(int l=0;l<8;l++) Blade(s,tip,Radial(l*.785+a,26,17+12*sin(l*4.)),
            8,l%2?0x86ab39:0x589526,3);
    }
}
inline void Fern(Shape& s){
    for(int j=0;j<7;j++){
        double a=j*2.4;
        V d=Radial(a,43,0);
        auto stem=[&](double t){return d*t+V(0,0,39*sin(t*2.25)-4);};
        for(int k=0;k<6;k++){
            double t=k/6.;
            s.Beam(stem(t),stem(t+1./6),.84,0x688d36,3);
            for(double side:{-1.,1.}) Blade(s,stem(t),Radial(a+side*.93,19-10*t,10-8*t),4,
                j%2?0x6da33e:0x529036,2);
        }
    }
}
inline void Stone(Shape& rock){
    rock.Sweep(10,6,0x837d71,[](double a,double t){
        double lat=(t-.5)*(PI-.003);
        double r=pow(cos(lat),.5)*(1+.11*sin(a*3)+.08*cos(5*a));
        return V(65*r*cos(a)+13*t,51*r*sin(a),16+44*sin(lat)+r*11*cos(a+.8));
    });
    Cluster(rock,{-31,2,58},{23,28,5},.6,0x62733a,8);
    rock.Crown({44,23,4},{30,32,28},0xa49a80,7);
    rock.Crown({-24,-49,2},{25,16,19},0x646358,6);
}
inline void Timber(Shape& wood,double length,double radius){
    wood.Beam({0,-length,0},{0,length,0},radius,0x71442c,10,.94);
    for(double side:{-1.,1.}){
        V end(0,side*length,0);
        wood.Beam(end,end+V(0,side,0),radius*.84,0xd5a36b,10);
        wood.Beam(end+V(0,side,0),end+V(0,side*1.25,0),radius*.52,0xb47c49,10);
    }
    for(int i=0;i<5;i++){
        V offset(radius*.94*cos(i*1.26),0,radius*.94*sin(i*1.26));
        wood.Beam(offset-V(0,.84*length,0),offset+V(0,.71*length,0),1.25,0x915736,4,.45);
    }
}
}
