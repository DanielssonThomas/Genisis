#pragma once
namespace CampUI {
enum class Symbol { World,People,Save,Settings,Book,Heart };
inline void icon(Sheet& ui,Symbol kind,float x,float y,FLinearColor ink=Paper){
    auto stroke=[&](float a,float b,float c,float d){ui.line(x+a,y+b,x+c,y+d,ink,1.4f);};
    auto ring=[&](float a,float b,float rx,float ry){
        for(int i=0;i<16;i++){
            float t=PI*i/8.f,n=PI*(i+1)/8.f;
            stroke(a+rx*cosf(t),b+ry*sinf(t),a+rx*cosf(n),b+ry*sinf(n));
        }
    };
    switch(kind){
    case Symbol::World:
        ring(0,0,8,8);ring(0,0,3.5f,8);
        for(int h:{-3,3}) stroke(-7,h,7,h);
        break;
    case Symbol::People:
        ring(-3,-4,3,3);ring(5,-3,2,2);
        stroke(-9,6,-8,2);stroke(-8,2,-3,1);stroke(-3,1,2,2);stroke(2,2,3,6);
        stroke(5,2,8,3);stroke(8,3,9,6);
        break;
    case Symbol::Save:
        stroke(-7,-7,4,-7);stroke(4,-7,7,-4);stroke(7,-4,7,7);stroke(7,7,-7,7);stroke(-7,7,-7,-7);
        stroke(-3,-7,-3,-2);stroke(-3,-2,3,-2);stroke(3,-2,3,-7);
        stroke(-4,7,-4,2);stroke(-4,2,4,2);stroke(4,2,4,7);
        break;
    case Symbol::Settings:
        ring(0,0,6,6);ring(0,0,2,2);
        for(int i=0;i<8;i++){
            float a=PI*i/4;
            stroke(6*cosf(a),6*sinf(a),9*cosf(a),9*sinf(a));
        }
        break;
    case Symbol::Book:
        for(float d:{-8.f,8.f}){
            stroke(0,-5,d,-7);stroke(d,-7,d,5);stroke(d,5,0,7);
        }
        stroke(0,-5,0,7);
        break;
    case Symbol::Heart:
        for(float d:{-1.f,1.f}){
            stroke(0,-4,4*d,-7);stroke(4*d,-7,8*d,-5);stroke(8*d,-5,8*d,0);stroke(8*d,0,0,8);
        }
        break;
    }
}
}
