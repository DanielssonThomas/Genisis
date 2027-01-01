#pragma once
#include "CanvasItem.h"
#include "Styling/CoreStyle.h"

// All controls use the same design units for drawing and hit testing.
namespace CampUI {
inline float ease(float t){return t*t*(3-2*t);}
inline void slide(float& t,bool open,float dt){
    t=FMath::Clamp(t+(open?1:-1)*dt/.21f,0.f,1.f);
}
inline const FLinearColor Ink(.018f,.018f,.018f,.985f),Field(.034f,.034f,.034f),
    Hovered(.069f,.072f,.066f),Mint(.48f,.72f,.33f),Paper(.92f,.92f,.9f),
    Muted(.52f,.52f,.49f),Gold(1.f,.65f,.25f),Rule(.085f,.085f,.085f);
inline constexpr float Corner=4,Control=26,Body=10,Secondary=9,Section=12;
struct Workspace {
    float x,y,w,h,body,foot,rail;
    Workspace(float width,float height):x(width*.025f),y(height*.04f),
        w(width-2*x),h(height-2*y),body(y+54),foot(y+h-72),rail(w*.15f){}
};
inline FString str(const std::string& value){return UTF8_TO_TCHAR(value.c_str());}
inline FString number(int n){return FString::FromInt(n);}
template<typename Field>
inline void timberRows(Field field,const TCHAR* label,const Clearing::TimberBatch& stock,int total){
    for(int k=0;k<Clearing::Unsorted;++k){
        int n=stock.count[k];
        if(n) field(label,number(n)+TEXT(" × ")+str(Clearing::timber(Clearing::Wood(k)).name));
        total-=n;
    }
    if(total) field(label,number(total)+TEXT(" × unsorted"));
}
inline int bond(double n){return FMath::Clamp(FMath::RoundToInt(n*99),0,99);}
inline FString percent(double n){return FString::Printf(TEXT("%.0f%%"),100*n);}
inline FString stamp(int t){return FString::Printf(TEXT("%02d:%02d"),(t/30)%24,(t%30)*2);}
inline FString residentSuffix(const Clearing::Person& p){return FString::Printf(TEXT("  #%02d"),p.id);}
inline FString who(const Clearing::Person& p){return str(p.fullName())+residentSuffix(p);}
inline const TCHAR* task(const Clearing::Person& p){
    if(p.collapse) return TEXT("Recovering");
    if(p.job.type==Clearing::Lesson) return TEXT("Learning together");
    if(p.job.type==Clearing::Design) return TEXT("Designing a home");
    if(p.job.type>=100) return TEXT("Improving home");
    if(p.job.type==Clearing::Storm::DressStone) return TEXT("Dressing stone");
    if(p.job.type==Clearing::Storm::FitMasonry) return TEXT("Fitting masonry");
    if(p.job.type==Clearing::Storm::MakeAxe) return TEXT("Making stone axe");
    if(auto recipe=Clearing::Storm::preservationJob(p.job.type)) return recipe->fuel?TEXT("Smoking fruit"):TEXT("Drying fruit");
    if(p.job.type==80) return p.simmering?TEXT("Root and pulse stew"):p.cookingOutside()?TEXT("Campfire meal"):TEXT("Cooking");
    if(p.job.type==79) return TEXT("Waiting");
    if(p.job.type>=0) return TEXT("Experimenting");
    const TCHAR* verbs[]={TEXT("Planning"),TEXT("Getting water"),TEXT("Foraging"),TEXT("Resting"),
        TEXT("Gathering wood"),TEXT("Delivering wood"),TEXT("Lifting a pole"),TEXT("Hauling together"),
        TEXT("Building shelter"),TEXT("Seeking rest"),TEXT("Collecting materials"),TEXT("Exploring")};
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
        TEXT("Camp"),TEXT("Talk"),TEXT("Haul"),TEXT("Departure"),TEXT("Design"),TEXT("Lesson"),TEXT("Household"),TEXT("Late timber"),TEXT("Timber for currency")};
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
    AStormView& hud;
    UCanvas& canvas;
    float scale,w,h,mx=-1,my=-1;
    bool click;
    FString hint;

    Sheet(AStormView& view,UCanvas* surface):hud(view),canvas(*surface){
        scale=FMath::Min3(canvas.SizeX/1060.f,canvas.SizeY/700.f,FMath::Max(1.f,canvas.SizeY/880.f));
        static const float preference=[](){
            float factor=1;
            FParse::Value(FCommandLine::Get(),TEXT("UIScale="),factor);
            return FMath::Clamp(factor,.8f,1.35f);
        }();
        scale=FMath::Max(.01f,FMath::Min3(scale*.86f*preference,canvas.SizeX/1200.f,canvas.SizeY/800.f));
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
    bool focus(float x,float y,float width,float height){
        if(!hud.Traverse || hud.ControlCount++!=hud.FocusIndex) return false;
        box(x-2,y-2,width+4,height+4,Mint,Corner);
        return hud.GetOwningPlayerController()->WasInputKeyJustPressed(EKeys::SpaceBar);
    }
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
    Workspace workspace() const {return Workspace(w,h);}
    void panel(float x,float y,float width,float height){
        box(x,y+3,width,height,FLinearColor(0,0,0,.2f),Corner);
        box(x,y,width,height,Rule,Corner);
        box(x+1,y+1,width-2,height-2,Ink,Corner);
    }
    void line(float x,float y,float x2,float y2,FLinearColor color,float thickness=2){
        hud.DrawLine(x*scale,y*scale,x2*scale,y2*scale,color,thickness*scale);
    }
    // Tiny vector pictograms stay sharp at every HUD scale, without an emoji font.
    void activity(float x,float y,int symbol,float age){
        using namespace Clearing;
        float alpha=FMath::Clamp((3.2f-age)*2.5f,0.f,1.f);
        auto tint=[&](FLinearColor c){c.A*=alpha;return c;};
        y-=2*FMath::Sin(age*5);
        box(x-20,y-18,40,36,tint(Ink),13);
        auto stroke=[&](float a,float b,float c,float d,FLinearColor color,float width=2.4f){
            line(x+a,y+b,x+c,y+d,tint(color),width);
        };
        auto dot=[&](float a,float b,float r,FLinearColor color){
            box(x+a-r,y+b-r,r*2,r*2,tint(color),r);
        };
        float pulse=FMath::Sin(age*8);
        if(symbol==Gather || symbol==Study){
            stroke(-4,1,-4,11,Gold,3);
            for(int j=0;j<3;j++){
                float dy=-11+j*5,r=4+j*2;
                stroke(-4-r,dy+7,-4,dy,Mint,3);
                stroke(-4,dy,-4+r,dy+7,Mint,3);
            }
            float ax=7+3*pulse,ay=1-5*pulse;
            stroke(13,10,ax,ay,Gold,2.5f);
            stroke(ax-3,ay+2,ax+2,ay-2,Paper,5);
        } else if(symbol==Drink){
            FLinearColor blue(.2f,.68f,1.f);
            dot(0,3,7,blue);
            for(int j=0;j<6;j++) stroke(-j,-10+j*2,j+1,-10+j*2,blue);
            dot(-3,4,1.7f,Paper);
        } else if(symbol==Eat){
            dot(-3,2,7,FLinearColor(1.f,.24f,.16f));dot(3,2,7,FLinearColor(1.f,.34f,.18f));
            stroke(0,-4,0,-10,Gold);stroke(1,-7,7,-10,Mint,4);
        } else if(symbol==Build){
            stroke(-11,0,0,-10,Gold,3);stroke(0,-10,11,0,Gold,3);
            stroke(-8,0,-8,9,Paper);stroke(8,0,8,9,Paper);stroke(-9,9,9,9,Paper);
            stroke(0,9,0,2,Mint,5);
        } else if(symbol==Carry || symbol==Deliver || symbol==Lift){
            for(int j=0;j<2;j++){
                float dy=j*9-3;
                stroke(-10,dy+2,10,dy-3,Gold,7);dot(-9,dy+2,3.8f,Paper);dot(-9,dy+2,1.7f,Gold);
            }
        } else if(symbol==Rest || symbol==Sleep){
            dot(-1,0,10,Gold);dot(4,-4,9,Ink);dot(8,-5,2+pulse*.5f,Paper);
        } else if(symbol==Walk){
            for(int side:{-1,1}){
                float dy=pulse*4*side;
                stroke(5*side,dy-5,5*side,dy+1,Mint,6);
                dot(5*side,dy+6,2.6f,Mint);
            }
        } else if(symbol==99){
            for(int j=0;j<3;j++){
                float a=j*1.0472f;
                stroke(-10*cosf(a),-10*sinf(a),10*cosf(a),10*sinf(a),Paper);
            }
        } else {
            for(int j=-1;j<=1;j++) dot(j*8,-2*FMath::Sin(age*7-j),2.3f,Mint);
        }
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
        bool activated=focus(x,y,width,height);
        bool hovered=over(x,y,width,height);
        bool pressed=hovered && hud.GetOwningPlayerController()->IsInputKeyDown(EKeys::LeftMouseButton);
        box(x,y,width,height,active?Mint:hovered?Muted:Rule,Corner);
        if(!active) box(x+1,y+1,width-2,height-2,pressed?Ink:hovered?Hovered:Field,Corner);
        text(x+4,y+height/2,width-8,value,active?Ink:Paper,Body,false,1);
        if(hovered && !detail.IsEmpty()) hint=detail;
        return activated || (click && hovered);
    }
    bool selectField(float x,float y,float width,float height,const FString& value,const FString& detail){
        bool activated=focus(x,y,width,height);
        bool hovered=over(x,y,width,height);
        box(x,y,width,height,hovered?Muted:Rule,Corner);
        box(x+1,y+1,width-2,height-2,hovered?Hovered:Field,Corner);
        text(x+10,y+height/2,width-36,value,Paper,Body);
        float cx=x+width-15,cy=y+height/2;
        line(cx-5,cy-2,cx,cy+3,Paper,1.5f);
        line(cx,cy+3,cx+5,cy-2,Paper,1.5f);
        if(hovered) hint=detail+TEXT("   ·   ")+value;
        return activated || (click && hovered);
    }
    void accordion(float x,float y,float width,const FString& label,bool& expanded){
        if(button(x,y,width,32,TEXT(""),false,(expanded?TEXT("Collapse "):TEXT("Expand "))+label))
            expanded=!expanded;
        text(x+14,y+16,width-60,label,Paper,Body,true);
        float cx=x+width-19,cy=y+16,direction=expanded?-1.f:1.f;
        line(cx-5,cy-2*direction,cx,cy+3*direction,Paper,1.4f);
        line(cx,cy+3*direction,cx+5,cy-2*direction,Paper,1.4f);
    }
    int popup(float x,float y,const TArray<FString>& labels,int selected,int& cursor,int& offset,const TArray<FLinearColor>* colors=nullptr){
        int count=FMath::Min(6,labels.Num());
        if(!count) return INDEX_NONE;
        auto pressed=[&](FKey key){return hud.GetOwningPlayerController()->WasInputKeyJustPressed(key);};
        float width=colors?FMath::Min(610.f,w-16):350.f,height=count*30+12;
        x=FMath::Clamp(x,6.f,w-width-6);
        y=FMath::Clamp(y,6.f,h-height-6);
        if(cursor<0) cursor=FMath::Max(0,selected);
        if(pressed(EKeys::Up)) --cursor;
        if(pressed(EKeys::Down)) ++cursor;
        cursor=FMath::Clamp(cursor,0,labels.Num()-1);
        offset=FMath::Clamp(offset,FMath::Max(0,cursor-count+1),FMath::Min(cursor,labels.Num()-count));
        if(pressed(EKeys::MouseScrollUp) && offset>0){--offset;cursor=FMath::Min(cursor,offset+count-1);}
        if(pressed(EKeys::MouseScrollDown) && offset+count<labels.Num()){++offset;cursor=FMath::Max(cursor,offset);}
        panel(x,y,width,height);
        for(int i=offset;i<offset+count;i++){
            float top=y+6+(i-offset)*30;
            if(i==cursor) box(x+4,top-1,width-8,30,Mint,Corner);
            if(button(x+5,top,width-10,28,labels[i],i==selected)) return i;
            if(colors && colors->IsValidIndex(i)) box(x+10,top+10,8,8,(*colors)[i],4);
        }
        if(pressed(EKeys::Escape) || (click && !over(x,y,width,height))) return INDEX_NONE;
        if(pressed(EKeys::Enter)) return cursor;
        return INDEX_NONE-1;
    }
    template<int N>
    int tabs(float x,float y,float width,const TCHAR* const (&titles)[N],int selected,float& cursor,float dt){
        float slot=(width-6)/N;
        if(hit(x,y,width,38)) selected=FMath::Clamp(int((mx-x-3)/slot),0,N-1);
        if(cursor<0) cursor=selected;
        cursor=FMath::Lerp(cursor,float(selected),1-FMath::Exp(-24*dt));
        box(x,y+37,width,1,Rule);
        box(x+3+slot*cursor,y+36,slot,2,Mint);
        for(int i=0;i<N;i++){
            float left=x+3+i*slot;
            text(left,y+19,slot,titles[i],selected==i?Mint:over(left,y,slot,38)?Paper:Muted,Body,selected==i,1);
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
    TArray<FString> wrap(float width,FString value,float pt=11){
        TArray<FString> result;
        auto face=font(pt,false);
        while(!value.IsEmpty()){
            int n=1,hi=value.Len();
            while(n<hi){
                int mid=(n+hi+1)/2;
                if(measure(FStringView(value).Left(mid),face)<=width) n=mid;
                else hi=mid-1;
            }
            int space=n;
            if(n<value.Len()){
                while(space && value[space-1]!=' ') --space;
                if(space) n=space;
            }
            result.Add(value.Left(n));
            value.RightChopInline(n);
        }
        return result;
    }
    void paragraph(float x,float y,float width,FString value,FLinearColor ink,float pt=11){
        for(auto& row:wrap(width,value,pt)){
            text(x,y,width,row,ink,pt);
            y+=18;
        }
    }
    void tooltip(){
        if(hint.IsEmpty()) return;
        auto face=font(11,false);
        float width=FMath::Min(390.f,measure(hint,face)+2.f);
        TArray<FString> rows;
        FStringView rest(hint);
        while(rest.Len() && rows.Num()<int((h-32)/21)){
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
        float x=FMath::Clamp(mx-16,6.f,w-width-34),y=FMath::Max(6.f,my+tall+22>h?my-tall-12:my+18);
        panel(x,y,width+26,tall);
        for(int i=0;i<rows.Num();i++) text(x+13,y+18+i*21,width,rows[i],Paper,11);
    }
};
}
