#pragma once

// Render-only proportions. No RNG state, palette index, outfit or animation
// choice contributes to the identity of a settler.
namespace LakeArt {
struct Silhouette {
    double height;
    float build,shoulders,torso,face,bearing,cut;
};
inline Silhouette Study(int n){
    constexpr Silhouette samples[]={
        {1.,0,0,0,0,0,0},
        {.927,.96f,.9f,.16f,0,.28f,.22f},
        {1.073,.04f,.04f,.94f,1,.05f,.89f},
        {.993,.68f,.27f,.75f,.63f,.99f,1}
    };
    return samples[n];
}
inline Silhouette Resident(unsigned seed,unsigned id){
    unsigned key=seed+0x9e3779b9u*id;
    auto trait=[&](){
        key=key*1664525u+1013904223u;
        return float(key>>16)/65535.f;
    };
    return {.927+.146*trait(),trait(),trait(),trait(),trait(),trait(),trait()};
}
}
