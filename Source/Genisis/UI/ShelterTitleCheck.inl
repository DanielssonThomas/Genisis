// Offline acceptance run. Keep both disk generations outside the player's worlds.
void AStormView::ShelterTitleCheck(){
    using namespace Clearing;
    auto& owner=Camp();
    auto& s=owner.Sim;
    const int frame=++CheckFrame;
    auto expectTitle=[&](bool ok,const TCHAR* stage){
        if(!ok){
            DesktopPassed=false;
            UE_LOG(LogTemp,Error,TEXT("Shelter title frame %d failed: %s"),frame,stage);
        }
        return ok;
    };
    auto finish=[&](){
        expectTitle(owner.Minds.ForcedOffline && owner.Minds.Calls==0,TEXT("offline rules"));
        UE_LOG(LogTemp,Display,TEXT("Shelter title gate: %s provider calls=%d"),
            DesktopPassed?TEXT("PASS"):TEXT("FAIL"),owner.Minds.Calls);
        UKismetSystemLibrary::QuitGame(this,GetOwningPlayerController(),EQuitPreference::Quit,false);
    };
    if(!DesktopPassed || frame>=119){
        finish();
        return;
    }
    // Use the ordinary menu and inbox. Skip only the post-reply idle animation
    // between scripted choices so that the original proposal clock stays fixed.
    auto agree=[&](int from,int to,const char* action){
        s.controlled.fill(true);
        s.people[from].job={};
        s.people[to].job={};
        if(!expectTitle(s.commit(from,{action,to+1},s.options(from)),TEXT("offer menu")) ||
           !expectTitle(s.inbox[to].sender==from && s.inbox[to].choice.action==action,TEXT("recipient inbox")) ||
           !expectTitle(s.commit(to,{"accept",from+1},s.options(to)),TEXT("accept menu"))) return false;
        UE_LOG(LogTemp,Display,TEXT("Shelter title %d -> %d %s accepted at %d"),from+1,to+1,UTF8_TO_TCHAR(action),s.time);
        return true;
    };
    auto checkpoint=[&](int index){
        Slots slots{FPaths::ProjectSavedDir()/TEXT("Validation/ShelterTitle"),false};
        auto raw=s.snapshot();
        std::string packed;
        auto loaded=MakeShared<Storm>();
        if(!expectTitle(slots.publish(index,raw) && slots.newest()==index && slots.unpack(index,packed) &&
                    packed==raw && loaded->restore(packed) && loaded->snapshot()==raw,TEXT("disk round trip"))) return false;
        s=std::move(*loaded);
        s.controlled.fill(true);
        UE_LOG(LogTemp,Display,TEXT("Shelter title restored %s t=%d crc=%08x"),
            *slots.path(index),s.time,FCrc::MemCrc32(raw.data(),int32(raw.size())));
        return true;
    };
    if(frame==1){
        owner.Setup=false;
        owner.Rate=0;
        if(!expectTitle(owner.Minds.ForcedOffline && Construction::fullHousehold(s),TEXT("offline furnished hut"))) return;
        s.people[0].task=Think;
        if(!expectTitle(s.people[1].bed==0,TEXT("opening bed"))) return;
        // Reopen the fixture bed so both sides choose the invitation through the menu.
        s.leaveBed(1);
        if(!agree(0,1,"invite")) return;
        s.people[1].job={};
        if(!expectTitle(s.guestPlace(1)==0 && s.siteRights(0,1)==(Storm::Occupy|Storm::Pass|Storm::UseSite) &&
                !s.canOffer(1,2,"grant-alteration") && !s.grantSite(0,1,{2},Storm::Alter),
                TEXT("guest without title or alteration"))) return;
        s.hold=0;
        Recreate();
        Focus=s.people[0].site;
        Inspect=true;
        Selected=0;
        Page=6;
        InspectorSlide=1;
    }
    if(frame==25){
        // The guest may delegate extraction only within the original term.
        TitleGrantEnd=s.time+60;
        const int limit=TitleGrantEnd;
        if(!expectTitle(s.grantSite(0,0,{1},Storm::Extract,limit) &&
                    !s.grantSite(0,1,{3},Storm::Extract,limit+1) &&
                    !s.grantSite(0,1,{3},Storm::Extract) &&
                    s.grantSite(0,1,{3},Storm::Extract,limit),TEXT("bounded extraction"))) return;
        if(!agree(0,1,"grant-alteration")) return;
        if(!expectTitle(s.permits(0,1,Storm::Alter) && !s.holdsTitle(0,1) &&
                        !s.permits(0,1,Storm::Transfer),TEXT("alteration without transfer"))) return;
        if(!agree(0,1,"share-title")) return;
        // Meet one signing party at a time so the bounded menu can show the
        // proposal even when stock and teaching offers precede site business.
        const auto door=s.people[0].pos;
        s.people[2].pos={door.x+2,door.y};
        s.people[1].pos={door.x+4,door.y};
        s.people[3].pos={door.x+4,door.y+1};
        if(!agree(0,2,"transfer-title") || !checkpoint(0)) return;
        auto it=s.titles.find(0);
        if(!expectTitle(it!=s.titles.end(),TEXT("shared record"))) return;
        const auto& title=it->second;
        expectTitle(title.holders==std::vector<int>{0,1} && title.approvals==std::vector<int>{0} &&
                title.replace && title.candidate==2 && title.expires==s.time+Storm::offerWindow &&
                s.pendingTitle(title) && !s.holdsTitle(0,2) && s.guestPlace(1)==0 &&
                s.siteRights(0,3)==Storm::Extract,TEXT("one approval after reload"));
    }
    if(frame==45){
        const auto it=s.titles.find(0);
        if(!expectTitle(it!=s.titles.end(),TEXT("proposal record"))) return;
        // Jump the paused clock across the deadline without running unrelated jobs.
        s.time=it->second.expires+1;
        expectTitle(!s.pendingTitle(it->second) && s.holdsTitle(0,0) && s.holdsTitle(0,1) &&
                !s.holdsTitle(0,2),TEXT("expired proposal"));
    }
    if(frame==65){
        if(!agree(0,2,"transfer-title")) return;
        if(!expectTitle(s.holdsTitle(0,0) && s.holdsTitle(0,1) && !s.holdsTitle(0,2),TEXT("fresh joint title"))) return;
        if(!expectTitle(s.titles.contains(0) && s.titles.at(0).approvals==std::vector<int>{0},
                        TEXT("renewal starts with a single signature"))) return;
        if(!agree(1,2,"transfer-title-1") || !checkpoint(1)) return;
        s.people[0].job={};
        s.people[1].pos=s.people[0].pos;
        expectTitle(s.holdsTitle(0,2) && !s.holdsTitle(0,0) && !s.holdsTitle(0,1) &&
                !s.canAlterProject(0) && s.nearby(0,1) && !s.canOffer(0,1,"share-title") &&
                s.guestPlace(1)==0 && s.siteRights(0,1)==(Storm::Occupy|Storm::Pass|Storm::UseSite|Storm::Alter|Storm::Extract) &&
                s.siteRights(0,3)==Storm::Extract,TEXT("unanimous transfer and unrelated grants"));
    }
    if(frame==85){
        s.time=TitleGrantEnd;
        expectTitle(!s.siteRights(0,3) && s.siteRights(0,1)==(Storm::Occupy|Storm::Pass|Storm::UseSite|Storm::Alter) &&
                !s.grantSite(0,1,{3},Storm::Extract,s.time+1) && !s.siteRights(0,0),
                TEXT("delegation ended and no former authority"));
    }
    // Stress the transferred holder only after the original snapshots and disk checks.
    if(frame==105) s.people[2].name="Alexandrianna Maximiliana";
    if(frame==110){
        expectTitle(TitlePanelFrame==109,TEXT("Home panel drawn with long holder name"));
        FScreenshotRequest::RequestScreenshot(TEXT("ShelterTitle110.png"),false,false);
    }
    if(frame==112){
        if(!expectTitle(Construction::territoryOpening(s),TEXT("occupied regional site"))) return;
        auto [east,north]=Storm::claimCell(s.people[0].site);
        auto state=[&](){return s.regionClaim(east,north);};
        if(!expectTitle(!s.commit(0,{"recognize-claim",3},s.options(0)) &&
                        Construction::workTin(s) && Construction::workTin(s) &&
                        state().status()=="Disputed" &&
                        s.commit(0,{"recognize-claim",3},s.options(0)),TEXT("evidence before recognition"))) return;
        if(!agree(0,2,"grant-extraction") || !checkpoint(0)) return;
        expectTitle(state().status()=="Shared" && state().recognized.contains(1),TEXT("shared region restored"));
        Inspect=false;
        SurveyLayer=Storm::GroundLayer::Territory;
        Focus=s.people[0].site;
        Recreate();
    }
    if(frame==114){
        UE_LOG(LogTemp,Display,TEXT("Territory shared and recognized after disk reload"));
        FScreenshotRequest::RequestScreenshot(TEXT("Territory114.png"),false,false);
    }
    if(frame==116){
        if(!expectTitle(Construction::territoryOpening(s),TEXT("local testimony setup"))) return;
        auto& holder=s.people[0];
        auto& guest=s.people[1];
        auto& worker=s.people[2];
        holder.pos=guest.pos=s.people[3].pos={-190,-190};
        if(!expectTitle(s.grantSite(0,0,{2},Storm::Pass) && Construction::workTin(s) &&
                        worker.tin==1 && s.incidents.empty(),TEXT("unseen physical work"))) return;
        guest.pos=worker.pos;
        if(!expectTitle(Construction::workTin(s) && worker.tin==2 && s.incidents.size()==1,
                        TEXT("witnessed extraction despite passage"))) return;
        holder.pos=worker.pos;
        if(!expectTitle(!s.commit(0,{"challenge-use",3},s.options(0)) &&
                        s.commit(1,{"report-use",1},s.options(1)) &&
                        s.commit(0,{"challenge-use",3},s.options(0)),TEXT("local report before challenge"))) return;
        holder.job=guest.job={};
        worker.sticks=2;
        worker.packWood.add(Oak,2);
        const int before=holder.sticks;
        if(!checkpoint(1)) return;
        if(!expectTitle(s.commit(2,{"make-amends",1},s.options(2)),TEXT("one stick delivered"))) return;
        s.people[2].job={};
        if(!checkpoint(0)) return;
        expectTitle(!s.commit(2,{"make-amends",1},s.options(2)) && s.people[2].sticks==1 &&
                    s.people[0].sticks==before+1 && s.incidents.empty(),TEXT("settled once after two restores"));
        UE_LOG(LogTemp,Display,TEXT("Territory testimony and one payment after two disk restores"));
    }
    if(frame==117){
        if(!expectTitle(Plans::splitOpening(s),TEXT("offline village survey and voluntary split"))) return;
        const auto start=s.people[2].pos;
        const auto name=s.villageName(2);
        const auto home=s.household(2)->id;
        const auto population=s.population();
        if(!checkpoint(1)) return;
        s.controlled.fill(false);
        for(int tick=0;tick<120;++tick) s.step();
        if(!expectTitle(s.people[2].pos.distance(start)>3 && s.people[2].work>0 &&
            s.people[2].wood>0 && s.people[0].bed<0 && !s.people[0].consent &&
            s.household(2) && s.household(2)->id==home && s.population()==population &&
            s.villageName(2)==name && s.campCount()==1 && s.separateHome(2),
            TEXT("separate lot and physical construction after reload")) || !checkpoint(0)) return;
        UE_LOG(LogTemp,Display,TEXT("Satellite offline split after two disk restores: population=%d work=%d wood=%d"),
            s.population(),s.people[2].work,s.people[2].wood);
    }
    if(frame%20==0 && frame<=100){
        expectTitle(TitlePanelFrame==frame-1,TEXT("Home panel drawn"));
        UE_LOG(LogTemp,Display,TEXT("Shelter title frame=%d t=%d rights=%d,%d,%d,%d guest=%d"),
            frame,s.time,s.siteRights(0,0),s.siteRights(0,1),s.siteRights(0,2),s.siteRights(0,3),s.guestPlace(1));
        FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("ShelterTitle%d.png"),frame),false,false);
    }
}
