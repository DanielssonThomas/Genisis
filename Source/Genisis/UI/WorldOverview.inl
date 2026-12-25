// HUD entry and full world view share the same chart pictogram.
namespace CampUI {
inline void worldIcon(Sheet& ui,float x,float y){
    for(int k=0;k<32;k++){
        float a=k*PI/16,b=(k+1)*PI/16;
        ui.line(x+20*cosf(a),y+20*sinf(a),x+20*cosf(b),y+20*sinf(b),Mint,2);
    }
    for(int k=0;k<3;k++) ui.box(x-12+9*k,y+9-(8+7*k),6,8+7*k,k==2?Gold:Mint,2);
}
}
void AStormView::WorldOverview(){
    using namespace CampUI;
    using namespace Clearing;
    Sheet ui(*this,Canvas);
    auto& s=Camp().Sim;
    auto& stats=s.usage;
    auto unlocked=s.knowledge();
    int day=s.time/720;
    auto amount=[](long long v){return FText::AsNumber(static_cast<int64>(v)).ToString();};
    float x=262,right=ui.w-60,width=right-x,bottom=ui.h-56;
    ui.box(0,0,ui.w,ui.h,FLinearColor(.001f,.01f,.012f,.62f));
    ui.panel(24,24,ui.w-48,ui.h-48);
    ui.box(224,48,1,ui.h-96,Rule);
    worldIcon(ui,68,77);
    ui.text(102,77,110,TEXT("World"),Paper,18,true);
    if(ui.button(42,143,164,50,TEXT("World status"),WorldTab==0)) WorldTab=0;
    if(ui.button(42,202,164,50,TEXT("World tree"),WorldTab==1)) WorldTab=1;
    ui.text(48,bottom-41,160,TEXT("Day ")+number(day+1)+TEXT("   /   ")+stamp(s.time),Paper,13,true);
    ui.text(48,bottom-13,160,number(s.size())+TEXT(" settlers"),Mint,11);
    ui.text(x,76,width-80,WorldTab?TEXT("World tree"):TEXT("World status"),Paper,24,true);
    if(ui.close(right-32,59) || GetOwningPlayerController()->WasInputKeyJustPressed(EKeys::Escape)){
        WorldOpen=false;return;
    }
    if(WorldTab){
        ui.text(x,116,width,number(int(unlocked.count()))+TEXT(" of ")+number(TechniqueCount)+TEXT(" discoveries     /     Hover over a technique to see who knows it."),Muted,12);
        TArray<FString> branches;
        for(auto& recipe:recipes) branches.AddUnique(str(recipe.branch));
        float step=(bottom-152)/branches.Num();
        for(int b=0;b<branches.Num();++b){
            float cy=152+step*(b+.5f);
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
                bool over=ui.over(left,cy-31,nw,62);
                FString owners;
                int count=0;
                for(auto& p:s.people) if(p.skills[k]){
                    if(count++) owners+=TEXT(", ");
                    owners+=who(p);
                }
                ui.box(left,cy-31,nw,62,over?Hovered:Field,9);
                ui.box(left,cy-20,4,40,count?Mint:Rule,2);
                ui.text(left+14,cy-10,nw-20,str(recipes[k].name),count?Paper:Muted,12,true);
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
    auto& all=stats.lifetime;
    float card=width/3;
    auto metric=[&](int n,const TCHAR* label,FString value,FString caption,FLinearColor ink){
        float left=x+n*card;
        ui.heading(left,140,card-14,label);
        ui.text(left,180,card-14,value,ink,22,true);
        ui.text(left,214,card-14,caption,Muted,11);
    };
    metric(0,TEXT("TOTAL TOKENS"),amount(all.total()),TEXT("Reported input and output"),Paper);
    metric(1,TEXT("CHATGPT TOKENS"),amount(all.subscription),amount(all.local)+TEXT(" local tokens"),Gold);
    FString cost=!stats.usedSubscription?TEXT("No usage"):stats.missingPrice?TEXT("Not reported"):FString::Printf(TEXT("$%.4f"),stats.dollars);
    metric(2,TEXT("CHATGPT COST"),cost,stats.missingPrice?TEXT("Subscription price unavailable"):TEXT("Reported charges in USD"),Paper);
    float chartTop=252,chartBottom=bottom-155,plot=chartTop+96,base=chartBottom-57;
    float mainWidth=width*.60f,side=x+mainWidth+18,sw=right-side;
    ui.box(x,chartTop,mainWidth,chartBottom-chartTop,Field,12);
    ui.box(side,chartTop,sw,chartBottom-chartTop,Field,12);
    ui.text(x+23,chartTop+30,mainWidth-48,TEXT("Daily token usage"),Paper,15,true);
    ui.box(x+24,chartTop+56,10,10,Mint,2);
    ui.text(x+42,chartTop+61,72,TEXT("Local"),Muted,11);
    ui.box(x+114,chartTop+56,10,10,Gold,2);
    ui.text(x+132,chartTop+61,100,TEXT("ChatGPT"),Muted,11);
    int first=FMath::Max(0,day-Storm::Usage::days+1),slots=FMath::Max(7,day-first+1);
    long long peak=0;
    for(int d=first;d<=day;d++) peak=std::max(peak,stats.on(d).total());
    float origin=x+85,barStep=(mainWidth-107)/slots;
    for(int tick=0;tick<=4;tick++){
        float cy=base-(base-plot)*tick/4;
        ui.line(origin,cy,x+mainWidth-21,cy,Rule,1);
        if(peak || !tick) ui.text(x+6,cy,69,amount(peak*tick/4),Muted,10,false,2);
    }
    for(int d=first;d<=day;d++){
        auto v=stats.on(d);
        float px=origin+barStep*(d-first),bw=barStep*.58f;
        float unit=(base-plot)/std::max(1LL,peak);
        ui.box(px+(barStep-bw)/2,base-v.local*unit,bw,v.local*unit,Mint,3);
        ui.box(px+(barStep-bw)/2,base-v.total()*unit,bw,v.subscription*unit,Gold,3);
        ui.text(px,base+22,barStep,number(d+1),d==day?Paper:Muted,10,true,1);
        if(ui.over(px,plot,barStep,base-plot+34))
            ui.hint=TEXT("Day ")+number(d+1)+TEXT("   /   ")+amount(v.local)+TEXT(" local   /   ")+amount(v.subscription)+TEXT(" ChatGPT");
    }
    if(!peak) ui.text(origin,plot+(base-plot)/2,mainWidth-110,TEXT("No reported tokens in this period"),Muted,12,false,1);
    ui.text(x+20,base+42,mainWidth-40,TEXT("World day"),Muted,9,false,1);
    ui.text(side+22,chartTop+30,sw-44,TEXT("Tokens by settler"),Paper,15,true);
    ui.text(side+22,chartTop+61,sw-44,TEXT("Highest lifetime usage"),Muted,11);
    TArray<int> order;
    for(int i=0;i<s.size();i++) order.Add(i);
    order.StableSort([&](int a,int b){return stats.bySettler[a]>stats.bySettler[b];});
    int shown=FMath::Min(6,s.size());
    float row=FMath::Min(62.f,(chartBottom-plot-8)/shown);
    for(int n=0;n<shown;n++){
        int id=order[n];
        float cy=plot+row*n+5;
        auto used=stats.bySettler[id];
        ui.text(side+22,cy,sw*.55f,str(s.people[id].name),Paper,11,true);
        ui.text(side+sw*.55f,cy,sw*.45f-22,amount(used),Paper,11,true,2);
        ui.meter(side+22,cy+13,sw-44,double(used)/std::max(1LL,stats.bySettler[order[0]]),Mint);
    }
    int happy=0;
    for(int i=0;i<s.size();i++) happy+=int(s.satisfied(i));
    ui.text(x,bottom-112,width,TEXT("World progress"),Paper,16,true);
    float half=(width-36)/2;
    auto progress=[&](float left,FString label,int done,int total,FLinearColor tint){
        ui.text(left,bottom-68,half-86,label,Paper,12,true);
        ui.text(left+half-86,bottom-68,86,number(done)+TEXT(" / ")+number(total),tint,13,true,2);
        ui.meter(left,bottom-45,half,double(done)/total,tint);
    };
    progress(x,TEXT("Knowledge unlocked"),int(unlocked.count()),TechniqueCount,Mint);
    progress(x+half+36,TEXT("Settlers at 100% satisfaction"),happy,s.size(),Gold);
    ui.text(x,bottom-12,width,TEXT("Full satisfaction requires food, water, good sleep and no negative effects."),Muted,11);
    ui.tooltip();
}
