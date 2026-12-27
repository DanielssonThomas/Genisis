#pragma once
#include "CoreMinimal.h"

namespace Meadow {
enum Effect { Lighting=1, Reflections=2, Undergrowth=4, Shadows=8, Atmosphere=16 };
inline constexpr int AllEffects=Lighting|Reflections|Undergrowth|Shadows|Atmosphere;
inline constexpr int Effects[]={Shadows,Shadows,Shadows|Undergrowth,AllEffects};
struct Quality {
    const TCHAR* Name;
    int Scale,AA,Shadow,ShadowSize,Facets,FPS;
    float TextureBias,ShadowReach;
    int StandSamples,GrassSamples,Anisotropy;
};
inline constexpr Quality Levels[]={
    {TEXT("Low"),75,1,2,512,8,24,1.f,55000,4,3200,2},
    {TEXT("Medium"),85,1,3,1024,12,40,.5f,80000,6,6200,4},
    {TEXT("High"),100,2,4,2048,32,60,0,110000,9,11500,8},
    {TEXT("Ultra"),100,2,5,4096,48,120,0,150000,12,11500,16}
};
// Per-user presentation settings, separate from the saved simulation.
struct Scenery {
    int Resolution=2,Textures=2,Geometry=2,Shadow=2,Foliage=2,Animation=2,ShadowDistance=2;
    void Preset(int tier){Each([tier](const TCHAR*,int& value,int){value=tier;});}
    template<class Visitor> void Each(Visitor visit){
        visit(TEXT("Scale"),Resolution,Resolution);
        visit(TEXT("Textures"),Textures,Textures);
        visit(TEXT("Geometry"),Geometry,Geometry);
        visit(TEXT("Shadow"),Shadow,Shadow);
        visit(TEXT("Horizon"),Foliage,Foliage); // Keep the original display key.
        // Old profiles tied animation to geometry and shadow reach to quality.
        visit(TEXT("Animation"),Animation,Geometry);
        visit(TEXT("ShadowDistance"),ShadowDistance,Shadow);
    }
};
}
