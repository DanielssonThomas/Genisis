void AStormView::Timeline(float w,float h){
    using namespace CampUI;
    auto& s=Camp().Sim;
    Sheet ui(*this,Canvas);
    ui.click&=Chronicle && !HelpOpen;
    float x=18-404*(1-ease(LogSlide)),y=96;
    ui.panel(x,y,378,570);
    ui.text(x+19,y+31,184,TEXT("Chronicle"),Paper,17,true);
    if(ui.close(x+334,y+16)) Chronicle=false;
    DayOffset=FMath::Clamp(DayOffset,0,FMath::Min(9,s.time/720));
    if(ui.button(x+181,y+16,31,31,TEXT("<"),false,TEXT("Previous day"))){
        DayOffset=FMath::Min(FMath::Min(9,s.time/720),DayOffset+1);Offset=0;
    }
    if(ui.button(x+293,y+16,31,31,TEXT(">"),false,TEXT("Next day"))){
        DayOffset=FMath::Max(0,DayOffset-1);Offset=0;
    }
    int day=s.time/720-DayOffset,limit=720*(day+1);
    ui.text(x+214,y+31,77,TEXT("Day ")+number(day+1),Mint,12,true,1);
    auto open=[&](auto& a){return a.started<limit && (!a.outcome || a.finished>=limit);};
    const TCHAR* topics[]={TEXT("Beds"),TEXT("Distress"),TEXT("Moves"),TEXT("Cooperation"),
        TEXT("Refusals"),TEXT("Discoveries"),TEXT("Open promises"),TEXT("Choices")};
    int counts[8]{};
    auto& summary=s.digest[day%10];
    if(summary.day==day) for(int i=0;i<8;i++) if(i!=Storm::Promises) counts[i]=summary.counts[i];
    for(auto& a:s.agreements) counts[Storm::Promises]+=open(a);
    for(int k=0;k<8;k++){
        float tx=x+16+k%2*176,ty=y+64+k/2*37;
        if(ui.hit(tx,ty,170,32)){Filter=k;Offset=0;}
        ui.box(tx,ty,170,32,k==Filter?Mint:ui.over(tx,ty,170,32)?Hovered:Field,7);
        ui.text(tx+10,ty+16,116,topics[k],k==Filter?Ink:Paper,10,true);
        ui.text(tx+127,ty+16,34,number(counts[k]),k==Filter?Ink:Mint,10,true,2);
    }
    if(ui.button(x+16,y+221,104,32,TEXT("All days"),Filter<0)) {Filter=-1;Offset=DayOffset=0;}
    if(ui.button(x+126,y+221,236,32,who(s.people[Selected]),Filter==8)){Filter=8;Offset=0;}
    ui.heading(x+20,y+278,338,Filter<0?TEXT("RECENT EVENTS"):Filter==8?TEXT("PERSONAL HISTORY"):FString(topics[Filter]).ToUpper());
    constexpr int perPage=6;
    int total=0;
    auto entry=[&](int t,int actor,int other,const FString& label,Clearing::Point location,bool promise=false){
        int i=total++-Offset;
        if(i<0||i>=perPage) return;
        float top=y+294+i*36;
        if(ui.over(x+12,top,354,35)){
            ui.box(x+12,top,354,35,Hovered,6);
            ui.hint=ui.mx<x+73?TEXT("Go to location"):label;
        }
        ui.text(x+20,top+17,48,stamp(t),Muted,10,true);
        ui.text(x+76,top+17,32,FString::Printf(TEXT("%02d"),actor+1),Mint,11,true);
        if(other>=0) ui.text(x+103,top+17,32,FString::Printf(TEXT("%02d"),other+1),Gold,11,true);
        ui.text(x+137,top+17,219,label,Paper,11);
        if(ui.hit(x+12,top,354,35)){
            Following=false;
            if(ui.mx<x+73) Focus=location;
            else{
                Selected=ui.mx>=x+100 && ui.mx<x+135 && other>=0?other:actor;
                if(other>=0) Partner=Selected==actor?other:actor;
                Focus=s.people[Selected].pos;Page=promise?3:0;Inspect=true;
            }
        }
    };
    if(Filter==Storm::Promises){
        for(auto it=s.agreements.rbegin();it!=s.agreements.rend();++it) if(open(*it))
            entry(it->started,it->from,it->to,FString(agreement(it->kind))+TEXT("  #")+number(it->id),s.people[it->from].pos,true);
    } else for(auto it=s.events.rbegin();it!=s.events.rend();++it){
        if(Filter>=0 && Filter<8 && (it->topic!=Filter || it->at/720!=day)) continue;
        if(Filter==8 && it->actor!=Selected && it->other!=Selected) continue;
        if(total<Offset || total>=Offset+perPage){++total;continue;}
        entry(it->at,it->actor,it->other,str(it->text)+(it->count>1?TEXT("  x")+number(it->count):FString()),it->location);
    }
    if(!total) ui.text(x+18,y+330,342,TEXT("No retained events for this filter."),Muted,11);
    int last=FMath::Max(0,(total-1)/perPage*perPage);
    Offset=FMath::Clamp(Offset,0,last);
    ui.box(x+16,y+514,346,1,Rule);
    ui.text(x+20,y+542,154,FString::Printf(TEXT("%d / %d"),1+Offset/perPage,1+last/perPage),Muted,11);
    if(ui.button(x+182,y+526,87,32,TEXT("Newer"))) Offset=FMath::Max(0,Offset-perPage);
    if(ui.button(x+275,y+526,87,32,TEXT("Older"))) Offset=FMath::Min(last,Offset+perPage);
    ui.tooltip();
}
