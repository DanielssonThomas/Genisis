void AStormView::PickModel(float x,float y){
    using namespace CampUI;
    Sheet ui(*this,Canvas);
    auto& m=Camp().Minds;
    TArray<FString> options=m.Models;
    options.Insert(FString(),0);
    if(ModelMenu==3) options.Insert(FString(TEXT("*")),0);
    if(m.Pending.IsValid() && m.Active<0){
        ui.panel(x,y,300,46);
        ui.text(x+14,y+23,272,TEXT("Finding available models ..."),Mint,11,true);
        if(ui.click || GetOwningPlayerController()->WasInputKeyJustPressed(EKeys::Escape)) ModelMenu=0;
        ModelCursor=-1;
        return;
    }
    TArray<FString> labels=options;
    for(auto& id:labels){
        if(id.IsEmpty()) id=TEXT("Offline rules");
        else if(id==TEXT("*")) id=TEXT("Inherit global");
    }
    int selected=options.IndexOfByKey(ModelMenu==3?m.Override[Selected]:m.Global);
    int choice=ui.popup(x,y,labels,selected,ModelCursor,ModelOffset);
    if(choice==INDEX_NONE-1) return;
    if(options.IsValidIndex(choice)){
        m.invalidate(Camp().Sim);
        m.Locked=false;
        if(Camp().Setup) m.Pinned.Empty();
        if(ModelMenu==3) m.Override[Selected]=options[choice];
        else m.Global=options[choice];
        if(ModelMenu==1) m.Strict=false;
    }
    ModelMenu=0;
    ModelCursor=-1;
}
