#include "StormView.h"
#include "Engine/Canvas.h"
#include "Engine/GameViewportClient.h"
#include "InputKeyEventArgs.h"
#include "UnrealClient.h"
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
    const bool Check=FParse::Param(FCommandLine::Get(),TEXT("StormCheck"));
    if(Check){
        ++CheckFrame;
        auto* viewport=PC->GetWorld()->GetGameViewport()->Viewport;
        auto input=[&](FKey button,EInputEvent event){
            PC->InputKey(FInputKeyEventArgs(viewport,FInputDeviceId::CreateFromInternalId(0),button,event,event==IE_Pressed?1.f:0.f,false,FPlatformTime::Cycles64()));
        };
        if(CheckFrame==10) input(EKeys::SpaceBar,IE_Pressed);
        if(CheckFrame==11) input(EKeys::SpaceBar,IE_Released);
        if(CheckFrame==14) input(EKeys::Right,IE_Pressed);
        if(CheckFrame==19) input(EKeys::Right,IE_Released);
        if(CheckFrame==20) input(EKeys::MouseScrollUp,IE_Pressed);
        if(CheckFrame==21) input(EKeys::MouseScrollUp,IE_Released);
        if(CheckFrame==30) input(EKeys::Three,IE_Pressed);
        if(CheckFrame==31) input(EKeys::Three,IE_Released);
        if(Sim.time>=600 && Helper<0){
            for(int i=1;i<8;i++) if(Sim.people[i].helped>=0){Helper=i;break;}
            if(Helper>=0){
                auto target=Sim.people[Helper].pos;
                PC->SetMouseLocation(int((target.x-Focus.x)*Zoom+(Canvas->SizeX-300)/2),int((target.y-Focus.y)*Zoom+Canvas->SizeY/2));
                CheckFrame=10000;
                Rate=0;
            }
        }
        if(Helper>=0 && CheckFrame==10005) input(EKeys::LeftMouseButton,IE_Pressed);
        if(Helper>=0 && CheckFrame==10006) input(EKeys::LeftMouseButton,IE_Released);
        if(Helper>=0 && CheckFrame==10020) Rate=16;
    }
    auto key=[&](FKey K){return PC->WasInputKeyJustPressed(K);};
    if(key(EKeys::SpaceBar)) Rate=Rate?0:1;
    if(key(EKeys::One)) Rate=1;
    if(key(EKeys::Two)) Rate=4;
    if(key(EKeys::Three)) Rate=16;
    if(key(EKeys::R)||key(EKeys::D)){
        Sim=key(EKeys::R)?Storm(FMath::Rand(),false):Storm();
        Focus={};
        Zoom=14;
        Seconds=0;
        Selected=0;
    }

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
        if(Check && (Sim.time==180 || Sim.time==360 || Sim.time==540)){
            FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Weather%d.png"),Sim.time),false,false);
        }
        if(Sim.time%60==0){
            UE_LOG(LogTemp,Display,TEXT("Storm t=%d roofs=%d pairs=%d wetA=%.2f"),Sim.time,Sim.roofs(),Sim.pairs,Sim.people[0].wet);
        }
        if(Sim.time==720 && (Check||FParse::Param(FCommandLine::Get(),TEXT("StormTrace")))) UKismetSystemLibrary::QuitGame(this,PC,EQuitPreference::Quit,false);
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
    if(Sim.time>=Sim.start-120 && Sim.time<Sim.end)
        DrawRect(Blue.CopyWithNewOpacity(.09f),0,0,W-300,H);
    // The lower half is the slow, muddy approach used by the movement rule.
    DrawRect(FLinearColor(.21,.105,.05,Sim.mud*.5),X({-128,0}),Y({0,0}),256*Zoom,128*Zoom);
    for(auto& tree:Sim.trees){
        float x=X(tree.pos),y=Y(tree.pos);
        if(x<-30||x>W-270||y<-35||y>H+55) continue;
        if(&tree-Sim.trees.data()<90){
            DrawLine(x,y+6,x+13,y+10,Ink.CopyWithNewOpacity(.35),7);
            DrawLine(x,y+6,x,y-22,FLinearColor(.22,.11,.04),6);
            for(int tier=0;tier<3;tier++){
                float half=16-tier*3;
                float base=y-6-tier*9;
                DrawLine(x-half,base,x,base-17,FLinearColor(.035,.125,.075),9);
                DrawLine(x,base-17,x+half,base,FLinearColor(.07,.24,.14),9);
                DrawLine(x-half+3,base,x+half-3,base,FLinearColor(.045,.16,.09),7);
            }
        }
        if(tree.stock) DrawLine(x-11,y+9,x+9,y+6,Gold,3);
        if(tree.stock) label(x-7,y,FString::FromInt(tree.stock),Gold);
    }
    const TCHAR* names[]={TEXT("Water"),TEXT("Berries"),TEXT("Stone"),TEXT("Fibre")};
    for(int k=0;k<4;k++){
        auto a=Sim.resources[k];
        float bx=X(a),by=Y(a);
        if(k==0){
            DrawLine(bx-19,by,bx+19,by,Blue,14);
            DrawLine(bx-10,by-3,bx+4,by-3,FLinearColor::White,2);
        } else if(k==1){
            for(int j=-1;j<=1;j++){
                DrawRect(FLinearColor(.025,.12,.045),bx+j*9-6,by-9,12,14);
                DrawRect(FLinearColor(.95,.12,.2),bx+j*9-3,by-5,6,6);
            }
        } else if(k==2){
            DrawLine(bx-10,by,bx+3,by-5,FLinearColor(.33,.38,.42),13);
            DrawLine(bx,by,bx+12,by,FLinearColor(.6,.61,.58),9);
        } else for(int j=-2;j<=2;j++) DrawLine(bx,by+6,bx+j*5,by-12,Gold,3);
        label(X(a)-15,Y(a)+7,names[k]);
    }
    float mx=0,my=0;
    PC->GetMousePosition(mx,my);
    double near=24;
    if(key(EKeys::LeftMouseButton) && mx<W-300){
        for(int i=0;i<8;i++){
            auto pos=Sim.people[i].pos;
            double distance=std::hypot(mx-X(pos),my-Y(pos));
            if(distance<near){Selected=i;near=distance;}
        }
    }
    for(int i=0;i<8;i++){
        auto& p=Sim.people[i];
        float x=X(p.site),y=Y(p.site);
        if(p.wood){
            for(int j=p.work/30;j<p.wood;j++) DrawRect(Gold,x-16,y+j*3,32,2);
            if(p.work>0) DrawLine(x-19,y,x,y-22,FLinearColor::White,3);
            if(p.work>=45) DrawLine(x,y-22,x+19,y,FLinearColor::White,3);
            DrawRect(FLinearColor(.56,.26,.09),x-18,y-16,36*p.work/180.,16);
        }
        x=X(p.pos);y=Y(p.pos);
        if(p.partner>=0 && p.source>=0 && p.load){
            x-=10;
            DrawLine(x,y+9,x+22,y+9,Gold,4);
        } else if(p.partner>=0 && p.source<0 && p.task==Carry) x+=10;
        if(p.task==Rest || (p.task==Sleep && Sim.covered(i))) y+=7;
        float stride=p.task==Rest||p.task==Sleep?0:FMath::Sin(GetWorld()->TimeSeconds*10)*4;
        DrawLine(x-4,y+5,x-4+stride,y+16,Ink,4);
        DrawLine(x+4,y+5,x+4-stride,y+16,Ink,4);
        DrawRect(FLinearColor(.89,.64,.41),x-5,y-17,10,8);
        DrawRect(FLinearColor::MakeFromHSV8(i*31,170,215),x-11,y-7,22,10);
        if(i==Selected) DrawRect(Gold,x-10,y-12,20,24);
        DrawRect(p.wet>.4?Blue:Ink,x-8,y-10,16,20);
        label(x-5,y-9,FString::Chr('A'+i));
        if(p.task==Drink||p.task==Eat||p.task==Rest||p.task==Build)
            label(x+12,y-19,p.task==Drink?TEXT("Drink"):p.task==Eat?TEXT("Eat"):p.task==Rest?TEXT("Rest"):TEXT("Build"),Gold);
        if(p.load==1) DrawRect(Gold,x-12,y+10,p.load*9,4);
    }
    if(Sim.rain()) for(int j=0;j<160;j++){
        float x=FMath::Fmod(j*137.f,W),y=FMath::Fmod(j*83.f+GetWorld()->TimeSeconds*320,H);
        DrawLine(x,y,x-4,y+11,Blue.CopyWithNewOpacity(.45f));
    }
    if(H>0 && W>300 && Sim.rain()) for(int j=0;j<110;j++){
        float x=FMath::Fmod(j*113.f,W-300),y=FMath::Fmod(j*71.f+float((Sim.time+Seconds)*130),H);
        DrawLine(x,y,x-3,y+10,Blue.CopyWithNewOpacity(.5),1);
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
    label(left,184,FString::Printf(TEXT("Roofs %d   Guest %c   Bed %c   %s"),Sim.roofs(),p.guest<0?45:65+p.guest,p.bed<0?45:65+p.bed,Sim.covered(Selected)?TEXT("Dry"):TEXT("Exposed")));
    label(left,545,UTF8_TO_TCHAR(p.reason.c_str()),Gold);
    label(left,568,FString::Printf(TEXT("Known sources %d    Trust %.2f"),int(p.discovered.size()),p.trust));
    label(left,590,TEXT("Two places per roof  /  owner + guest"));
    label(left,210,FString::Printf(TEXT("Deliveries remembered   %d"),p.memory));
    label(left,236,UTF8_TO_TCHAR(p.last.c_str()));
    if(p.helped>=0) label(left,256,FString::Printf(TEXT("Helped %c haul at %ds"),65+p.helped,p.helpedAt),Gold);
    if(p.mealAt) label(left,615,FString::Printf(TEXT("Last meal   %ds"),p.mealAt));
    label(left,280,TEXT("CLEARING LOG"),Gold);
    for(int j=0;j<6;j++) label(left,310+j*22,UTF8_TO_TCHAR(Sim.feed[j].c_str()));
    label(left,470,TEXT("Space pause    1 / 2 / 3 speed"));
    label(left,495,TEXT("Arrows pan    Wheel zoom    Click inspect"));
    label(left,520,TEXT("D demo 731    R random restart"));
    if(Check && (CheckFrame==12 || CheckFrame==24 || (Helper>=0 && CheckFrame==10008))){
        UE_LOG(LogTemp,Display,TEXT("Observer frame=%d t=%d rate=%d focus=%.2f zoom=%.2f selected=%c target=%d helped=%d at=%d last=%s"),
            CheckFrame,Sim.time,Rate,Focus.x,Zoom,65+Selected,Helper,p.helped,p.helpedAt,UTF8_TO_TCHAR(p.last.c_str()));
        FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Observer%d.png"),CheckFrame),false,false);
    }
}
