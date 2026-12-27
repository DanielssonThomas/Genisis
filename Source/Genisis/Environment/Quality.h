#pragma once
#include "CoreMinimal.h"

namespace Meadow {
enum Effect { Lighting=1, Reflections=2, Undergrowth=4, Shadows=8, Atmosphere=16 };
inline constexpr int Effects[]={Shadows,Shadows,Shadows|Undergrowth,Lighting|Reflections|Undergrowth|Shadows|Atmosphere};
struct Quality {
    const TCHAR* Name;
    int Scale,AA,Shadow,ShadowSize,Facets,FPS;
    float TextureBias,ShadowReach;
    int StandSamples;
};
inline constexpr Quality Levels[]={
    {TEXT("Low"),75,1,2,512,8,24,1.f,55000, 4},
    {TEXT("Medium"),85,1,3,1024,12,40,.5f,80000, 6},
    {TEXT("High"),100,2,4,2048,32,60,0,110000, 9},
    {TEXT("Ultra"),100,2,5,4096,48,120,0,150000,12}
};
// Per-user presentation settings, separate from the saved simulation.
struct Scenery {
    int Resolution=2,Textures=2,Geometry=2,Shadow=2,Horizon=2;
    void Preset(int tier){Resolution=Textures=Geometry=Shadow=Horizon=tier;}
    template<class Visitor> void Each(Visitor visit){
        visit(TEXT("Scale"),Resolution);
        visit(TEXT("Textures"),Textures);
        visit(TEXT("Geometry"),Geometry);
        visit(TEXT("Shadow"),Shadow);
        visit(TEXT("Horizon"),Horizon);
    }
};
}
