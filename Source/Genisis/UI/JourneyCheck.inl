// Included inside CampPartitionCheck so the check shares its offline guard,
// isolated disk slot, screenshot handling and frame clock.
if(frame==0){
    auto opening=MakeUnique<Storm>(CampUI::JourneyReview::seed,false,roster,Forest,false,Storm::CampTerrain);
    opening->settle(camps);
    CampUI::JourneyReview review;
    if(!review.observe(*opening,Storm::StandChecks::Exhaustive)){finish(false,TEXT("no independent journeys"));return;}
    JourneyActor=review.traveller;
    JourneyLocal=review.local;
    JourneyControl=MakeShared<Storm>(MoveTemp(*opening));
    world=Storm(CampUI::JourneyReview::seed,false,roster,Forest,false,Storm::CampTerrain);
    world.settle(camps);
    const int departure=JourneyControl->people[JourneyActor].journey.started;
    for(int tick=0;tick<1200 && world.people[JourneyActor].journey.started!=departure;++tick) world.step();
    if(world.people[JourneyActor].journey.started!=departure || world.people[JourneyActor].load){
        finish(false,TEXT("outbound identity"));
        return;
    }
    state.Setup=false;
    createGrove();
    Selected=JourneyActor;
    Inspect=Following=ManualCamera=true;
    Inspected=Subject::Resident;
    InspectorSlide=BodySlide=1;
    Page=0;
}
if(frame==2){
    if(!captured(TEXT("Outbound"))){finish(false,TEXT("outbound capture"));return;}
    while(world.time<JourneyControl->time) world.step();
    if(world.snapshot()!=JourneyControl->snapshot()){finish(false,TEXT("departure replay"));return;}
}
if(frame==4 || frame==6){
    if(!captured(frame==4?TEXT("Returning"):TEXT("Local"))){finish(false,TEXT("follow capture"));return;}
    const int next=frame==4?JourneyLocal:JourneyActor;
    for(int count=0;count<roster && Selected!=next;++count)
        Selected=CampUI::cycleResident(world,Selected,1);
}
if(frame==6){
    VillageFiles::identify(world);
    // Keep the exhaustive control running uninterrupted across the disk save.
    JourneyControl->profileId=world.profileId;
    if(world.snapshot()!=JourneyControl->snapshot() || int(world.surveys.size())!=world.size()){
        finish(false,TEXT("regional control mismatch"));
        return;
    }
    const FString profile=UTF8_TO_TCHAR(world.profileId.c_str());
    auto restored=MakeUnique<Storm>();
    if(VillageFiles::save(world)!=TEXT("Camp saved") ||
       VillageFiles::load(*restored,false,profile)!=TEXT("Camp restored") ||
       !restored->surveys.empty() || restored->snapshot()!=world.snapshot()){
        finish(false,TEXT("journey disk restore"));
        return;
    }
    world=MoveTemp(*restored);
}
if(frame==8){
    if(!captured(TEXT("Reloaded"))){finish(false,TEXT("reload capture"));return;}
    const int load=world.people[Selected].load;
    for(int tick=0;tick<300 && world.people[Selected].journey.finished<0;++tick){
        world.step();
        JourneyControl->step({},Storm::StandChecks::Exhaustive);
    }
    const auto& receipt=world.people[Selected].journey;
    if(!load || receipt.delivered!=load || world.snapshot()!=JourneyControl->snapshot()){
        finish(false,TEXT("delivery mismatch"));
        return;
    }
    UE_LOG(LogTemp,Display,TEXT("Journey actor=%d camp=%d local=%d camp=%d started=%d finished=%d delivered=%d"),
        Selected+1,world.campOf(Selected)+1,JourneyLocal+1,world.campOf(JourneyLocal)+1,
        receipt.started,receipt.finished,receipt.delivered);
}
if(frame==10){
    if(study && !FFileHelper::SaveStringToFile(JourneyFrames,*(folder/TEXT("Follow.csv")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM)){
        finish(false,TEXT("follow report write"));return;
    }
    finish(captured(TEXT("Delivered")) && !world.modelDecisions,TEXT("offline journey follow and delivery"));
    return;
}
const int expected=(frame==4 || frame==5)?JourneyLocal:JourneyActor;
if(Selected!=expected || world.people[Selected].id!=expected+1 || !Following){
    finish(false,TEXT("follow identity"));
    return;
}
const auto& subject=world.people[Selected];
const FVector target=Grove->Ground(subject.pos);
Grove->Sync(world,UIDelta,target,0);
FollowSubject(.15);
const FVector shown=Grove->Character(Selected);
if(Focus.distance({shown.Y*.01,-shown.X*.01})>.01){finish(false,TEXT("camera follow"));return;}
const FRotator view(-40,study?30.*sin(2*PI*sample/600.):0.,0);
Eye->SetActorLocationAndRotation(target-view.Vector()*2100,view);
const double sightStart=FPlatformTime::Seconds();
Grove->ClearSight(Eye->GetActorLocation(),target,true);
if(study){
    const double now=FPlatformTime::Seconds();
    if(!frame) JourneyFrames=TEXT("leg,sample,person,time,frame_ms,sight_ms,gpu_ms,primitives\n");
    if(sample>120) JourneyFrames.Appendf(TEXT("%d,%d,%d,%d,%.5f,%.5f,%.5f,%d\n"),
        frame/2,sample,Selected+1,world.time,(now-LastFrame)*1000,(now-sightStart)*1000,
        FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles()),GNumPrimitivesDrawnRHI[0]);
    LastFrame=now;
    if(sample==300 && !Grove->CheckJourney(world)){finish(false,TEXT("journey scene mismatch"));return;}
}
Interface();
if(LastPerson!=Selected || LastPage!=0 || JourneyPanelFrame!=CheckFrame){
    finish(false,TEXT("missing visible journey details"));
    return;
}
if(sample!=span-1) return;
if(frame==1) capture(TEXT("Outbound"));
if(frame==3) capture(TEXT("Returning"));
if(frame==5) capture(TEXT("Local"));
if(frame==7) capture(TEXT("Reloaded"));
if(frame==9) capture(TEXT("Delivered"));
