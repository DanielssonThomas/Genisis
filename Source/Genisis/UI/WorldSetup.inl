void AStormView::SetupFooter(FKey& command){
    using namespace CampUI;
    Sheet ui(*this,Canvas);
    auto frame=ui.workspace();
    ui.panel(frame.x,frame.foot,frame.w,72);
    if(ModelMenu || Form.menu || Form.focus) ui.click=false;
    if(ui.button(frame.x+18,frame.foot+19,140,34,TEXT("Classic demo"),false,TEXT("Start classic demo   ·   D"))) command=EKeys::D;
    if(ui.button(frame.x+frame.w-216,frame.foot+19,196,34,TEXT("Start simulation"),true,TEXT("Start simulation   ·   Enter"))) command=EKeys::Enter;
    auto& state=Camp();
    ui.text(frame.x+180,frame.foot+36,frame.w-412,state.Message.IsEmpty()?str(state.Sim.regeneration):state.Message,Gold,Body);
    ui.tooltip();
}

void AStormView::WorldSetup(FKey& command){
    using namespace CampUI;
    Sheet ui(*this,Canvas);
    auto& world=Camp().Sim;
    auto& minds=Camp().Minds;
    auto* pc=GetOwningPlayerController();
    auto key=[&](FKey button){return pc->WasInputKeyJustPressed(button);};
    auto frame=ui.workspace();
    float width=frame.w*.30f,x=frame.x+24,right=frame.x+width-20;
    float field=x+width*.32f,span=right-field;
    float step=FMath::Clamp((frame.foot-frame.body-238)/7,36.f,55.f);
    float y=frame.body+60;
    const bool blocked=ModelMenu || Form.menu || Form.focus;
    if(blocked) ui.click=false;
    ui.panel(frame.x,frame.body,width,frame.foot-frame.body);
    ui.box(frame.x+width-1,frame.body,1,frame.foot-frame.body,Rule);
    ui.text(x,frame.body+29,right-x,TEXT("New clearing"),Paper,16,true);
    if(ui.button(right-125,frame.body+15,125,26,TEXT("Trees  ")+percent(WoodlandDensity),false,
        TEXT("Woodland density   ·   Sparse / Normal / Dense"))){
        WoodlandDensity=WoodlandDensity<.9?1.:WoodlandDensity<1.2?1.5:.55;
        Previewing=false;
    }
    ui.box(x,frame.body+48,right-x,1,Rule);
    auto label=[&](int row,const TCHAR* title){
        ui.text(x,y+step*row+13,field-x-6,title,Paper,Body);
    };
    const TArray<FString> lands={TEXT("Woodland"),TEXT("Rocky upland"),TEXT("Wetland"),TEXT("Surprise")};
    const TArray<FString> weather={TEXT("Clear"),TEXT("Rain"),TEXT("Wind"),TEXT("Cold")};
    const TArray<FString> ranges={TEXT("Varied ranges"),TEXT("Equal ranges")};
    auto select=[&](int row,const TCHAR* title,const FString& value){
        label(row,title);
        if(ui.selectField(field,y+row*step,span,Control,value,FString(TEXT("Change "))+title)){
            Form.menu=row+1;
            Form.cursor=-1;
            Form.offset=0;
        }
    };
    select(0,TEXT("Landscape"),Region==3?TEXT("Surprise   ·   ")+lands[world.biome]:lands[Region]);
    label(1,TEXT("Seed"));
    if(!Form.focus) Form.seed=FString::Printf(TEXT("%u"),WorldSeed);
    if(ui.button(field,y+step,span-88,Control,Form.seed,Form.focus==1,TEXT("Edit seed   ·   Enter to apply"))){
        Form.focus=1;
        Form.replaceSeed=true;
    }
    if(blocked && Form.focus==1){
        Form.type(pc);
        if(key(EKeys::Escape)) Form.focus=0;
        else if(key(EKeys::Enter) || key(EKeys::Tab) || pc->WasInputKeyJustPressed(EKeys::LeftMouseButton)){
            uint64 value=FCString::Strtoui64(*Form.seed,nullptr,10);
            if(Form.seed.IsEmpty() || value>MAX_uint32) Camp().Message=TEXT("Enter a seed between 0 and 4294967295");
            else {
                WorldSeed=unsigned(value);
                Form.focus=0;
            }
        }
    }
    if(ui.button(right-80,y+step,80,Control,TEXT("Shuffle"),false,TEXT("Shuffle seed   ·   R"))) command=EKeys::R;
    select(2,TEXT("Weather"),weather[world.weather]);
    label(3,TEXT("Intensity"));
    float track=span-60,mid=y+3*step+13;
    if(ui.focus(field,mid-13,track,26)) command=EKeys::I;
    if(ui.hit(field,mid-13,track,26)) Form.sliding=true;
    if(!pc->IsInputKeyDown(EKeys::LeftMouseButton)) Form.sliding=false;
    if(Form.sliding && !blocked) world.intensity=FMath::Clamp(FMath::RoundToInt((ui.mx-field)/track*100),0,100)*.01;
    ui.box(field,mid-2,track,4,Rule,2);
    ui.box(field,mid-2,track*world.intensity,4,Mint,2);
    ui.box(field+track*world.intensity-6,mid-6,12,12,Mint,6);
    ui.text(right-53,mid,53,percent(world.intensity),Paper,Body,false,2);
    select(4,TEXT("Starting stats"),ranges[int(EqualRoster)]);
    label(5,TEXT("Settlers"));
    float row=y+5*step;
    if(ui.button(field,row,26,26,TEXT("−"),false,TEXT("Remove settler"))) command=EKeys::Hyphen;
    ui.text(field+26,row+13,38,number(Count),Paper,Body,true,1);
    if(ui.button(field+64,row,26,26,TEXT("+"),false,TEXT("Add settler"))) command=EKeys::Equals;
    const FKey shortcuts[]={EKeys::One,EKeys::Two,EKeys::Three};
    const int sizes[]={1,8,Clearing::PublicPopulation};
    float quick=(span-98)/3;
    for(int i=0;i<3;i++){
        if(ui.button(field+98+i*quick,row,quick-2,26,number(sizes[i]),Count==sizes[i],TEXT("Set settler count to ")+number(sizes[i]))) command=shortcuts[i];
    }
    row+=step;
    ui.box(x,row,right-x,1,Rule);
    ui.text(x,row+23,right-x-92,TEXT("World model"),Paper,Section,true);
    if(ui.button(right-90,row+7,90,26,TEXT("Camps  ")+number(FMath::Min(OpeningCamps,Count)),false,
        TEXT("Cycle camps   /   K   /   Even split of the starting roster"))) command=EKeys::K;
    if(!minds.ForcedOffline && ui.button(right-78,row+39,78,26,TEXT("Refresh"),false,TEXT("Refresh models"))){
        if(minds.Locked) Camp().Message=TEXT("Unlock model discovery in Settings first.");
        else minds.scan(true,true);
    }
    ModelMemory(ui,x,row+77,right-x);
    auto active=(minds.Locked || minds.ForcedOffline)?FString():minds.Global;
    ModelFit fit(minds,active);
    ui.text(x,row+124,right-x,active.IsEmpty()?FString(TEXT("Offline rules   ·   No GPU required")):
        fit.Size+TEXT("   ·   ")+fit.Status,active.IsEmpty()?Mint:fit.Color,Body);
    if(!active.IsEmpty() && !active.StartsWith(TEXT("ChatGPT / "))) ui.text(x,row+147,right-x,TEXT("Estimate assumes one model with 8K context."),Muted,Secondary);
    if(!minds.ForcedOffline && !minds.Locked && (active.IsEmpty() || active.StartsWith(TEXT("ChatGPT / ")))){
        auto mode=minds.Parallelism==1?FString(TEXT("ChatGPT: sequential")):
            FString::Printf(TEXT("ChatGPT: %d parallel"),minds.Parallelism);
        if(ui.button(x,row+141,right-x,26,mode,false,TEXT("Cycle ChatGPT request limit from 1 to 4. Local models stay sequential.")))
            minds.Parallelism=minds.Parallelism%4+1;
    }
    float left=frame.x+width,top=frame.foot-108,room=frame.w-width-180;
    ui.panel(left,top,frame.w-width,108);
    ui.box(left+12,top,frame.w-width-24,1,Rule);
    int visible=FMath::Min(world.size(),FMath::Max(1,int(room/90)));
    int last=world.size()-visible;
    if(last){
        if(ui.button(left+6,top+36,24,28,TEXT("<"),false,TEXT("Previous settlers"))) Form.firstPerson-=visible;
        if(ui.button(left+room+34,top+36,24,28,TEXT(">"),false,TEXT("Next settlers"))) Form.firstPerson+=visible;
        if(ui.over(left,top,room+56,108) && !blocked) Form.firstPerson+=int(key(EKeys::MouseScrollDown))-int(key(EKeys::MouseScrollUp));
    }
    Form.firstPerson=FMath::Clamp(Form.firstPerson,0,last);
    for(int i=0;i<visible;i++){
        int id=i+Form.firstPerson;
        float slot=room/visible,cx=left+32+slot*(i+.5f);
        auto& member=world.people[id];
        portrait(ui,cx-27,top+14,54,member);
        ui.text(cx-slot/2,top+84,slot,str(member.fullName()),Paper,Secondary,false,1);
        if(ui.hit(cx-slot/2,top+6,slot,90)){
            Selected=id;
            VillageTab=1;
        }
    }
    if(ui.button(left+room+64,top+36,102,32,TEXT("Edit roster"))) VillageTab=1;
    if(blocked && Form.menu){
        ui.click=pc->WasInputKeyJustPressed(EKeys::LeftMouseButton);
        int index=Form.menu-1;
        int choice=ui.popup(field,y+index*step+Control,index==0?lands:index==2?weather:ranges,
            index==0?Region:index==2?int(world.weather):int(EqualRoster),Form.cursor,Form.offset);
        if(choice>=0){
            if(index==0) Region=choice;
            if(index==2) world.weather=static_cast<decltype(world.weather)>(choice);
            if(index==4) EqualRoster=choice!=0;
        }
        if(choice!=-2) Form.menu=0;
    }
    if((!blocked || ModelMenu) && !Form.menu && !Form.focus) ModelField(x,row+39,right-x-86,1);
    ui.tooltip();
}
