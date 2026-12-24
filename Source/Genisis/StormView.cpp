#include "StormView.h"
#include "Engine/Canvas.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"

AStormMode::AStormMode(){
    HUDClass=AStormView::StaticClass();
    DefaultPawnClass=nullptr;
}

void AStormView::DrawHUD(){
    using namespace Clearing;
    auto* PC=GetOwningPlayerController();
    PC->bShowMouseCursor=true;
    auto key=[&](FKey K){return PC->WasInputKeyJustPressed(K);};
    if(key(EKeys::SpaceBar)) Rate=Rate?0:1;
    if(key(EKeys::One)) Rate=1;
    if(key(EKeys::Two)) Rate=4;
    if(key(EKeys::Three)) Rate=16;
    if(key(EKeys::R)) Sim=Storm(FMath::Rand(),false);
    if(key(EKeys::D)) Sim=Storm();
    if(key(EKeys::MouseScrollUp)) Zoom=FMath::Min(40.,Zoom*1.2);
    if(key(EKeys::MouseScrollDown)) Zoom=FMath::Max(2.,Zoom/1.2);
    double dt=GetWorld()->GetDeltaSeconds();
    Focus.x+=dt*500/Zoom*(PC->IsInputKeyDown(EKeys::Right)-PC->IsInputKeyDown(EKeys::Left));
    Focus.y+=dt*500/Zoom*(PC->IsInputKeyDown(EKeys::Down)-PC->IsInputKeyDown(EKeys::Up));
    if(Sim.time==0 && FParse::Param(FCommandLine::Get(),TEXT("StormTrace"))) Rate=16;
    Seconds+=dt*Rate;
    while(Seconds>=1){
        Sim.step();
        Seconds--;
        if(Sim.time%60==0){
            UE_LOG(LogTemp,Display,TEXT("Storm t=%d roofs=%d pairs=%d wetA=%.2f"),Sim.time,Sim.roofs(),Sim.pairs,Sim.people[0].wet);
        }
        if(Sim.time==720 && FParse::Param(FCommandLine::Get(),TEXT("StormTrace"))) UKismetSystemLibrary::QuitGame(this,PC,EQuitPreference::Quit,false);
    }
    float W=Canvas->SizeX,H=Canvas->SizeY;
    auto X=[&](Point a){return float((a.x-Focus.x)*Zoom+(W-300)/2);};
    auto Y=[&](Point a){return float((a.y-Focus.y)*Zoom+H/2);};
    auto label=[&](float x,float y,FString msg,FLinearColor c=FLinearColor::White){
        DrawText(msg,c,x,y,GEngine->GetSmallFont(),1.1f);
    };
    FLinearColor Gold(1,.68,.24),Ink(.018,.029,.035),Blue(.28,.73,.96);
    DrawRect(Ink,0,0,W,H);
    DrawRect(FLinearColor(.09,.19-Sim.mud*.07,.105),X({-128,-128}),Y({-128,-128}),256*Zoom,256*Zoom);
    for(auto& tree:Sim.trees){
        float x=X(tree.pos),y=Y(tree.pos);
        DrawRect(FLinearColor(.035,.105,.065),x-11,y-15,22,25);
        DrawRect(FLinearColor(.06,.27,.15),x-7,y-20,14,20);
        if(tree.stock) label(x-7,y,FString::FromInt(tree.stock),Gold);
    }
    const TCHAR* names[]={TEXT("Water"),TEXT("Berries"),TEXT("Stone"),TEXT("Fibre")};
    for(int k=0;k<4;k++){
        auto a=Sim.resources[k];
        DrawRect(k==0?Blue:Gold,X(a)-6,Y(a)-6,12,12);
        label(X(a)-15,Y(a)+7,names[k]);
    }
    float mx=0,my=0;
    PC->GetMousePosition(mx,my);
    double near=24;
    for(int i=0;i<8;i++){
        auto& p=Sim.people[i];
        float x=X(p.site),y=Y(p.site);
        if(p.wood){
            for(int j=0;j<p.wood;j++) DrawRect(Gold,x-16,y+j*3,32,2);
            DrawLine(x-19,y,x,y-22,FLinearColor::White,3);
            DrawLine(x,y-22,x+19,y,FLinearColor::White,3);
            DrawRect(FLinearColor(.56,.26,.09),x-18,y-16,36*p.work/180.,16);
        }
        x=X(p.pos);y=Y(p.pos);
        double d=std::hypot(mx-x,my-y);
        if(key(EKeys::LeftMouseButton)&&d<near){Selected=i;near=d;}
        if(i==Selected) DrawRect(Gold,x-10,y-12,20,24);
        DrawRect(p.wet>.4?Blue:Ink,x-8,y-10,16,20);
        label(x-5,y-9,FString::Chr('A'+i));
        if(p.load) DrawRect(Gold,x-12,y+10,p.load*9,4);
    }
    if(Sim.rain()) for(int j=0;j<160;j++){
        float x=FMath::Fmod(j*137.f,W),y=FMath::Fmod(j*83.f+GetWorld()->TimeSeconds*320,H);
        DrawLine(x,y,x-4,y+11,Blue.CopyWithNewOpacity(.45f));
    }
    float left=W-300;
    DrawRect(Ink,left,0,300,H);
    left+=16;
    auto& p=Sim.people[Selected];
    const TCHAR* tasks[]={TEXT("Deciding"),TEXT("Drink"),TEXT("Eat"),TEXT("Rest"),TEXT("Gather"),TEXT("Deliver"),TEXT("Meet at pole"),TEXT("Joint haul"),TEXT("Build"),TEXT("Shelter")};
    label(left,20,TEXT("GENISIS    /    FIRST STORM"),Gold);
    label(left,52,FString::Printf(TEXT("%02d:%02d    %dx    %s"),Sim.time/60,Sim.time%60,Rate,Sim.rain()?TEXT("Cold rain"):Sim.time>=Sim.start-120&&Sim.time<Sim.start?TEXT("Clouds"):TEXT("Clear")),Blue);
    label(left,83,FString::Printf(TEXT("%c    %s    |    Load %d"),'A'+Selected,tasks[p.task],p.load),Gold);
    label(left,110,FString::Printf(TEXT("Thirst %.0f   Hunger %.0f   Fatigue %.0f"),100*p.thirst,100*p.hunger,100*p.tired));
    label(left,134,FString::Printf(TEXT("Wet %.0f   Chill %.0f   Mud %.0f"),100*p.wet,100*p.cold,100*Sim.mud),Blue);
    label(left,160,FString::Printf(TEXT("Wood %d/6    Work left %d"),p.wood,180-p.work));
    label(left,184,FString::Printf(TEXT("Roofs %d    Places per roof 2"),Sim.roofs()));
    label(left,210,FString::Printf(TEXT("Deliveries remembered   %d"),p.memory));
    label(left,236,UTF8_TO_TCHAR(p.last.c_str()));
    if(p.helped>=0) label(left,256,FString::Printf(TEXT("Helped %c haul at %ds"),65+p.helped,p.helpedAt),Gold);
    label(left,280,TEXT("CLEARING LOG"),Gold);
    for(int j=0;j<6;j++) label(left,310+j*22,UTF8_TO_TCHAR(Sim.feed[j].c_str()));
    label(left,470,TEXT("Space pause    1 / 2 / 3 speed"));
    label(left,495,TEXT("Arrows pan    Wheel zoom    Click inspect"));
    label(left,520,TEXT("D demo 731    R random restart"));
}


