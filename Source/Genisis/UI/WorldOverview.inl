// The pause and resume rate belong to the HUD entry / exit path.
void AStormView::WorldOverview(){
    using namespace CampUI;
    using namespace Clearing;
    Sheet ui(*this,Canvas);
    auto& s=Camp().Sim;
    auto& stats=s.usage;
    auto unlocked=s.knowledge();
    auto frame=ui.workspace();
    auto key=[&](FKey button){return GetOwningPlayerController()->WasInputKeyJustPressed(button);};
    auto amount=[](long long v){return FText::AsNumber(static_cast<int64>(v)).ToString();};
    int day=s.time/720;
    float rail=frame.x+frame.rail,right=frame.x+frame.w-22,x=rail+22,width=right-x;
    float top=frame.body,bottom=frame.y+frame.h-22,cyHeader=frame.y+27;
    ui.panel(frame.x,frame.y,frame.w,frame.h);
    ui.emblem(frame.x+20,frame.y+10);
    ui.text(frame.x+70,cyHeader,frame.rail-78,TEXT("G E N I S I S"),Paper,Body,true);
    ui.box(rail,frame.y+14,1,26,Rule);
    ui.box(frame.x,top-1,frame.w,1,Rule);
    ui.box(rail,top,1,bottom+22-top,Rule);
    FString title=s.legacy?FString(TEXT("First Storm")):FString::Printf(TEXT("Seed %u"),s.seed);
    ui.text(x,cyHeader,145,title,Paper,Body,true);
    ui.text(x+150,cyHeader,176,TEXT("Day ")+number(day+1)+TEXT("   ·   ")+stamp(s.time),Paper,Body);
    ui.text(x+330,cyHeader,124,number(s.size())+(s.size()==1?TEXT(" settler"):TEXT(" settlers")),Paper,Body);
    for(float dx:{460.f,466.f}) ui.box(x+dx,cyHeader-6,3,12,Mint,1);
    ui.text(x+480,cyHeader,104,TEXT("Paused"),Mint,Body,true);
    if(ui.button(right-140,cyHeader-13,106,Control,TEXT("Close   Esc")) || ui.close(right-24,cyHeader-15) || key(EKeys::Escape)){
        WorldOpen=false;
        return;
    }
    ui.text(frame.x+18,top+24,frame.rail-36,TEXT("World"),Paper,Section,true);
    const TCHAR* headings[]={TEXT("World status"),TEXT("World tree"),TEXT("Age history"),TEXT("Currency")};
    for(int tab=0;tab<4;tab++){
        float left=frame.x+12,y=top+46+tab*34,w=frame.rail-24;
        bool active=WorldTab==tab;
        if(ui.focus(left,y,w,30) || ui.hit(left,y,w,30)) WorldTab=tab;
        if(active || ui.over(left,y,w,30)){
            ui.box(left,y,w,30,active?Mint:Rule,Corner);
            ui.box(left+1,y+1,w-2,28,Hovered,Corner);
        }
        auto color=active?Mint:Paper;
        if(tab==3){
            ui.box(left+12,y+7,16,16,color,8);
            ui.box(left+15,y+10,10,10,Hovered,5);
        } else if(tab==2){
            ui.line(left+12,y+15,left+28,y+15,color,1);
            for(float dx:{12.f,19.f,26.f}) ui.box(left+dx,y+13,4,4,color,2);
        } else if(tab){
            for(float dx:{-6.f,6.f}){
                ui.line(left+20,y+11,left+20+dx,y+19,color,1);
                ui.box(left+18+dx,y+17,4,4,color,2);
            }
            ui.box(left+18,y+8,4,4,color,2);
        } else {
            for(int i=0;i<3;i++) ui.box(left+13+i*5,y+16-i*3,3,5+i*3,color,1);
        }
        ui.text(left+38,y+15,w-42,headings[tab],Paper,Body,active);
    }
    ui.text(x,top+22,width,headings[WorldTab],Paper,18,true);
    ui.box(x,top+46,width,1,Rule);
    if(WorldTab==3){
        #include "Currency.inl"
        return;
    }
    if(WorldTab==2){
        #include "History.inl"
        return;
    }
    if(WorldTab){
        ui.text(x,top+65,width,number(int(unlocked.count()))+TEXT(" of ")+number(TechniqueCount)+TEXT(" discoveries     /     Hover over a technique to see who knows it."),Muted,Body);
        TArray<FString> branches;
        for(auto& recipe:recipes) branches.AddUnique(str(recipe.branch));
        float step=(bottom-top-82)/branches.Num();
        for(int b=0;b<branches.Num();++b){
            float cy=top+82+step*(b+.5f);
            int kCount=0,learned=0;
            for(int k=0;k<TechniqueCount;k++) if(str(recipes[k].branch)==branches[b]){
                ++kCount;learned+=int(unlocked[k]);
            }
            ui.text(x,cy-10,116,branches[b],Paper,14,true);
            ui.text(x,cy+13,116,number(learned)+TEXT(" / ")+number(kCount),learned?Mint:Muted,10);
            float slot=(width-132)/4;
            int column=0;
            ui.line(x+110,cy,x+132+slot*(kCount-1),cy,Rule,3);
            for(int k=0;k<TechniqueCount;k++){
                if(str(recipes[k].branch)!=branches[b]) continue;
                float left=x+132+slot*column++,nw=slot-14;
                bool over=ui.over(left,cy-31,nw,62) || (Traverse && ControlCount==FocusIndex);
                ui.focus(left,cy-31,nw,62);
                FString owners;
                int count=0;
                for(auto& p:s.people) if(p.skills[k]){
                    if(count++) owners+=TEXT(", ");
                    owners+=who(p);
                }
                ui.box(left,cy-31,nw,62,over?Hovered:Field,Corner);
                ui.box(left,cy-20,4,40,count?Mint:Rule,2);
                ui.text(left+14,cy-10,nw-20,str(recipes[k].name),count?Paper:Muted,Body,true);
                ui.text(left+14,cy+13,nw-20,count?number(count)+(count==1?TEXT(" settler"):TEXT(" settlers")):FString(TEXT("Locked")),count?Mint:Muted,10);
                if(over){
                    ui.hint=str(recipes[k].name)+TEXT("   /   ")+(count?owners:FString(TEXT("Undiscovered")));
                    int prior=recipes[k].prerequisite;
                    if(prior>=0) ui.hint+=TEXT("   /   Requires ")+str(recipes[prior].name);
                    if(k==Footings) ui.hint+=TEXT("   /   Joint design with joinery and shaped stone");
                }
            }
            if(b+1<branches.Num()) ui.box(x,cy+step/2,width,1,Rule);
        }
        ui.tooltip();return;
    }
    int happy=0;
    for(int i=0;i<s.size();i++) happy+=int(s.satisfied(i));
    ui.text(x,top+66,width,TEXT("World progress"),Paper,14,true);
    ui.text(x+155,top+66,width-155,TEXT("Camp goal   ·   ")+str(s.aspiration()),Mint,Body,true);
    auto progress=[&](float cy,const TCHAR* label,int done,int total){
        double fraction=total?double(done)/total:0.;
        ui.text(x+40,cy,width*.29f-34,label,Paper,Body);
        ui.text(x+width*.30f,cy,width*.06f,number(done)+TEXT(" / ")+number(total),Paper,Body,true,2);
        ui.meter(x+width*.38f,cy-3,width*.55f,fraction,Mint);
        ui.text(x+width*.94f,cy,width*.06f,percent(fraction),Paper,Body,true,2);
    };
    icon(ui,Symbol::Book,x+19,top+101);
    icon(ui,Symbol::Heart,x+19,top+137);
    progress(top+101,TEXT("Knowledge unlocked"),int(unlocked.count()),TechniqueCount);
    ui.box(x,top+119,width,1,Rule);
    progress(top+137,TEXT("Settlers at full satisfaction"),happy,s.size());
    ui.text(x,top+161,width,TEXT("Hunger and thirst below 20%. Sleep must bring fatigue below 16%, and fatigue must stay below 45%."),Muted,Secondary);
    ui.text(x,top+177,width,TEXT("Cold at most 70% and wetness at most 40%. No injuries, wounds, collapse or movement penalties."),Muted,Secondary);
    ui.box(x,top+190,width,1,Rule);

    auto& all=stats.lifetime;
    ui.text(x,top+211,width,TEXT("Lifetime usage"),Paper,14,true);
    float card=width/4;
    auto metric=[&](int n,const TCHAR* label,const FString& value){
        float left=x+n*card;
        if(n) ui.box(left,top+232,1,48,Rule);
        ui.text(left+14,top+240,card-28,label,Paper,Body);
        ui.text(left+14,top+266,card-28,value,Paper,17,true);
    };
    metric(0,TEXT("Total tokens"),amount(all.total()));
    metric(1,TEXT("Local tokens"),amount(all.local));
    metric(2,TEXT("ChatGPT tokens"),amount(all.subscription));
    FString cost=!stats.usedSubscription?TEXT("No usage"):stats.missingPrice?TEXT("Not reported"):FString::Printf(TEXT("$%.4f"),stats.dollars);
    metric(3,TEXT("ChatGPT cost (USD)"),cost);
    ui.box(x,top+301,width,1,Rule);

    float split=x+width*.55f,side=split+22,sw=right-side;
    float heading=top+328,plot=heading+47,base=bottom-35;
    ui.text(x,heading,split-x-180,TEXT("Daily token usage"),Paper,14,true);
    ui.box(split-176,heading-5,10,10,Mint,2);
    ui.text(split-159,heading,58,TEXT("Local"),Paper,Body);
    ui.box(split-98,heading-5,10,10,Gold,2);
    ui.text(split-81,heading,75,TEXT("ChatGPT"),Paper,Body);
    int first=FMath::Max(0,day-Storm::Usage::days+1);
    ui.text(x,heading+23,split-x-20,TEXT("World days ")+number(first+1)+TEXT("–")+number(day+1),Muted,Body);
    long long peak=0;
    for(int d=first;d<=day;d++) peak=std::max(peak,stats.on(d).total());
    if(!peak){
        ui.text(x,plot+12,split-x-20,TEXT("No tokens recorded in this period."),Muted,Body);
    } else {
        float origin=x+60,barStep=(split-18-origin)/(day-first+1);
        if(key(EKeys::Left)) ChartDay=ChartDay<first?day:FMath::Max(first,ChartDay-1);
        if(key(EKeys::Right)) ChartDay=ChartDay<first?first:FMath::Min(day,ChartDay+1);
        int detail=ChartDay;
        long long ceiling=peak;
        long long rounding=1;
        while(peak/rounding>=100) rounding*=10;
        ceiling=((peak+rounding-1)/rounding)*rounding;
        int ticks=int(std::min(3LL,ceiling));
        ceiling=((ceiling+ticks-1)/ticks)*ticks;
        for(int tick=0;tick<=ticks;tick++){
            float cy=base-(base-plot)*tick/ticks;
            ui.line(origin,cy,split-18,cy,Rule,1);
            long long value=ceiling*tick/ticks;
            FString label=amount(value);
            if(value>=1000000) label=FString::Printf(TEXT("%.1fM"),value/1000000.);
            else if(value>=1000) label=FString::Printf(TEXT("%.1fk"),value/1000.);
            ui.text(x,cy,54,label,Muted,Secondary,false,2);
        }
        for(int d=first;d<=day;d++){
            auto v=stats.on(d);
            float px=origin+barStep*(d-first),bw=FMath::Min(54.f,barStep*.64f);
            float unit=(base-plot)/ceiling;
            bool over=ui.over(px,plot,barStep,base-plot+28);
            if(over && !key(EKeys::Left) && !key(EKeys::Right)) detail=d;
            if(ui.hit(px,plot,barStep,base-plot+28)) ChartDay=d;
            if(over || d==ChartDay) ui.box(px,plot,barStep,base-plot,Hovered,Corner);
            ui.box(px+(barStep-bw)/2,base-v.local*unit,bw,v.local*unit,Mint,2);
            ui.box(px+(barStep-bw)/2,base-v.total()*unit,bw,v.subscription*unit,Gold,2);
            ui.text(px,base+16,barStep,number(d+1),over || d==ChartDay?Mint:Paper,Secondary,true,1);
        }
        if(detail>=first && detail<=day){
            auto v=stats.on(detail);
            ui.panel(x,heading+11,split-x-14,27);
            ui.text(x+10,heading+24,split-x-34,TEXT("Day ")+number(detail+1)+TEXT("   ·   Local ")+amount(v.local)+TEXT("   ·   ChatGPT ")+amount(v.subscription),Paper,Secondary);
        } else ui.text(split-210,heading+23,190,TEXT("← →   Inspect day"),Muted,Secondary,false,2);
    }

    ui.box(split,heading-12,1,all.total()?bottom-heading:80,Rule);
    ui.text(side,heading,sw,TEXT("Tokens by settler"),Paper,14,true);
    ui.text(side,heading+23,sw,TEXT("Lifetime"),Paper,Body);
    if(!all.total() || !s.size()){
        ui.text(side,plot+12,sw,TEXT("No lifetime tokens recorded."),Muted,Body);
        ui.tooltip();
        return;
    }
    TArray<int> order;
    for(int i=0;i<s.size();i++) order.Add(i);
    order.StableSort([&](int a,int b){return stats.bySettler[a]>stats.bySettler[b];});
    int shown=FMath::Clamp(int((bottom-plot)/34),1,s.size());
    int limit=s.size()-shown;
    if(limit){
        bool over=ui.over(side,heading-12,sw,bottom-heading+12);
        if(key(EKeys::Up) || (over && key(EKeys::MouseScrollUp))) --RankOffset;
        if(key(EKeys::Down) || (over && key(EKeys::MouseScrollDown))) ++RankOffset;
        if(key(EKeys::PageUp)) RankOffset-=shown;
        if(key(EKeys::PageDown)) RankOffset+=shown;
        RankOffset=FMath::Clamp(RankOffset,0,limit);
        ui.text(side+80,heading+23,sw-80,TEXT("Scroll   ·   ")+number(RankOffset+1)+TEXT("–")+number(RankOffset+shown)+TEXT(" of ")+number(s.size()),Muted,Secondary,false,2);
        ui.box(right+8,plot,3,bottom-plot,Rule);
        ui.box(right+8,plot+(bottom-plot)*RankOffset/s.size(),3,(bottom-plot)*shown/s.size(),Mint);
    } else RankOffset=0;
    float row=FMath::Min(54.f,(bottom-plot)/shown);
    long long highest=std::max(1LL,stats.bySettler[order[0]]);
    for(int n=0;n<shown;n++){
        int id=order[RankOffset+n];
        float cy=plot+row*(n+.5f);
        auto used=stats.bySettler[id];
        portrait(ui,side,cy-13,26,s.people[id]);
        ui.text(side+36,cy,sw*.41f-44,str(s.people[id].fullName()),Paper,Body);
        if(used) ui.meter(side+sw*.41f,cy-3,sw*.36f,double(used)/highest,Mint);
        ui.text(side+sw*.78f,cy,sw*.22f,amount(used),Paper,Body,true,2);
        ui.box(side,cy+row/2,sw,1,Rule);
        if(ui.over(side,cy-row/2,sw,row)) ui.hint=who(s.people[id])+TEXT("   ·   ")+amount(used)+TEXT(" lifetime tokens");
    }
    ui.tooltip();
}
