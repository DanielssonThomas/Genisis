#include "Camera/PlayerCameraManager.h"

bool FOpeningWalk::Configure(){
    const auto* args=FCommandLine::Get();
    Reload=FParse::Param(args,TEXT("OpeningReload"));
    FString profile;
    // Other scripted sessions may replace the scene, change rates, or alter provider state.
    for(const TCHAR* incompatible:{TEXT("FieldTrial"),TEXT("Lakeside"),TEXT("TickCheck"),TEXT("StormTrace"),
        TEXT("NullRHI"),TEXT("ObserverCheck"),TEXT("StormCheck"),TEXT("VillageCheck"),TEXT("DesktopCheck"),
        TEXT("LocalCheck"),TEXT("FiresideCheck"),TEXT("UIReview"),TEXT("DisplayCheck"),TEXT("InspectionCheck"),
        TEXT("InteriorCheck"),TEXT("WorldLibraryCheck"),TEXT("StorageCheck"),TEXT("GroveReview"),
        TEXT("ActivityCheck"),TEXT("DecisionCheck"),TEXT("RosterCheck"),TEXT("RateCheck"),TEXT("CampPartitionCheck")})
        if(FParse::Param(args,incompatible)) return false;
    int route=0;
    if(FParse::Value(args,TEXT("Route="),route)) return false;
    if(!FParse::Param(args,TEXT("OfflineLock")) || !FParse::Param(args,TEXT("NoSound")) ||
       !FParse::Param(args,TEXT("RenderOffscreen")) || !FParse::Param(args,TEXT("unattended")) ||
       !FParse::Param(args,TEXT("game")) || FParse::Param(args,TEXT("RecordRun"))==Reload ||
       !FParse::Value(args,TEXT("OpeningSeed="),Seed) || !FParse::Value(args,TEXT("OpeningFounder="),Founder) ||
       !FParse::Value(args,TEXT("OpeningOutput="),Output) || !FParse::Value(args,TEXT("UserDir="),profile) ||
       FPaths::IsRelative(Output) || FPaths::IsRelative(profile) ||
       !((Seed==44 && Founder==1) || (Seed==473 && Founder==5) || (Seed==731 && Founder==3))) return false;

    // VillageFiles and the stock recorder both derive their paths from ProjectSavedDir.
    // Verify the effective engine path, including any override or saved directory suffix.
    auto& files=IFileManager::Get();
    const auto root=FPaths::ConvertRelativePathToFull(FPaths::ProjectDir()/TEXT("Saved/OpeningWalk/Runs"));
    FString saved=FPaths::ProjectSavedDir();
    FPaths::NormalizeDirectoryName(saved);
    FPaths::NormalizeDirectoryName(profile);
    FPaths::NormalizeDirectoryName(Output);
    const FString label=FPaths::GetCleanFilename(Output);
    if(label.IsEmpty() || label.Contains(TEXT("..")) || FPaths::MakeValidFileName(label)!=label ||
       !FPaths::IsSamePath(FPaths::GetPath(Output),root) ||
       !FPaths::IsSamePath(profile,Output/TEXT("Profile")) ||
       !FPaths::IsSamePath(saved,profile/TEXT("Saved")) ||
       files.DirectoryExists(*(FPaths::ProjectSavedDir()/TEXT("Worlds"))) ||
       files.DirectoryExists(*(FPaths::ProjectSavedDir()/TEXT("Replays")))) return false;
    Output/=TEXT("Evidence");
    if(files.DirectoryExists(*Output) || !files.MakeDirectory(*Output,true)) return false;
    UE_LOG(LogTemp,Display,TEXT("OpeningWalk seed=%d founder=%d reload=%d saved=%s output=%s"),
        Seed,Founder,int(Reload),*FPaths::ProjectSavedDir(),*Output);
    return true;
}

void FOpeningWalk::Finish(AStormMode& owner,const TCHAR* error){
    if(Phase==EPhase::Done) return;
    Phase=EPhase::Done;
    owner.Rate=0;
    owner.Finished=true;
    if(!error && (Pending || Views!=Advances() || !Picture.IsEmpty())) error=TEXT("missing final camera observation");
    if(!error && !Reload && (!owner.Minds.Tape.out.is_open() || !owner.Minds.Tape.finish(owner.Sim)))
        error=TEXT("missing or incomplete replay");
    if(!owner.Minds.ForcedOffline || owner.Minds.Calls || owner.Sim.modelDecisions) error=TEXT("provider activity");
    if(!error && Reload && PairedViews!=2) error=TEXT("missing paired save view");
    if(!error && UnexpectedScreenshot) error=TEXT("shortcut requested a stock screenshot");
    if(!error && LostLighting) error=TEXT("shortcut changed lit view mode");
    UE_LOG(LogTemp,Display,TEXT("OpeningWalk %s seed=%d founder=%d steps=%d frames=%d visits=%d reload=%d calls=%d models=%d %s"),
        error?TEXT("FAIL"):TEXT("PASS"),Seed,Founder,Advances(),Frames,Visits,int(Repeated),owner.Minds.Calls,
        owner.Sim.modelDecisions,error?error:TEXT("complete"));
    UKismetSystemLibrary::QuitGame(&owner,owner.GetWorld()->GetFirstPlayerController(),EQuitPreference::Quit,false);
}

void FOpeningWalk::Capture(const TCHAR* label){
    if(!Picture.IsEmpty() || FScreenshotRequest::IsScreenshotRequested()){
        Failure=TEXT("overlapping capture");
        return;
    }
    Picture=Output/FString::Printf(TEXT("%d-%d-%03d-%s.png"),Seed,Founder,Steps,label);
    FScreenshotRequest::RequestScreenshot(Picture,false,false);
}

void FOpeningWalk::Observe(const Clearing::Person& p){
    Previous=p.pos;
    Trips=p.riverTrips;
    Drinks=p.supplies.drunk;
    Eaten=p.supplies.eaten;
    Fruit=p.intake.consumed.count[int(Clearing::Inventory::FoodGroup::Fruit)];
}

void FOpeningWalk::Sample(Clearing::Storm& s){
    using namespace Clearing;
    if(Phase!=EPhase::Walk || Pending || Advances()>=600 || Founder>s.size() || Founder>int(s.crowds.size())){
        Failure=TEXT("missing or unexpected advance");
        return;
    }
    ++Steps;
    Pending=true;
    const auto& p=s.people[Founder-1];
    const double moved=p.pos.distance(Previous);
    Length+=moved;
    const double water=p.pos.distance(s.resources[0]),fruit=p.pos.distance(s.productSite(Berries));
    const auto& route=s.crowds[Founder-1];
    UE_LOG(LogTemp,Display,TEXT("OpeningWalk route step=%d goal=%.6f,%.6f remaining=%.6f blocked=%d passing=%d"),
        Steps,route.goal.x,route.goal.y,p.pos.distance(route.goal),route.blocked,route.pass);
    // A successful spring.take increments riverTrips. The actor-specific
    // berry note follows crop.take, unlike stored food and depleted-patch waits.
    const bool drank=p.riverTrips==Trips+1 && p.supplies.drunk>Drinks && water<=s.resourceReach()+1.e-8;
    const bool ate=p.last=="ate berries" && p.hunger==0 && p.supplies.eaten>Eaten &&
        p.intake.consumed.count[int(Inventory::FoodGroup::Fruit)]>Fruit && fruit<=s.resourceReach()+1.e-8;
    UE_LOG(LogTemp,Display,TEXT("OpeningWalk step=%d time=%d founder=%d from=%.6f,%.6f to=%.6f,%.6f task=%d moved=%.6f path=%.6f spring=%.6f berries=%.6f trips=%d drank=%d ate=%d rulesFallback=%d"),
        Steps,s.time,Founder,Previous.x,Previous.y,p.pos.x,p.pos.y,int(p.task),moved,Length,
        water,fruit,p.riverTrips,int(drank),int(ate),int(s.fallback[Founder-1]));
    Observe(p);
    Event=int(drank)+2*int(ate);
    Visits|=Event;
    if(drank || ate) Capture(drank?TEXT("spring"):TEXT("berries"));
    else if(moved>0 && (p.task==Drink || p.task==Eat)){
        const int bit=p.task==Drink?1:2;
        if(!(Approaches&bit)){
            Approaches|=bit;
            Capture(bit==1?TEXT("to-spring"):TEXT("to-berries"));
        }
    }
    if(!Reload) return;
    if(Steps==8 && !Repeated){
        SavedLength=Length;
        Checkpoint=s.snapshot();
        Phase=EPhase::BeforeSave;
    }
    if(Steps==16){
        if(!Repeated){
            Continuation=s.snapshot();
            Phase=EPhase::Load;
        } else if(Continuation.empty() || Continuation!=s.snapshot()) Failure=TEXT("continuation mismatch");
        else UE_LOG(LogTemp,Display,TEXT("OpeningWalk continuation MATCH 8..16"));
    }
}

// UE's development PlayerInput also binds game shortcuts. Observe the actual
// viewport on release without replacing the player's save or panel keys.
static void OpeningViewport(FOpeningWalk& walk,const UGameViewportClient& viewport,const TCHAR* stage){
    const auto& flags=viewport.EngineShowFlags;
    const bool lit=viewport.ViewModeIndex==VMI_Lit && flags.Lighting && !flags.ShaderComplexity;
    // Keep both images and the continuation evidence even if a key changes mode.
    if(!lit) walk.LostLighting=true;
    UE_LOG(LogTemp,Display,TEXT("OpeningLight %s step=%d mode=%d lit=%d lighting=%d direct=%d fog=%d post=%d shaderComplexity=%d"),
        stage,walk.Steps,viewport.ViewModeIndex,int(lit),int(flags.Lighting),
        int(flags.DirectLighting),int(flags.Fog),int(flags.PostProcessing),int(flags.ShaderComplexity));
}

// Called before the setup return and normal key handling. Queue one press and
// one release on distinct frames, just like the existing selection review.
bool AStormView::OpeningWalkReview(){
    using namespace Clearing;
    using Phase=FOpeningWalk::EPhase;
    auto& owner=Camp();
    auto& walk=owner.Opening.GetValue();
    auto& s=owner.Sim;
    auto* pc=GetOwningPlayerController();
    auto fail=[&](const TCHAR* reason){
        UE_LOG(LogTemp,Display,TEXT("OpeningWalk phase=%d index=%d setup=%d focus=%d field='%s' requested=%u actual=%u ")
            TEXT("legacy=%d terrain=%d biome=%d count=%d equal=%d density=%g weather=%d intensity=%g selected=%d follow=%d panel=%d message='%s'"),
            int(walk.Phase),walk.Index,int(owner.Setup),Form.focus,*Form.seed,WorldSeed,s.seed,int(s.legacy),
            s.terrainVersion,int(s.biome),s.size(),int(s.equal),s.density,int(s.weather),s.intensity,
            Selected,int(Following),int(Panel),*owner.Message);
        walk.Finish(owner,reason);
        return false;
    };
    if(walk.Phase==Phase::Done) return false;
    if(!walk.Failure.IsEmpty()) return fail(*walk.Failure);
    if(!owner.Minds.ForcedOffline || owner.Minds.Calls || s.modelDecisions) return fail(TEXT("offline invariant"));
    if(walk.Frames<60 || !Canvas->SizeX || !Canvas->SizeY) return true;
    if(walk.Pending && !walk.Picture.IsEmpty() && !FScreenshotRequest::IsScreenshotRequested())
        return fail(TEXT("capture without camera observation"));
    if(!walk.Picture.IsEmpty()){
        if(FScreenshotRequest::IsScreenshotRequested()) return true;
        if(IFileManager::Get().FileSize(*walk.Picture)<=0) return fail(TEXT("missing screenshot"));
        UE_LOG(LogTemp,Display,TEXT("OpeningWalk capture %s"),*walk.Picture);
        walk.Picture.Empty();
    }
    auto input=[&](FKey key,bool down){
        pc->InputKey(FInputKeyEventArgs(GetWorld()->GetGameViewport()->Viewport,
            FInputDeviceId::CreateFromInternalId(0),key,down?IE_Pressed:IE_Released,down?1.f:0.f,false,FPlatformTime::Cycles64()));
        // Stock F9 requests a screenshot synchronously. UE clears the request
        // before the next HUD frame. Our own captures drain before input.
        if(walk.Reload && FScreenshotRequest::IsScreenshotRequested()){
            walk.UnexpectedScreenshot=true;
            UE_LOG(LogTemp,Display,TEXT("OpeningLight unexpected screenshot key=%s down=%d file=%s"),
                *key.ToString(),int(down),*FScreenshotRequest::GetFilename());
        }
    };
    if(walk.Held.IsValid()){
        input(walk.Held,false);
        if(walk.Held==EKeys::F1 || walk.Held==EKeys::F2 || walk.Held==EKeys::F3 ||
           walk.Held==EKeys::F4 || walk.Held==EKeys::F5 || walk.Held==EKeys::F9){
            // DrawHUD runs the game's key handlers after this review returns.
            // Check their result next frame before queuing another press.
            walk.ReleasedShortcut=walk.Held;
        }
        walk.Held=EKeys::Invalid;
        // DesktopCheck spaces seed presses three frames apart. Let the HUD
        // consume the release before the next digit (including the second 4).
        if(walk.Phase==Phase::Preview) walk.Wait=1;
        return true;
    }
    if(walk.ReleasedShortcut.IsValid()){
        const FKey key=walk.ReleasedShortcut;
        walk.ReleasedShortcut=EKeys::Invalid;
        OpeningViewport(walk,*GetWorld()->GetGameViewport(),*key.ToString());
        UE_LOG(LogTemp,Display,TEXT("OpeningWalk key=%s help=%d debug=%d panel=%d tab=%d editing=%d rate=%d"),
            *key.ToString(),int(HelpOpen),int(Debug),int(Panel),VillageTab,int(Editing),owner.Rate);
        // The first press of each pair turns the feature on, the second turns it off.
        const bool firstPress=!walk.Keys.IsEmpty() && walk.Keys[0]==key;
        if(key==EKeys::F1 && HelpOpen!=firstPress) return fail(TEXT("F1 help toggle"));
        if(key==EKeys::F3 && Debug!=firstPress) return fail(TEXT("F3 debug toggle"));
        if(key==EKeys::F4 && (!Panel || owner.Rate || VillageTab!=1 || Editing!=firstPress))
            return fail(TEXT("F4 paused edit toggle"));
        if(key==EKeys::F2 && Panel) return fail(TEXT("F2 did not close village panel"));
    }
    if(walk.Wait>0){--walk.Wait;return true;}
    if(!walk.Keys.IsEmpty()){
        walk.Held=walk.Keys[0];
        walk.Keys.RemoveAt(0);
        input(walk.Held,true);
        return true;
    }
    const int actor=walk.Founder-1;
    auto expected=[&](){
        return s.seed==unsigned(walk.Seed) && !s.legacy &&
            s.terrainVersion==Storm::ContinentalTerrain && s.biome==Forest && s.size()==8 &&
            !s.equal && s.density==1 && s.weather==Shower && s.intensity==1;
    };
    switch(walk.Phase){
    case Phase::Preview:{
        if(!owner.Setup) return fail(TEXT("setup bypassed"));
        if(!walk.Index){
            // Hit the live seed field with the same design units as WorldSetup.
            CampUI::Sheet ui(*this,Canvas);
            const auto frame=ui.workspace();
            const float step=FMath::Clamp((frame.foot-frame.body-238)/7,36.f,55.f);
            ReviewPointer({int((frame.x+24+frame.w*.30f*.32f+16)*ui.scale),int((frame.body+60+step+12)*ui.scale)});
            walk.Keys.Add(EKeys::LeftMouseButton);
        } else if(walk.Index==1){
            if(Form.focus!=1) return fail(TEXT("seed field did not receive focus"));
            const FKey digits[]={EKeys::Zero,EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,
                EKeys::Five,EKeys::Six,EKeys::Seven,EKeys::Eight,EKeys::Nine};
            for(TCHAR digit:FString::FromInt(walk.Seed)) walk.Keys.Add(digits[digit-'0']);
        } else if(walk.Index==2){
            if(Form.focus!=1 || Form.seed!=FString::FromInt(walk.Seed)) return fail(TEXT("typed seed"));
            walk.Keys.Add(EKeys::Enter);
        } else if(walk.Index==3){
            if(!expected() || Form.focus) return fail(TEXT("seed preview"));
            walk.Keys.Add(EKeys::Right);
        } else if(walk.Index==4){
            if(s.seed!=unsigned(walk.Seed+1)) return fail(TEXT("next preview"));
            walk.Keys.Add(EKeys::Left);
        } else {
            if(!expected() || Form.focus) return fail(TEXT("returned preview"));
            walk.Capture(TEXT("setup"));
            walk.Phase=Phase::Start;
            walk.Keys.Add(EKeys::Enter);
        }
        ++walk.Index;
        break;
    }
    case Phase::Start:{
        if(owner.Setup || owner.CompletedSteps || !expected()) return fail(TEXT("unexpected opening world"));
        const auto& p=s.people[actor];
        walk.Observe(p);
        const auto water=s.resources[0],fruit=s.productSite(Berries);
        if(fruit.distance(s.resources[1])>1.e-8) return fail(TEXT("berry supply mismatch"));
        // Compare with the generated sites before the all-founder validation.
        // This excludes a later stand warning that can replace the displayed message.
        auto proposed=MakeUnique<Storm>(s);
        proposed->placeStaples(s.people.front().pos);
        const bool relocated=water.distance(proposed->resources[0])>1.e-8 ||
            fruit.distance(proposed->resources[1])>1.e-8;
        UE_LOG(LogTemp,Display,TEXT("OpeningWalk terrain=%d seed=%u founder=%d spring=%.8f,%.8f berries=%.8f,%.8f initial=%.8f,%.8f suppliesFallback=%d message=%s"),
            s.terrainVersion,s.seed,walk.Founder,water.x,water.y,fruit.x,fruit.y,p.pos.distance(water),
            p.pos.distance(fruit),int(relocated),UTF8_TO_TCHAR(s.regeneration.c_str()));
        for(const auto& person:s.people) for(auto node:s.resources)
            if(person.pos.distance(node)>26 || !s.reachable(node)) return fail(TEXT("unreachable supply"));
        walk.Phase=walk.Reload?Phase::Shortcuts:Phase::Select;
        walk.Wait=40;
        break;
    }
    case Phase::Shortcuts:
        if(!Grove) return true;
        if(HelpOpen || Debug || Panel || Editing || owner.Rate) return fail(TEXT("expected paused camp before shortcuts"));
        walk.Keys={EKeys::F1,EKeys::F1,EKeys::F3,EKeys::F3};
        walk.Phase=Phase::Select;
        break;
    case Phase::Select:
        if(!Grove) return true;
        if(Selected!=actor){
            walk.Keys.Add(EKeys::RightBracket);
            break;
        }
        if(!Following) walk.Keys.Add(EKeys::F);
        walk.Phase=Phase::Follow;
        break;
    case Phase::Follow:
        if(Panel || !Following || Current()!=Picking::Target{Subject::Resident,actor})
            return fail(TEXT("resident selection or F"));
        walk.Phase=Phase::Settle;
        walk.Wait=40;
        break;
    case Phase::BeforeSave:
        // The last advance (including any approach shot) must reach the camera
        // first. Use the same paused follow interval as the restored selection.
        if(walk.Pending) return true;
        walk.Phase=Phase::Follow;
        break;
    case Phase::Settle:
        if(!Grove) return true;
        if(walk.Steps==8 && !walk.Repeated){
            walk.Capture(TEXT("before-save"));
            walk.Phase=Phase::Save;
        } else {
            walk.Phase=Phase::Walk;
            walk.Capture(walk.Repeated?TEXT("restored"):TEXT("camp"));
            walk.Keys.Add(EKeys::One);
        }
        break;
    case Phase::Walk:
        if(!walk.Reload && (!owner.Minds.Tape.out.is_open() || !owner.Minds.Tape.out.good())) return fail(TEXT("replay stream"));
        if(walk.Visits==3){
            if(walk.Pending || walk.Approaches!=3 || (walk.Reload && (!walk.Repeated || walk.Steps<16)))
                return fail(TEXT("missing approach or continuation"));
            walk.Finish(owner,nullptr);
            return false;
        }
        if(walk.Advances()>=600) return fail(TEXT("missing visit"));
        break;
    case Phase::Save:
        walk.Keys.Add(EKeys::F5);
        walk.Phase=Phase::Edit;
        break;
    case Phase::Edit:
        if(owner.Saving.IsValid()) return true;
        if(!Panel || owner.Message!=TEXT("Camp saved")) return fail(TEXT("manual save"));
        if(owner.Rate || Editing) return fail(TEXT("expected paused panel before F4"));
        walk.Keys={EKeys::F4,EKeys::F4,EKeys::F2};
        walk.Phase=Phase::Resume;
        break;
    case Phase::Resume:
        if(Panel || Editing || owner.Rate) return fail(TEXT("expected paused camp after F2"));
        walk.Keys.Add(EKeys::One);
        walk.Phase=Phase::Walk;
        break;
    case Phase::Load:
        walk.Keys.Add(EKeys::F9);
        walk.Phase=Phase::Restore;
        break;
    case Phase::Restore:
        if(owner.LoadRequest>=0 || SeenRestore!=owner.Restores) return true;
        if(owner.Restores!=1 || !expected() || walk.Checkpoint.empty() || s.snapshot()!=walk.Checkpoint) return fail(TEXT("restore mismatch"));
        UE_LOG(LogTemp,Display,TEXT("OpeningWalk checkpoint MATCH step=8"));
        walk.Repeated=true;
        walk.Steps=8;
        walk.Observe(s.people[actor]);
        walk.Length=walk.SavedLength;
        walk.Phase=Phase::Select;
        walk.Wait=40;
        break;
    case Phase::Done: return false;
    }
    return true;
}

// Observe the actual controller projection after Grove sync and follow validation.
void AStormView::OpeningWalkCamera(){
    auto& owner=Camp();
    auto& walk=owner.Opening.GetValue();
    const bool paired=walk.Reload && walk.Steps==8 && !walk.Picture.IsEmpty() && !walk.Pending &&
        (walk.Phase==FOpeningWalk::EPhase::Save || walk.Phase==FOpeningWalk::EPhase::Walk);
    if(!paired && !walk.Pending && walk.Phase!=FOpeningWalk::EPhase::Walk) return;
    const int actor=walk.Founder-1;
    if(!Grove || !Following || !Inspect || Current()!=Picking::Target{Subject::Resident,actor}){
        walk.Failure=TEXT("lost followed resident");
        return;
    }
    auto& s=owner.Sim;
    auto* pc=GetOwningPlayerController();
    FVector2D resident;
    if(!pc->ProjectWorldLocationToScreen(Grove->Character(actor),resident) ||
       resident.X<Canvas->SizeX*.15 || resident.X>Canvas->SizeX*.85 ||
       resident.Y<0 || resident.Y>=Canvas->SizeY){
        walk.Failure=TEXT("resident outside camera");
        return;
    }
    if(paired){
        if(walk.PairedViews!=int(walk.Repeated) || owner.Rate || s.snapshot()!=walk.Checkpoint || !Eye || !pc->PlayerCameraManager ||
           pc->GetViewTarget()!=Eye || !GetWorld()->GetGameViewport()){
            walk.Failure=TEXT("unmatched lighting checkpoint or view target");
            return;
        }
        const auto* stage=walk.Repeated?TEXT("restored"):TEXT("before-save");
        ++walk.PairedViews;
        const auto& view=pc->PlayerCameraManager->GetCameraCacheView();
        const auto& post=view.PostProcessSettings;
        UE_LOG(LogTemp,Display,TEXT("OpeningLight %s image=%s step=%d time=%d weather=%d start=%d end=%d intensity=%g resident=%s pixel=%.4f,%.4f eye=%s rotation=%s fov=%g zoom=%g"),
            stage,*walk.Picture,walk.Steps,s.time,int(s.weather),s.start,s.end,s.intensity,*Grove->Character(actor).ToString(),
            resident.X,resident.Y,*view.Location.ToString(),*view.Rotation.ToString(),view.FOV,Zoom);
        OpeningViewport(walk,*GetWorld()->GetGameViewport(),stage);
        FString display=FString::Printf(TEXT("size=%dx%d fidelity=%d custom=%d range=%d effects=%d"),
            Canvas->SizeX,Canvas->SizeY,Fidelity,int(CustomGraphics),RenderPreset,EnvironmentEffects);
        Graphics.Each([&](const TCHAR* key,int value,int){display+=FString::Printf(TEXT(" %s=%d"),key,value);});
        UE_LOG(LogTemp,Display,TEXT("OpeningLight %s display %s"),stage,*display);
        UE_LOG(LogTemp,Display,TEXT("OpeningLight %s camera weight=%g exposure=%d override=%d physical=%d override=%d bias=%g override=%d gi=%d reflections=%d AO=%g bloom=%g"),
            stage,view.PostProcessBlendWeight,int(post.AutoExposureMethod),int(post.bOverride_AutoExposureMethod),
            int(post.AutoExposureApplyPhysicalCameraExposure),int(post.bOverride_AutoExposureApplyPhysicalCameraExposure),
            post.AutoExposureBias,int(post.bOverride_AutoExposureBias),int(post.DynamicGlobalIlluminationMethod),
            int(post.ReflectionMethod),post.AmbientOcclusionIntensity,post.BloomIntensity);
        const FIntPoint pixel(FMath::RoundToInt(resident.X),FMath::RoundToInt(resident.Y));
        if(!walk.Repeated){
            walk.SavedEye=view.Location;
            walk.SavedRotation=view.Rotation;
            walk.SavedFov=view.FOV;
            walk.SavedPixel=pixel;
        } else {
            UE_LOG(LogTemp,Display,TEXT("OpeningLight pair pixelMatch=%d eyeDeltaCm=%.8f rotationDelta=%s fovDelta=%g"),
                int(walk.SavedPixel==pixel),FVector::Distance(walk.SavedEye,view.Location),
                *(walk.SavedRotation-view.Rotation).ToString(),view.FOV-walk.SavedFov);
        }
    }
    if(!walk.Pending) return;
    ++walk.Views;
    walk.Pending=false;
    for(int node=0;node<2;node++){
        Clearing::Point site;
        FVector2D pixel=FVector2D::ZeroVector;
        if(!Grove->Locate(s,{Subject::Supply,node},site) || site.distance(s.resources[node])>.01){
            walk.Failure=TEXT("missing supply location");
            return;
        }
        const bool projected=pc->ProjectWorldLocationToScreen(Grove->Ground(site),pixel);
        const bool visible=projected && pixel.X>=0 && pixel.X<Canvas->SizeX && pixel.Y>=0 && pixel.Y<Canvas->SizeY;
        UE_LOG(LogTemp,Display,TEXT("OpeningWalk view step=%d actor=%.1f,%.1f source=%d xy=%.4f,%.4f screen=%.1f,%.1f visible=%d"),
            walk.Steps,resident.X,resident.Y,node,site.x,site.y,pixel.X,pixel.Y,int(visible));
        if((walk.Event&(1<<node)) && !visible) walk.Failure=TEXT("source outside arrival view");
    }
}
