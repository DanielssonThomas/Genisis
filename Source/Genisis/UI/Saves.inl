void AStormView::Saves(FKey& command){
    using namespace CampUI;
    using namespace Clearing;
    Sheet ui(*this,Canvas);
    auto& state=Camp();
    auto frame=ui.workspace();
    auto* pc=GetOwningPlayerController();
    auto key=[&](FKey button){return pc->WasInputKeyJustPressed(button);};
    bool busy=state.Saving.IsValid() || state.QueuedSave.IsSet() || state.LoadRequest>=0;
    if(busy) Listed=false;
    if(!Listed && !busy){
        SavedWorlds.Reset();
        Form.library.Reset();
        auto includeWorld=[&](const FString& id){
            SetupState::World world(id);
            if(!world.manual.present && !world.automatic.present) return;
            int index=0;
            while(index<Form.library.Num() && Form.library[index].latest().modified>=world.latest().modified) ++index;
            SavedWorlds.Insert(id,index);
            Form.library.Insert(MoveTemp(world),index);
        };
        for(auto& id:VillageFiles::worlds()) includeWorld(id);
        includeWorld(FString());
        Listed=true;
        Form.firstWorld=0;
        WorldIndex=0;
        DeleteId.Empty();
    }
    float rail=FMath::Max(222.f,frame.rail+.02f*frame.w);
    float x=frame.x+19,y=frame.body+18,w=rail-38;
    ui.box(frame.x+rail,frame.body,1,frame.foot-frame.body,Rule);
    ui.text(x,y+12,w,TEXT("Saved worlds"),Paper,Section,true);
    ui.text(frame.x+rail+22,frame.foot+36,frame.w-rail-44,state.Message,Gold,Body);
    bool typing=Form.focus==2;
    if(!DeleteId.IsEmpty()) ui.click=false;
    if(typing){
        Form.type(pc);
        if(key(EKeys::Escape) || key(EKeys::Enter) || key(EKeys::Tab) || ui.click) Form.focus=0;
        ui.click=false;
    }
    if(ui.button(x,y+34,w-31,Control,Form.search.IsEmpty()?TEXT("Search worlds..."):Form.search,Form.focus==2,TEXT("Search by seed, landscape or world ID"))) Form.focus=2;
    if(ui.button(x+w-27,y+34,27,Control,TEXT("×"),false,TEXT("Clear search"))) Form.search.Empty();
    TArray<int> matches;
    auto title=[&](int i){
        if(SavedWorlds[i].IsEmpty()) return FString(TEXT("Earlier saves"));
        auto& snapshot=Form.library[i].latest();
        return (snapshot.valid?snapshot.land:FString(TEXT("World")))+TEXT("   ·   ")+SavedWorlds[i].Left(8);
    };
    if(Listed) for(int i=0;i<SavedWorlds.Num();i++){
        auto& info=Form.library[i].latest();
        FString terms=title(i)+TEXT(" ")+SavedWorlds[i]+TEXT(" ")+info.land+FString::Printf(TEXT(" %u"),info.seed);
        if(Form.search.IsEmpty() || terms.Contains(Form.search)) matches.Add(i);
    }
    if(!matches.Contains(WorldIndex)){
        WorldIndex=matches.IsEmpty()?INDEX_NONE:matches[0];
        DeleteId.Empty();
    }
    if(typing) Form.firstWorld=0;
    int rows=FMath::Max(1,int((frame.foot-y-114)/47));
    if(ui.over(x,y+68,w,rows*47)){
        Form.firstWorld+=int(key(EKeys::MouseScrollDown))-int(key(EKeys::MouseScrollUp));
    }
    if(!typing && DeleteId.IsEmpty() && (key(EKeys::Up) || key(EKeys::Down)) && matches.Num()){
        int index=FMath::Clamp(matches.Find(WorldIndex)+int(key(EKeys::Down))-int(key(EKeys::Up)),0,matches.Num()-1);
        WorldIndex=matches[index];
        Form.firstWorld=FMath::Clamp(Form.firstWorld,index-rows+1,index);
    }
    if(matches.Num()>rows){
        if(ui.button(x,frame.foot-39,w/2-3,26,TEXT("Previous"))) Form.firstWorld-=rows;
        if(ui.button(x+w/2+3,frame.foot-39,w/2-3,26,TEXT("Next"))) Form.firstWorld+=rows;
    }
    Form.firstWorld=FMath::Clamp(Form.firstWorld,0,FMath::Max(0,matches.Num()-rows));
    for(int j=Form.firstWorld;j<FMath::Min(matches.Num(),Form.firstWorld+rows);j++){
        int id=matches[j];
        auto& info=Form.library[id].latest();
        float line=y+72+(j-Form.firstWorld)*47;
        auto detail=info.valid?info.land+FString::Printf(TEXT("   ·   %u"),info.seed):info.status;
        if(ui.button(x,line,w,42,title(id),WorldIndex==id,detail)){
            WorldIndex=id;
            DeleteId.Empty();
        }
    }
    if(!matches.Num()) ui.text(x,y+92,w,busy?TEXT("Finishing checkpoint..."):SavedWorlds.Num()?TEXT("No matches"):TEXT("No saved worlds"),Muted,Body);
    x=frame.x+rail+22;
    w=frame.w-rail-44;
    float preset=frame.foot-134;
    ui.box(x,preset,w,1,Rule);
    ui.text(x,preset+35,w-334,TEXT("Roster preset"),Paper,Section,true);
    if(ui.button(x+w-320,preset+21,154,28,TEXT("Save preset   F6"))) command=EKeys::F6;
    if(ui.button(x+w-154,preset+21,154,28,TEXT("Load preset   F7"))) command=EKeys::F7;
    ui.box(x,preset+69,w,1,Rule);
    if(!Listed || !SavedWorlds.IsValidIndex(WorldIndex)){
        ui.text(x,y+48,w,busy?TEXT("Waiting for storage"):TEXT("No world selected"),Paper,16,true);
        ui.text(x,y+84,w,TEXT("Roster presets are available independently of world checkpoints."),Muted,Body);
        ui.tooltip();
        return;
    }
    auto& id=SavedWorlds[WorldIndex];
    auto& saved=Form.library[WorldIndex];
    auto& info=saved.latest();
    ui.text(x,y+20,w,title(WorldIndex),Paper,17,true);
    ui.text(x,y+50,w,id,Muted,Body);
    float table=preset-166;
    ui.box(x,y+76,w,table-y-108,Field,Corner);
    float center=(table+y+44)/2;
    if(info.valid){
        ui.text(x+20,center-35,w-40,info.land+FString::Printf(TEXT("    ·    Seed %u"),info.seed),Paper,17,true,1);
        ui.text(x+20,center,w-40,FString::Printf(TEXT("Day %d      ·      %d settlers      ·      %s"),info.time/720+1,info.count,*info.conditions),Mint,Section,true,1);
        ui.text(x+20,center+36,w-40,TEXT("No saved image available"),Muted,Body,false,1);
    } else ui.text(x+20,center,w-40,TEXT("No readable checkpoint"),Muted,Section,true,1);
    ui.text(x,table,w,TEXT("Restore point"),Paper,Section,true);
    ui.text(x+w*.29f,table,w*.22f,TEXT("World time"),Muted,Secondary);
    ui.text(x+w*.53f,table,w*.31f,TEXT("Last saved"),Muted,Secondary);
    for(int i=0;i<2;i++){
        auto& point=i?saved.automatic:saved.manual;
        float row=table+22+i*55;
        ui.box(x,row,w,1,Rule);
        ui.text(x+8,row+26,w*.27f,i?TEXT("Autosave"):TEXT("Manual save"),Paper,Body,true);
        ui.text(x+w*.29f,row+26,w*.23f,point.valid?FString::Printf(TEXT("Day %d, %s"),point.time/720+1,*stamp(point.time)):point.status,point.valid?Paper:Gold,Body);
        ui.text(x+w*.53f,row+26,w*.31f,point.date,Muted,Secondary);
        if(point.valid && !busy && DeleteId.IsEmpty() && ui.button(x+w-112,row+12,108,30,i?TEXT("Load   F10"):TEXT("Load   F9"))) command=i?EKeys::F10:EKeys::F9;
    }
    float bottom=preset+88;
    if(!busy && !id.IsEmpty() && VillageFiles::separateWorlds()){
        if(DeleteId==id){
            ui.click=pc->WasInputKeyJustPressed(EKeys::LeftMouseButton);
            ui.text(x,bottom+14,w-240,TEXT("Permanently delete all saves and profiles for ")+id+TEXT("?"),Gold,Body,true);
            if(ui.button(x+w-226,bottom,104,28,TEXT("Cancel")) || key(EKeys::Escape)) DeleteId.Empty();
            else if(ui.button(x+w-112,bottom,112,28,TEXT("Delete forever"))){
                state.Message=VillageFiles::eraseWorld(id)?TEXT("World deleted"):TEXT("Deletion incomplete");
                Listed=false;
                DeleteId.Empty();
            }
        } else if(ui.button(x,bottom,228,28,TEXT("Delete world and all saves"))) DeleteId=id;
    }
    ui.tooltip();
}
