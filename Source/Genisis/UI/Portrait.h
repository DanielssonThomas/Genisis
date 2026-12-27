#pragma once
#include "../SettlerPalette.h"

namespace CampUI {
// Same appearance index and palette as Grove. All portrait sizes share one silhouette.
inline void portrait(Sheet& ui,float x,float y,float size,const Clearing::Person& person){
    auto tint=[](int rgb){return FLinearColor::FromSRGBColor(FColor(rgb>>16,(rgb>>8)&255,rgb&255));};
    int style=FMath::Clamp(int(person.style),0,7);
    auto cloth=tint(SettlerPalette::cloth[style]);
    auto hair=tint(SettlerPalette::hair[(style*3+style/4)%4]);
    auto skin=tint(SettlerPalette::skin[style%4]);
    auto tile=[&](float a,float b,float w,float h,float r,FLinearColor c){
        float u=size/32;
        ui.box(x+a*u,y+b*u,w*u,h*u,c,r*u);
    };
    tile(0,0,32,32,6,tint(0x515640));
    tile(4,22,24,10,4,cloth);
    tile(11,19,10,8,3,skin*.72f+FLinearColor(0,0,0,.28f));
    if(person.female) tile(18,1,11,10,5,hair);
    tile(5,11,22,8,4,skin);
    tile(7,6,18,18,7,skin);
    tile(5,4,22,9,4,hair);
    tile(8,3,13,6,3,hair*1.16f);
    tile(6,9,4,7,2,hair);
    tile(11,15,2,3,1,Ink);
    tile(19,15,2,3,1,Ink);
    tile(14,20,4,1,0,tint(0x713725));
}
}
