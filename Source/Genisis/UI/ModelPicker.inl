namespace CampUI {
inline FString modelName(const FString& id){
    if(id.IsEmpty()) return TEXT("Offline rules");
    if(id==TEXT("*")) return TEXT("Inherit world default");
    return id;
}
inline void ModelMemory(Sheet& ui,float x,float y,float width){
    auto gpu=Clearing::GpuCapacity::sample();
    auto label=gpu.Total>0?FString::Printf(TEXT("GPU memory   %.1f GiB available of %.1f GiB budget"),gpu.Available,gpu.Total):
        FString(TEXT("GPU memory unavailable"));
    ui.text(x,y+8,width,label,Paper,Body);
    ui.meter(x,y+21,width,gpu.Total>0?gpu.Available/gpu.Total:0,Mint);
    if(ui.over(x,y,width,26)) ui.hint=TEXT("Windows local memory budget on the game GPU. Other devices may differ.");
}
struct ModelFit {
    FString Size=TEXT("Unknown"),Status=TEXT("Fit unknown");
    FLinearColor Color=Muted;
    ModelFit(const Clearing::Council& minds,const FString& id){
        if(id.IsEmpty() || id==TEXT("*")){
            Size.Empty();
            Status=id.IsEmpty()?TEXT("No GPU required"):TEXT("World default");
            return;
        }
        if(id.StartsWith(TEXT("ChatGPT / "))){
            Size=TEXT("Remote");
            Status=TEXT("Online · uses quota");
            Color=Gold;
            return;
        }
        auto* info=minds.Capacity.Find(id);
        if(!info || info->estimate()<=0) return;
        auto gpu=Clearing::GpuCapacity::sample();
        double needed=info->estimate();
        Size=FString::Printf(TEXT("~%.1f GiB"),needed);
        if(gpu.Total<=0) return;
        if(needed>gpu.Available){Status=TEXT("Exceeds available");Color=FLinearColor(1,.32f,.2f);}
        else if(needed>gpu.Available*.85){Status=TEXT("Tight fit");Color=Gold;}
        else {Status=TEXT("Likely fits");Color=Mint;}
    }
};
}

void AStormView::ModelField(float x,float y,float width,int menu){
    using namespace CampUI;
    Sheet ui(*this,Canvas);
    auto& m=Camp().Minds;
    const auto& id=menu==3?m.Override[Selected]:m.Global;
    if(m.ForcedOffline){
        ui.text(x+10,y+13,width-20,TEXT("Offline rules · locked"),Muted,Body);
        return;
    }
    bool open=ui.selectField(x,y,width,Control,m.Locked?FString(TEXT("Offline rules · locked")):modelName(id),menu==3?TEXT("Choose settler model"):TEXT("Choose world model"));
    if(ModelMenu==menu) PickModel(x,y+Control+2);
    else if(!ModelMenu && open){
        ModelMenu=menu;
        ModelOffset=0;
        ModelCursor=-1;
    } else if(!ModelMenu) ui.tooltip();
}

void AStormView::PickModel(float x,float y){
    using namespace CampUI;
    Sheet ui(*this,Canvas);
    auto& m=Camp().Minds;
    TArray<FString> options=m.Models;
    options.Insert(FString(),0);
    if(ModelMenu==3) options.Insert(FString(TEXT("*")),0);
    TArray<FString> labels;
    TArray<FLinearColor> colors;
    for(auto& id:options){
        ModelFit fit(m,id);
        auto label=modelName(id);
        if(id==TEXT("*")) label+=TEXT("   ·   ")+modelName(m.Global);
        else {
            if(!id.IsEmpty() && !id.StartsWith(TEXT("ChatGPT / "))) label=TEXT("Local   ")+label;
            if(!fit.Size.IsEmpty()) label+=TEXT("   ·   ")+fit.Size;
            label+=TEXT("   ·   ")+fit.Status;
        }
        labels.Add(label);
        colors.Add(fit.Color);
    }
    int selected=options.IndexOfByKey(ModelMenu==3?m.Override[Selected]:m.Global);
    int choice=ui.popup(x,y,labels,selected,ModelCursor,ModelOffset,&colors);
    ui.tooltip();
    if(choice==INDEX_NONE-1) return;
    if(!m.ForcedOffline && options.IsValidIndex(choice)){
        m.invalidate(Camp().Sim);
        if(Camp().Setup) m.Pinned.Empty();
        if(ModelMenu==3) m.Override[Selected]=options[choice];
        else m.Global=options[choice];
        if(ModelMenu==1) m.Strict=false;
        if(m.Locked) m.Status=TEXT("Offline lock active · unlock with L in Settings to use models");
    }
    ModelMenu=0;
    ModelCursor=-1;
}
