void AStormView::Preview(){
    const auto& world=Camp().Sim;
    if(!PreviewWorld || PreviewWorld->weather!=world.weather || PreviewWorld->intensity!=world.intensity)
        Previewing=false;
    if(!Previewing && Grove){Grove->Destroy();Grove=nullptr;}
    Previewing=true;
    if(!Grove){
        // Show the selected forecast now, without advancing the simulation or its save.
        PreviewWorld=MakeShared<Storm>(world);
        if(!world.legacy) PreviewWorld->settle();
        PreviewWorld->explored.set();
        PreviewWorld->start=PreviewWorld->time;
        PreviewWorld->end=PreviewWorld->time+240;
        Grove=GetWorld()->SpawnActor<AGrove>();
        Grove->Create(*PreviewWorld,Fidelity,EnvironmentEffects);
        Grove->SetRange(DrawMetres[RenderPreset]);
        FVector target=Grove->Ground({});
        FRotator view(-54,-25,0);
        FRotationMatrix axes(view);
        FVector centre=target-axes.GetUnitAxis(EAxis::Y)*720+axes.GetUnitAxis(EAxis::Z)*-70;
        Eye->SetActorLocationAndRotation(centre-view.Vector()*6100,view);
        Grove->ClearSight(Eye->GetActorLocation(),Grove->Ground({0,0}),true);
    }
    if(VillageTab==0 && !SettingsPage) Grove->Sync(*PreviewWorld,UIDelta,Grove->Ground({}),0);
}

// One strip per corner. Secondary actions live in the village and journal.
void AStormView::Interface(int hover){
    using namespace CampUI;
    Sheet ui(*this,Canvas);
    auto& state=Camp();
    auto& s=state.Sim;
    auto& m=state.Minds;
    auto key=[&](FKey button){return GetOwningPlayerController()->WasInputKeyJustPressed(button);};
    auto& person=s.people[Selected];
    if(Debug){
        float x=ui.w-330,y=22;
        ui.panel(x-16,16,330,ui.h-32);
        auto line=[&](FString value,FLinearColor ink=Paper){ui.text(x,y+=25,298,value,ink,11);};
        line(TEXT("GENISIS    /    DEBUG    F3"),Mint);
        line(FString::Printf(TEXT("t = %ds    %dx    %s"),s.time,state.Rate,climate(s)));
        line(who(person)+TEXT("    ")+task(person),Gold);
        line(str(person.reason));
        line(FString::Printf(TEXT("Thirst %.0f   Hunger %.0f   Fatigue %.0f"),100*person.thirst,100*person.hunger,100*person.tired));
        line(FString::Printf(TEXT("Wet %.0f   Chill %.0f   Mud %.0f"),100*person.wet,100*person.cold,100*s.mud));
        line(FString::Printf(TEXT("Wood %d/6    Work left %d    Load %d"),person.wood,180-person.work,person.load));
        line(FString::Printf(TEXT("Roofs %d   Guest %d   Bed %d   %s"),s.roofs(),person.guest+1,person.bed+1,s.covered(Selected)?TEXT("Dry"):TEXT("Exposed")));
        line(FString::Printf(TEXT("Sources %d    Trust %.2f"),int(person.discovered.size()),person.trust));
        line(TEXT("MEMORY"),Mint);
        line(FString::Printf(TEXT("Deliveries %d    Meal %ds"),person.memory,person.mealAt));
        line(str(person.last));
        if(person.helped>=0) line(FString::Printf(TEXT("Helped #%02d haul at %ds"),person.helped+1,person.helpedAt),Gold);
        line(TEXT("CLEARING LOG"),Mint);
        for(auto& note:s.feed) line(str(note));
        ui.tooltip();
        return;
    }
    const float x=ui.w-338;
    if(HelpOpen) ui.click=false;
    if(Inspect && Grove && Inspected==Subject::Resident){
        FVector2D pixel;
        if(GetOwningPlayerController()->ProjectWorldLocationToScreen(Grove->Character(Selected)+FVector(0,0,124),pixel)){
            float cx=pixel.X/ui.scale,cy=pixel.Y/ui.scale-7;
            for(int i=0;i<2;i++){
                ui.line(cx-6,cy-5,cx,cy,i?Mint:Ink,i?3:6);
                ui.line(cx,cy,cx+6,cy-5,i?Mint:Ink,i?3:6);
            }
        }
    }
    float iconY=ui.h-50;
    bool overStats=ui.over(18,iconY,128,32);
    if(!HelpOpen && ui.hit(18,iconY,128,32)){
        WorldOpen=true;WorldTab=0;RankOffset=0;ChartDay=-1;
        ResumeRate=state.Rate;state.Rate=0;m.StepRequested=false;
        return;
    }
    bool onUI=overStats || ui.over(18,18,434,34)||ui.over(x,18,320,34)||
        (LogSlide>0 && ui.over(18-316*(1-ease(LogSlide)),80,308,LogHeight))||
        (InspectorSlide>0 && ui.over(ui.w-326+316*(1-ease(InspectorSlide)),80,308,InspectorHeight));
    if(key(EKeys::F1)) HelpOpen=!HelpOpen;
    if(key(EKeys::Escape)){
        if(HelpOpen) HelpOpen=false;
        else if(Inspect) Inspect=Following=false;
        else Chronicle=false;
    }
    if(!onUI && !HelpOpen && ui.click){
        Inspect=hover>=0;
        Inspected=Subject::Resident;
        DetailOffset=0;
        if(Inspect){Selected=hover;Page=0;InspectorMore=false;}
        else {
            Following=false;
            PickObject(ui);
        }
        ui.click=false;
    }
    ui.panel(18,18,434,34);
    for(int j=0;j<3;j++){
        float spread=4+j*1.5f,top=26+j*4;
        ui.line(36-spread,top+5,36,top,Mint,1.5f);
        ui.line(36,top,36+spread,top+5,Mint,1.5f);
    }
    ui.line(36,38,36,44,Mint,1.5f);
    ui.text(52,35,92,TEXT("First Storm"),Paper,Body,true);
    ui.text(149,35,88,number(s.size())+TEXT(" settlers"),Paper,Body);
    for(float left:{139.f,232.f,321.f,411.f}) ui.box(left,26,1,18,Rule);
    if(ui.over(18,18,214,34)) ui.hint=TEXT("Village   ·   F2");
    if(ui.hit(18,18,214,34) || ui.button(237,22,80,Control,TEXT("Village"),false,TEXT("Village   ·   F2"))) {Panel=true;VillageTab=0;}
    if(ui.button(326,22,80,Control,TEXT("Chronicle"),Chronicle,TEXT("Chronicle   ·   K"))) Chronicle=!Chronicle;
    if(ui.button(416,22,30,Control,TEXT("?"),HelpOpen,TEXT("Controls   ·   F1"))) HelpOpen=!HelpOpen;

    ui.panel(x,18,320,34);
    ui.text(x+10,35,101,FString::Printf(TEXT("Day %d   %s"),s.time/720+1,*stamp(s.time)),Paper,Body,true);
    FString actual=state.Rate?FString::Printf(TEXT("%.1fx"),state.Achieved):FString(TEXT("Paused"));
    ui.text(x+114,35,55,climate(s),Muted,Body);
    if(ui.over(x,18,173,34)) ui.hint=TEXT("Simulation speed   ·   ")+actual;
    const int speeds[]={0,1,5,25};
    int slot=state.Rate==0?0:state.Rate==1?1:state.Rate==5?2:3;
    if(SpeedSlot<0) SpeedSlot=slot;
    SpeedSlot=FMath::Lerp(SpeedSlot,float(slot),1-FMath::Exp(-22*UIDelta));
    ui.box(x+173+35*SpeedSlot,22,35,Control,Mint,Corner);
    for(int j=0;j<4;j++){
        float sx=x+173+j*35;
        FLinearColor fg=FMath::Abs(SpeedSlot-j)<.5f?Ink:ui.over(sx,22,35,Control)?Mint:Paper;
        if(!j){ui.box(sx+13,29,3,12,fg,1);ui.box(sx+20,29,3,12,fg,1);}
        else ui.text(sx,35,35,number(speeds[j])+TEXT("x"),fg,Body,true,1);
        if(ui.over(sx,22,35,Control)) ui.hint=j?TEXT("Set speed to ")+number(speeds[j])+TEXT("x"):FString(TEXT("Pause simulation"));
        if(ui.hit(sx,22,35,Control)){state.Rate=speeds[j];if(!j) m.StepRequested=false;}
    }
    slide(LogSlide,Chronicle,UIDelta);
    slide(InspectorSlide,Inspect,UIDelta);
    if(LogSlide>0) Timeline(ui.w,ui.h);
    if(InspectorSlide>0) Details(ui.w,ui.h);
    if(!onUI && !Inspect && !Chronicle && !HelpOpen && hover>=0){
        auto& p=s.people[hover];
        float tx=FMath::Clamp(ui.mx-110,16.f,ui.w-236),ty=ui.my>186?ui.my-96:ui.my+20;
        ui.panel(tx,ty,220,68);
        ui.text(tx+16,ty+22,188,who(p),Paper,13,true);
        ui.text(tx+16,ty+46,188,task(p),Mint,11);
    }
    ui.panel(18,iconY,128,32);
    for(int j=0;j<3;j++) ui.box(30+5*j,iconY+23-(7+4*j),3,7+4*j,overStats?Mint:Paper,1);
    ui.text(54,iconY+16,86,TEXT("World status"),overStats?Mint:Paper,Body);
    if(overStats && !HelpOpen) ui.hint=TEXT("World status and knowledge tree");
    if(HelpOpen){
        ui.hint.Empty();
        ui.click=GetOwningPlayerController()->WasInputKeyJustPressed(EKeys::LeftMouseButton);
        float tx=(ui.w-418)/2,ty=(ui.h-438)/2;
        ui.panel(tx,ty,418,438);
        if(ui.close(tx+368,ty+16)) HelpOpen=false;
        ui.text(tx+24,ty+34,320,TEXT("Controls"),Paper,18,true);
        const TCHAR* actions[]={TEXT("Pan"),TEXT("Zoom"),TEXT("Rotate / tilt"),TEXT("Pause / step"),TEXT("Speed"),
            TEXT("Inspect / follow"),TEXT("Switch settler"),TEXT("Village / log"),TEXT("Settings"),TEXT("Debug / hide UI")};
        const TCHAR* keys[]={TEXT("Middle drag / arrows"),TEXT("Mouse wheel"),TEXT("Q E  /  PgUp PgDn"),TEXT("Space  /  ."),TEXT("1   2   3"),
            TEXT("Click or Tab  /  F"),TEXT("[   ]"),TEXT("F2  /  K"),TEXT("F8"),TEXT("F3  /  H")};
        for(int i=0;i<10;i++) ui.pair(tx+24,ty+83+33*i,370,actions[i],keys[i]);
        if(ui.click && !ui.over(tx,ty,418,438) && !onUI) HelpOpen=false;
    }
    if(LastMessage!=state.Message){LastMessage=state.Message;NoticeUntil=UIStamp+4;}
    FString notice=UIStamp<NoticeUntil?state.Message:FString();
    if(state.Saving.IsValid() || state.QueuedSave.IsSet()) notice=TEXT("Saving world ...");
    else if(state.LoadRequest>=0) notice=TEXT("Loading world ...");
    else if(state.Rate && m.Blocked && (m.Strict || m.Pacing))
        notice=FString::Printf(TEXT("Waiting   ·   %d settlers   ·   %.1fs   ·   F8"),m.Blocked,m.Age);
    else if(state.Rate && m.Failed && !m.Strict && !m.Locked)
        notice=FString::Printf(TEXT("%d errors   ·   F8 > Activity > View model log"),m.Failed);
    if(!notice.IsEmpty()){
        float width=FMath::Min(420.f,ui.w-784);
        ui.panel((ui.w-width)/2,ui.h-62,width,44);
        ui.text((ui.w-width)/2+10,ui.h-40,width-20,notice,Gold,11,true,1);
    }
    ui.tooltip();
}
