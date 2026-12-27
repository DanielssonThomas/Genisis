// Supply the same viewport input to Slate widgets and world deprojection.
// The tour owns a screen pixel until its next move, even as the camera turns.
void AStormView::ReviewPointer(FIntPoint pixel){
    auto* viewport=GetWorld()->GetGameViewport()->GetGameViewport();
    const auto& geometry=viewport->GetCachedGeometry();
    const FVector2D screen=geometry.LocalToAbsolute(FVector2D(pixel)/geometry.Scale);
    const TSet<FKey> buttons;
    viewport->OnMouseMove(geometry,FPointerEvent(0,screen,screen,buttons,EKeys::Invalid,0,FModifierKeysState()));
}

// Opt-in controller tour. All changes to the disposable scene happen here,
// outside query, drawing and the mutation-guarded sync.
void AStormView::TargetReview(const FString& path,bool film){
    using namespace Clearing;
    auto& owner=Camp();
    auto& s=owner.Sim;
    auto* pc=GetOwningPlayerController();
    auto press=[&](FKey key,bool down){
        pc->InputKey(FInputKeyEventArgs(GetWorld()->GetGameViewport()->Viewport,
            FInputDeviceId::CreateFromInternalId(0),key,down?IE_Pressed:IE_Released,down?1.f:0.f,false,FPlatformTime::Cycles64()));
    };
    auto move=[&](FVector at){
        FVector2D pixel;
        if(pc->ProjectWorldLocationToScreen(at,pixel)) ReviewPixel=FIntPoint(int(pixel.X),int(pixel.Y));
        else UE_LOG(LogTemp,Error,TEXT("Target projection failed frame=%d"),LakeFrame);
    };
    auto picture=[&](FString name){ FScreenshotRequest::RequestScreenshot(path/(name+TEXT(".png")),false,false); };
    const int frame=LakeFrame-180;
    if(frame<0 || !Grove) return;
    UIDelta=1.f/30; HiddenUI=false; Chronicle=false;
    // Reproduce a second pointer move between the scripted aim and its checks.
    if(FParse::Param(FCommandLine::Get(),TEXT("LakeDisturbPointer")) &&
       (film ? (frame==10 || frame==236) : (frame%45==10 || frame==13*45+31))){
        ReviewPointer({4,4});
        float x=-1,y=-1;
        const bool valid=pc->GetMousePosition(x,y);
        UE_LOG(LogTemp,Display,TEXT("Pointer interference frame=%d valid=%d pixel=%.0f,%.0f prior=%d/%d"),
            frame,valid,x,y,int(UnderCursor.kind),UnderCursor.index);
    }
    auto result=[&](bool ok,const TCHAR* label){
        UE_LOG(LogTemp,Display,TEXT("Target %s %s kind=%d index=%d part=%d hover=%d/%d calls=%d"),
            ok && !owner.Minds.Calls?TEXT("PASS"):TEXT("FAIL"),label,int(Inspected),Current().index,ObjectPart,
            int(UnderCursor.kind),UnderCursor.index,owner.Minds.Calls);
    };
#include "Settlement.inl"
    if(film){
        owner.Rate=frame<46?0:1;
        const bool walker=FParse::Param(FCommandLine::Get(),TEXT("LakeWalker"));
        const bool animal=!walker && frame>=227;
        const auto at=animal?Grove->Animal(0):Grove->Character(0);
        if(frame>140){
            if(!Following) Focus={at.Y*.01,-at.X*.01};
            Angle=FMath::Lerp(0.,36.,FMath::SmoothStep(140.,360.,double(frame)));
            Zoom=animal?57:46; Tilt=animal?34:35;
        }
        if(frame==1 || (animal && frame==233)) move(at+FVector(0,0,animal?26:0));
        if(frame==22 || frame==23 || (animal && (frame==239 || frame==240))) press(EKeys::LeftMouseButton,frame==22 || frame==239);
        if(frame==33 || frame==250) ReviewPixel={4,4};
        if(frame==35 || frame==36 || (animal && (frame==252 || frame==253))) press(EKeys::F,frame==35 || frame==252);
        if(frame==15) result(UnderCursor==Picking::Target{Subject::Resident,0},TEXT("hover"));
        if(frame==50 || frame==220 || frame==260 || frame==362)
            result(Following && Current()==Picking::Target{animal?Subject::Wildlife:Subject::Resident,0},animal?TEXT("hare follow"):TEXT("settler follow"));
        if(frame%15==0) UE_LOG(LogTemp,Display,TEXT("Follow %d t=%d resident=%.2f,%.2f animal=%.2f,%.2f"),frame,s.time,
            s.people[0].pos.x,s.people[0].pos.y,s.beasts[0].pos.x,s.beasts[0].pos.y);
        if(frame==368){
            auto spot=animal?s.beasts[0].pos:s.people[0].pos;
            auto initial=animal?Point{-12.54,3.97}:Point{-11.84,3.2};
            Point rendered{at.Y*.01,-at.X*.01};
            result(spot.distance(initial)>1 && Focus.distance(rendered)<1.1 && Following,TEXT("movement and camera"));
        }
        if(frame>=322 && frame<370){
            FVector2D pixel;
            if(!pc->ProjectWorldLocationToScreen(at,pixel) || pixel.X<.15*Canvas->SizeX || pixel.X>.85*Canvas->SizeX)
                UE_LOG(LogTemp,Error,TEXT("Follow target outside central view frame %d"),frame);
        }
        if(frame<370) picture(FString::Printf(TEXT("Frame%04d"),frame));
        if(frame>=373) UKismetSystemLibrary::QuitGame(this,pc,EQuitPreference::Quit,false);
        return;
    }
    const int n=frame/45,t=frame%45;
    struct Case {const TCHAR* label;Subject kind;int id;};
    const Case checks[]={
        {TEXT("Tree"),Subject::Timber,0},{TEXT("Loose"),Subject::Supply,2},
        {TEXT("Reeds"),Subject::Supply,3},{TEXT("Water"),Subject::Supply,0},
        {TEXT("Berries"),Subject::Supply,1},{TEXT("Fire"),Subject::Fire,0},
        {TEXT("Boar"),Subject::Wildlife,2},{TEXT("Bear"),Subject::Wildlife,3},
        {TEXT("House"),Subject::Site,1},{TEXT("Rack"),Subject::Storage,1},
        {TEXT("Logs"),Subject::Timber,90},{TEXT("Forest"),Subject::Woodland,-1},
        {TEXT("Overlap"),Subject::Resident,0},{TEXT("Distant"),Subject::Resident,0},
        {TEXT("Deer"),Subject::Wildlife,4}
    };
    if(n>=UE_ARRAY_COUNT(checks)){UKismetSystemLibrary::QuitGame(this,pc,EQuitPreference::Quit,false);return;}
    auto item=checks[n];
    if(!frame){
        s.beasts.push_back({{2,6},Storm::Boar});
        s.beasts.push_back({{-3,5},Storm::Boar});
        s.beasts.push_back({{4,5},Storm::Bear});
        s.beasts.push_back({{-4,7},Storm::Deer});
        s.people[1].work=180; s.people[1].wood=6; s.people[1].furniture.set(Rack);
        s.trees.push_back({{-6,3},3,-1});
        ++s.stockRevision;
    }
    Tilt=54; Angle=12; Zoom=34;
    double height=36;
    switch(n){
    case 0: Focus=s.trees[0].pos; Zoom=14; height=330;break;
    case 1: Focus=s.resources[2]; Focus.x-=1.08; Focus.y+=.65; height=10; Zoom=59; Tilt=72; break;
    case 2: Focus=s.resources[3]; break;
    case 3: Focus=s.resources[0]; height=0; Zoom=22;break;
    case 4: Focus=s.resources[1];break;
    case 5: Focus={};break;
    case 6: case 7: case 14:
        Focus=s.beasts[item.id].pos; height=n==6?43:70;
        if(t==30 || t==31) press(EKeys::F,t==30);
        if(t==37) result(Following && Current()==Picking::Target{Subject::Wildlife,item.id},TEXT("wildlife follow"));
        if(t==41 || t==42) press(EKeys::F,t==41);
        break;
    case 8: Focus=s.people[1].site; Zoom=21; height=146; break;
    case 9: Focus=s.people[1].site; Focus.y-=1.48; Focus.x+=.48; Zoom=32; Angle=198; Tilt=38; height=78; break;
    case 10: Focus=s.trees.back().pos; height=12; Tilt=77; break;
    case 11:{
        double best=1.e6;
        for(auto& cell:s.woodland) for(Point tree:cell.second){
            double r=tree.distance({22,4});
            if(r<best){best=r;Focus=tree;}
        }
        Zoom=11; Tilt=79; height=325;break;
    }
    case 12:
        Angle=-90; Tilt=26; Zoom=53;
        Focus={-12.45,3.2}; height=92;
        break;
    case 13: Focus=s.people[0].pos; Zoom=2.3; Tilt=79; height=85; break;
    }
    if(t==6) move(Grove->Ground(Focus)+FVector(0,0,height));
    if(t==12) picture(FString(TEXT("Hover"))+item.label);
    if(t==14 || t==15) press(EKeys::LeftMouseButton,t==14);
    if(t==26){
        bool expected=Inspect && Inspected==item.kind && (item.id<0 || Current().index==item.id) && Current()==UnderCursor;
        if(n==1) expected&=ObjectPart>Storm::Shelves;
        result(expected,item.label);
        picture(item.label);
    }
    if(n==1 && t==29) for(int j=0;j<Storm::Loose;j++) s.takeStone(s.people[0]);
    if(n==1 && t==39){result(!Inspect,TEXT("depletion"));picture(TEXT("Depleted"));}
    if(n==6 && t==29){s.beasts[1].awayUntil=s.time+90;++s.time;}
    if(n==6 && t==39) result(Current()==Picking::Target{Subject::Wildlife,2},TEXT("reordered boar"));
    if(n==12 && (t==29 || t==30)) press(EKeys::Z,t==29);
    if(n==12 && t==39){result(Current()==Picking::Target{Subject::Resident,1} && Current()==UnderCursor,TEXT("cycle"));picture(TEXT("Cycle"));}
    if(n==13 && t==29) ReviewPixel={Canvas->SizeX-100,140};
    if(n==13 && (t==32 || t==33)) press(EKeys::LeftMouseButton,t==32);
    if(n==13 && t==39) result(!UnderCursor && Current()==Picking::Target{Subject::Resident,0},TEXT("UI consumption"));
}
