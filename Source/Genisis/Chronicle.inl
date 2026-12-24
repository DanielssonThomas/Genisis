void AStormView::Timeline(float w,float h){
    using namespace Clearing;
    auto pc=GetOwningPlayerController();
    float x=0,y=0;
    pc->GetMousePosition(x,y);
    bool click=pc->WasInputKeyJustPressed(EKeys::LeftMouseButton);
    auto hit=[&](float top,float left=22,float right=458){return click && x>=left && x<right && y>=top && y<top+23;};
    FLinearColor mint(.36,.86,.65),gold(1,.64,.21);
    auto line=[&](float top,FString msg,FLinearColor ink=FLinearColor::White){
        DrawText(msg,ink,39,top,GEngine->GetSmallFont(),1.08);
    };
    DrawRect(FLinearColor(.012,.036,.042,.96),22,132,436,h-150);
    const TCHAR* names[]={TEXT("Beds and occupancy"),TEXT("Needs and distress"),TEXT("Household moves"),TEXT("Cooperation"),TEXT("Refusals"),TEXT("Discoveries"),TEXT("Promises still open"),TEXT("Choices")};
    if(hit(143,22,103)) DayOffset=FMath::Min(FMath::Min(9,Sim.time/720),DayOffset+1);
    if(hit(143,280,350)) DayOffset=FMath::Max(0,DayOffset-1);
    DayOffset=FMath::Min(Sim.time/720,DayOffset);
    int day=Sim.time/720-DayOffset;
    int counts[8]{};
    int limit=720*(day+1);
    auto open=[&](auto& a){return a.started<limit && (!a.outcome || a.finished>=limit);};
    auto& summary=Sim.digest[day%10];
    if(summary.day==day) for(int i=0;i<8;i++) if(i!=Storm::Promises) counts[i]=summary.counts[i];
    for(auto& a:Sim.agreements) counts[Storm::Promises]+=open(a);
    line(143,FString::Printf(TEXT("<  Prior      DAY %02d    /    Digest       Next >      All"),day+1),mint);
    if(hit(143,350)){Filter=-1;Offset=DayOffset=0;}
    for(int k=0;k<8;k++){
        float top=174+23*k;
        if(hit(top)){Filter=k;Offset=0;}
        line(top,FString::Printf(TEXT("%4d      %s"),counts[k],names[k]),Filter==k?gold:FLinearColor::White);
    }
    if(hit(364,22,210)){Filter=8;Offset=0;}
    if(hit(364,210,345)) Offset+=6;
    if(hit(364,345)) Offset=FMath::Max(0,Offset-6);
    line(364,FString::Printf(TEXT("#%02d only     /    Older     Newer"),Selected+1),mint);
    line(390,Filter<0?TEXT("All days    /    click time for site or # for person"):Filter==8?TEXT("Personal timeline"):names[Filter],gold);
    int skipped=0;
    float top=418;
    if(Filter==Storm::Promises){
        for(auto& a:Sim.agreements){
            if(!open(a) || skipped++<Offset) continue;
            line(top,FString::Printf(TEXT("%05ds   %02d>%02d   agreement #%d"),a.started,a.from+1,a.to+1,a.id));
            if(hit(top)){Selected=a.from;Inspect=true;Page=3;Partner=a.to;}
            top+=23;
            if(top>=h-42) break;
        }
    } else for(auto it=Sim.events.rbegin();it!=Sim.events.rend() && top<h-42;it++){
        auto& evt=*it;
        if(Filter>=0 && Filter<8 && (evt.topic!=Filter || (evt.at/720!=day && Filter!=Storm::Promises))) continue;
        if(Filter==8 && evt.actor!=Selected && evt.other!=Selected) continue;
        if(skipped++<Offset) continue;
        FString peer=evt.other>=0?FString::Printf(TEXT(">%02d"),evt.other+1):TEXT("   ");
        FString repeat=evt.count>1?FString::Printf(TEXT(" x%d"),evt.count):TEXT("");
        auto description=FString(UTF8_TO_TCHAR(evt.text.c_str()));
        if(evt.topic==Storm::Strategy){
            auto verb=description.Find(TEXT(" / "),ESearchCase::CaseSensitive,ESearchDir::FromStart,9);
            if(verb>0) description=description.Left(verb);
        }
        line(top,FString::Printf(TEXT("%05ds   %02d%s   %s%s"),evt.at,evt.actor+1,*peer,
            *description.Left(32),*repeat),evt.actor==Selected?mint:FLinearColor::White);
        if(hit(top)){
            Following=false;
            Page=0;
            if(x<99) Focus=evt.location;
            else {
                Selected=x>=128 && evt.other>=0?evt.other:evt.actor;
                Focus=Sim.people[Selected].pos;
                Inspect=true;
            }
        }
        top+=23;
    }
    if(skipped<=Offset && Offset) Offset=FMath::Max(0,Offset-6);
    if(top==418) line(top,TEXT("No recent details retained for this filter"));
}
