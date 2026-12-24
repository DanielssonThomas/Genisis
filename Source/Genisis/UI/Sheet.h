#pragma once
#include "CanvasItem.h"
#include "Styling/CoreStyle.h"

// All controls use the same design units for drawing and hit testing.
namespace CampUI {
inline float ease(float t){return t*t*(3-2*t);}
inline void slide(float& t,bool open,float dt){
    t=FMath::Clamp(t+(open?1:-1)*dt/.21f,0.f,1.f);
}
inline const FLinearColor Ink(.014f,.039f,.046f,.985f),Field(.034f,.077f,.083f),
    Hovered(.058f,.128f,.134f),Mint(.37f,.85f,.65f),Paper(.92f,.96f,.9f),
    Muted(.48f,.64f,.62f),Gold(1.f,.65f,.25f),Rule(.085f,.156f,.16f);
inline FString str(const std::string& value){return UTF8_TO_TCHAR(value.c_str());}
inline FString number(int n){return FString::FromInt(n);}
inline FString percent(double n){return FString::Printf(TEXT("%.0f%%"),100*n);}
inline FString stamp(int t){return FString::Printf(TEXT("%02d:%02d"),(t/60)%12,t%60);}
inline FString who(const Clearing::Person& p){return str(p.name)+FString::Printf(TEXT("  #%02d"),p.id);}
inline const TCHAR* task(const Clearing::Person& p){
    if(p.collapse) return TEXT("Recovering");
    if(p.job.type==Clearing::Lesson) return TEXT("Learning together");
    if(p.job.type==Clearing::Design) return TEXT("Designing a home");
    if(p.job.type>=100) return TEXT("Improving home");
    if(p.job.type==80) return TEXT("Cooking");
    if(p.job.type==79) return TEXT("Waiting");
    if(p.job.type>=0) return TEXT("Experimenting");
    const TCHAR* verbs[]={TEXT("Planning"),TEXT("Getting water"),TEXT("Foraging"),TEXT("Resting"),
        TEXT("Gathering wood"),TEXT("Delivering wood"),TEXT("Lifting a pole"),TEXT("Hauling together"),
        TEXT("Building shelter"),TEXT("Seeking rest"),TEXT("Collecting materials")};
    return verbs[p.task];
}
inline const TCHAR* climate(const Storm& s){
    if(s.rain()) return TEXT("Rain");
    if(s.windy()) return TEXT("Wind");
    if(s.freeze()) return TEXT("Cold");
    return s.time>=s.start-120 && s.time<s.start ? TEXT("Clouds") : TEXT("Clear");
}
inline const TCHAR* agreement(int kind){
    const TCHAR* names[]={TEXT("Help"),TEXT("Breach"),TEXT("Gift"),TEXT("Apology"),TEXT("Invitation"),
        TEXT("Camp"),TEXT("Talk"),TEXT("Haul"),TEXT("Departure"),TEXT("Design"),TEXT("Lesson")};
    return names[kind];
}
inline FString result(int outcome){
    const TCHAR* names[]={TEXT("Broken"),TEXT("Unsuccessful"),TEXT("Open"),TEXT("Kept")};
    return names[outcome+2];
}

struct Caption : FCanvasTextStringViewItem {
    Caption(FVector2D pos,FStringView value,const FSlateFontInfo& face,FLinearColor ink)
        :FCanvasTextStringViewItem(pos,value,face,ink){
        // Canvas still consults UFont for the cache type, even with an explicit Slate face.
        Font=GEngine->GetSmallFont();
    }
    FVector2D size() const {return GetTextSize(1.f);}
};

struct Sheet {
    AHUD& hud;
    UCanvas& canvas;
    float scale,w,h,mx=-1,my=-1;
    bool click;
    FString hint;

    Sheet(AHUD& view,UCanvas* surface):hud(view),canvas(*surface){
        scale=FMath::Min3(canvas.SizeX/1060.f,canvas.SizeY/700.f,FMath::Max(1.f,canvas.SizeY/880.f));
        scale=FMath::Max(.01f,scale);
        w=canvas.SizeX/scale;
        h=canvas.SizeY/scale;
        auto* pc=hud.GetOwningPlayerController();
        if(pc->GetMousePosition(mx,my)){mx/=scale;my/=scale;}
        click=pc->WasInputKeyJustPressed(EKeys::LeftMouseButton);
    }
    bool over(float x,float y,float width,float height) const {
        return mx>=x && my>=y && mx<x+width && my<y+height;
    }
    bool hit(float x,float y,float width,float height) const {return click && over(x,y,width,height);}
    void box(float x,float y,float width,float height,FLinearColor fill,float radius=0){
        if(width<=0 || height<=0) return;
        float l=FMath::RoundToFloat(x*scale),t=FMath::RoundToFloat(y*scale);
        float b=FMath::RoundToFloat((y+height)*scale),d=FMath::RoundToFloat((x+width)*scale)-l;
        int r=FMath::FloorToInt(FMath::Min3(radius*scale,d/2,(b-t)/2));
        for(int i=0;i<r;i++){
            float v=r-i-.5f;
            float edge=r-FMath::Sqrt(r*r-v*v);
            float pad=FMath::CeilToFloat(edge);
            if(pad>edge){
                auto soft=fill;
                soft.A*=pad-edge;
                for(float dx:{l+pad-1,l+d-pad}){
                    hud.DrawRect(soft,dx,t+i,1,1);
                    hud.DrawRect(soft,dx,b-1-i,1,1);
                }
            }
            hud.DrawRect(fill,l+pad,t+i,d-2*pad,1);
            hud.DrawRect(fill,l+pad,b-1-i,d-2*pad,1);
        }
        if(b>t+2*r) hud.DrawRect(fill,l,t+r,d,b-t-2*r);
    }
    void panel(float x,float y,float width,float height){
        box(x,y+4,width,height,FLinearColor(0,0,0,.16f),17);
        box(x,y,width,height,Ink,17);
    }
    void line(float x,float y,float x2,float y2,FLinearColor color,float thickness=2){
        hud.DrawLine(x*scale,y*scale,x2*scale,y2*scale,color,thickness*scale);
    }
    void emblem(float x,float y){
        box(x+24,y+1,9,9,Gold,5);
        for(int i=0;i<2;i++){
            float cx=x+10+15*i,top=y+3+i*9;
            for(int j=0;j<3;j++){
                float spread=5+j*2,sy=top+j*6;
                line(cx-spread,sy+8,cx,sy,Mint,2.4f);
                line(cx,sy,cx+spread,sy+8,Mint,2.4f);
            }
            line(cx,top+15,cx,top+24,Mint,2.4f);
        }
    }
    FSlateFontInfo font(float pt,bool bold) const {
        return FCoreStyle::GetDefaultFontStyle(bold?TEXT("Bold"):TEXT("Regular"),FMath::RoundToFloat(pt*scale));
    }
    float measure(FStringView value,const FSlateFontInfo& face) const {
        return Caption(FVector2D::ZeroVector,value,face,Paper).size().X/scale;
    }
    // Place around a vertical centre. Long values get a measured ellipsis and a full hover readout.
    void text(float x,float cy,float width,const FString& value,FLinearColor ink=Paper,float pt=12,bool bold=false,int align=0){
        if(value.IsEmpty() || width<4) return;
        auto face=font(pt,bold);
        FStringView view(value);
        FString shortText;
        float size=measure(view,face);
        if(size>width){
            int lo=0,hi=value.Len();
            float limit=width-measure(TEXT("..."),face);
            while(lo<hi){
                int mid=(lo+hi+1)/2;
                if(measure(view.Left(mid),face)<=limit) lo=mid;
                else hi=mid-1;
            }
            shortText=value.Left(lo)+TEXT("...");
            view=FStringView(shortText);
            size=measure(view,face);
            if(over(x,cy-13,width,26)) hint=value;
        }
        Caption item(FVector2D::ZeroVector,view,face,ink);
        item.Position={double(FMath::RoundToInt((x+(width-size)*align*.5f)*scale)),
                       double(FMath::RoundToInt(cy*scale-item.size().Y*.5))};
        canvas.DrawItem(item);
    }
    void heading(float x,float y,float width,const FString& value){text(x,y,width,value,Mint,10,true);}
    bool button(float x,float y,float width,float height,const FString& value,bool active=false,const FString& detail=FString()){
        bool hovered=over(x,y,width,height);
        box(x,y,width,height,active?Mint:hovered?Hovered:Field,8);
        text(x+4,y+height/2,width-8,value,active?Ink:Paper,11,true,1);
        if(hovered && !detail.IsEmpty()) hint=detail;
        return click && hovered;
    }
    template<int N>
    int tabs(float x,float y,float width,const TCHAR* const (&titles)[N],int selected,float& cursor,float dt){
        float slot=(width-6)/N;
        if(hit(x,y,width,38)) selected=FMath::Clamp(int((mx-x-3)/slot),0,N-1);
        if(cursor<0) cursor=selected;
        cursor=FMath::Lerp(cursor,float(selected),1-FMath::Exp(-24*dt));
        box(x,y,width,38,Field,11);
        box(x+3+slot*cursor,y+3,slot,32,Mint,8);
        for(int i=0;i<N;i++){
            float left=x+3+i*slot;
            text(left,y+19,slot,titles[i],FMath::Abs(i-cursor)<.5f?Ink:over(left,y,slot,38)?Mint:Paper,11,true,1);
        }
        return selected;
    }
    bool close(float x,float y){
        bool hovered=over(x,y,30,30);
        if(hovered) box(x,y,30,30,Hovered,8);
        line(x+10,y+10,x+20,y+20,Paper);
        line(x+20,y+10,x+10,y+20,Paper);
        return click && hovered;
    }
    void pair(float x,float y,float width,const FString& key,const FString& value,FLinearColor color=Paper){
        text(x,y,width*.46f,key,Muted,11);
        text(x+width*.46f,y,width*.54f,value,color,12,true,2);
    }
    void meter(float x,float y,float width,double value,FLinearColor color){
        box(x,y,width,6,Rule,3);
        box(x,y,width*FMath::Clamp(value,0.,1.),6,color,3);
    }
    void tooltip(){
        if(hint.IsEmpty()) return;
        auto face=font(11,false);
        float width=FMath::Min(390.f,measure(hint,face)+2.f);
        TArray<FString> rows;
        FStringView rest(hint);
        while(rest.Len() && rows.Num()<12){
            int cut=FMath::Min(rest.Len(),80);
            while(cut>1 && measure(rest.Left(cut),face)>width) --cut;
            if(cut<rest.Len()){
                int space=cut;
                while(space && rest[space-1]!=' ') --space;
                if(space) cut=space;
            }
            rows.Add(FString(rest.Left(cut)));
            rest.RightChopInline(cut);
        }
        float tall=16+rows.Num()*21;
        float x=FMath::Clamp(mx-16,6.f,w-width-34),y=my+tall+22>h?my-tall-12:my+18;
        box(x,y,width+26,tall,Paper,9);
        for(int i=0;i<rows.Num();i++) text(x+13,y+18+i*21,width,rows[i],Ink,11);
    }
};
}
