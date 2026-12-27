// All setup pages share one stationary header. Return true to consume navigation.
bool AStormView::SetupHeader(FKey& command){
    using namespace CampUI;
    Sheet ui(*this,Canvas);
    auto frame=ui.workspace();
    int current=SettingsPage?3:VillageTab;
    if(current) ui.panel(frame.x,frame.y,frame.w,frame.h);
    else ui.panel(frame.x,frame.y,frame.w,frame.body-frame.y);
    ui.box(frame.x,frame.body-1,frame.w,1,Rule);
    ui.emblem(frame.x+20,frame.y+10);
    ui.text(frame.x+70,frame.y+27,142,TEXT("G E N I S I S"),Paper,Body,true);
    ui.box(frame.x+frame.rail,frame.y+14,1,26,Rule);
    if(Form.menu || Form.focus || ModelMenu || Roster.numberRow>=0 || !DeleteId.IsEmpty()) ui.click=false;
    FString labels[]={TEXT("World"),TEXT("Roster   ")+number(Camp().Sim.size()),TEXT("Saves"),TEXT("Settings   F8")};
    int target=-1;
    for(int i=0;i<4;i++){
        float left=frame.x+frame.rail+20+i*136;
        bool activated=ui.focus(left,frame.y+8,124,36);
        ui.box(left,frame.y+8,124,36,ui.over(left,frame.y+8,124,36)?Hovered:Ink,Corner);
        icon(ui,static_cast<Symbol>(i),left+16,frame.y+26,current==i?Mint:Paper);
        ui.text(left+31,frame.y+26,93,labels[i],current==i?Mint:Paper,Body,current==i);
        if(current==i) ui.box(left+12,frame.body-4,100,3,Mint);
        if(activated || ui.hit(left,frame.y+8,124,36)) target=i;
    }
    float right=frame.x+frame.w;
    bool start=current && ui.button(right-314,frame.y+11,170,32,TEXT("Start simulation"),true,TEXT("Start simulation   ·   Enter"));
    bool quit=ui.button(right-130,frame.y+11,110,32,TEXT("Exit game"));
    if(!start && !quit && (target<0 || target==current)) return false;
    if(Roster.guard()) return true;
    Roster.release();
    Form.focus=0;
    if(quit){
        UKismetSystemLibrary::QuitGame(this,GetOwningPlayerController(),EQuitPreference::Quit,false);
        return true;
    }
    SettingsPage=target==3;
    if(!SettingsPage) VillageTab=start?0:target;
    if(start) command=EKeys::Enter;
    Listed=false;
    return !start;
}
