// Editor-only, invoked inside the offline family comparison. No player saves.
FString study;
if(FParse::Value(args,TEXT("FamilyStudy="),study)){
    const int frame=f-121;
    const bool cohort=study==TEXT("Cohort"), order=study==TEXT("Order");
    const bool boundaries=study==TEXT("Boundaries"), loss=study==TEXT("Loss");
    const bool injury=study==TEXT("Injury"), handling=study==TEXT("Handling");
    const bool automatic=study==TEXT("Automatic");
    const bool transitions=study==TEXT("Transitions");
    const int duration=transitions?2*96:cohort?4*96:order?3*96:boundaries?4*96:360;
    const int stage=Storm::gestationStageSeconds;
    auto fail=[&](const TCHAR* reason){
        UE_LOG(LogTemp,Error,TEXT("Family %s failed %s frame=%d t=%d"),*study,reason,frame,s.time);
        quit();
    };
    auto rebuild=[&](){
        // Recreate resets camera defaults. Keep the same follow view on the
        // reload frame itself as well as the surrounding frames.
        const auto center=Focus;
        const auto magnification=Zoom;
        Recreate();
        Focus=center;
        Zoom=magnification;
        HiddenUI=true;
    };
    auto reload=[&](){
        Slots slots{path/TEXT("Checkpoints")};
        auto raw=s.snapshot();
        std::string read;
        if(!slots.publish(slots.next(),raw) || !slots.unpack(slots.newest(),read) ||
           raw!=read || !s.restore(read) || s.controlledBirths || s.snapshot()!=raw) return false;
        UE_LOG(LogTemp,Display,TEXT("Family disk %s frame=%d t=%d CRC=%08x"),*study,frame,s.time,
            FCrc::MemCrc32(read.data(),int32(read.size())));
        rebuild();
        return true;
    };
    auto opening=[&](){
        if(!Households::familyOpening(s)) return false;
        if(!automatic && !injury && !loss && !s.tryFamily(0,2,true,true,0,0)) return false;
        s.explored.set();
        s.start=605; s.end=699;
        s.controlled.fill(true);
        s.people[0].style=1;
        s.people[2].style=0;
        for(int i=0;i<s.size();++i){
            auto& resident=s.people[i];
            resident.pos=s.tickStart[i]={i==0?4.:i==2?5.35:14.+i,0.};
            resident.task=Think;
            resident.tired=.1;
            s.facing[i]=1.57;
        }
        if(loss){
            if(s.admitDependent(0,2)!=4) return false;
            for(int i=0;i<4;i++) s.people[i].consent=i==0;
            s.people[4].pos={4.65,.3};
            s.step();
            if(s.support(4).caregiver!=1) return false;
        }
        s.facing[2]=PI;
        if(handling){
            s.time+=2*stage+2*720;
            s.reviewFamilies();
        }
        return true;
    };
    auto due=[&](){
        s.controlledBirths=true;
        s.step();
        s.controlledBirths=false;
        return s.size()==5 && !s.reservations() && s.people[0].gestation.delivered==5;
    };
    if(f==1){
        if(!opening()){fail(TEXT("opening"));return;}
        rebuild();
    }
    Focus={4.5,0.}; Zoom=46; Tilt=35; Angle=12;
    if(frame<0) return;
    if(frame>=duration){
        UE_LOG(LogTemp,Display,TEXT("Family %s end offline=%d generated=%d"),*study,owner.Minds.Calls,int(generated));
        quit();return;
    }
    const int sample=frame/96, at=frame%96;
    if(transitions){
        // Cross each mesh handoff in place. Keep the wardrobe, pose and
        // lighting fixed so that a one-frame bind pose is easy to spot.
        if(!at){
            if(!opening()){fail(TEXT("handoff opening"));return;}
            s.time+=3*stage-1;
            s.reviewFamilies();
            if(!due()){fail(TEXT("handoff birth"));return;}
            s.time+=sample?18*Storm::yearSeconds-1:stage-1;
            s.reviewFamilies();
            s.people[0].pos={4.,0.};
            s.people[4].pos={5.3,0.};
            s.people[4].task=s.people[0].task=Think;
            s.people[2].pos={14.,0.};
            s.facing[4]=1.57;
            s.fireside=!generated;
            rebuild();
        }
        if(at>=42 && at<=80) StoryRate=0;
        if(at==48){
            ++s.time;
            s.reviewFamilies();
            if((sample && !s.adult(4)) || (!sample && s.familyStage(0))){fail(TEXT("mesh handoff"));return;}
        }
        Angle=generated?-155:11;
        if(sample && Grove && at>=46){
            const auto toward=(Grove->Character(0)-Grove->Character(4)).Rotation().Yaw;
            const double yaw=Grove->ReviewHeading(4);
            const double turned=FMath::Abs(FMath::FindDeltaAngleDegrees(toward,yaw));
            const double remaining=FMath::Abs(FMath::FindDeltaAngleDegrees(yaw,90+s.facing[4]*180/PI));
            UE_LOG(LogTemp,Display,TEXT("Family handoff at=%d yaw=%.3f turned=%.3f remaining=%.3f"),
                at,yaw,turned,remaining);
            if(at<=81 && turned>.2){fail(TEXT("paused turn"));return;}
            if(!generated && ((at==82 && (turned<=0 || turned>24)) || (at==95 && remaining>2))){
                fail(TEXT("resumed turn"));return;
            }
        }
        if(at==46 || at==48 || at==50 || at==80 || at==83 || at==86 || at==95)
            shot(FString::Printf(TEXT("%s_%02d"),sample?TEXT("Adult"):TEXT("Recovered"),at));
        return;
    }
    if(order || cohort){
        if(!at){
            if(!opening()){fail(TEXT("matched opening"));return;}
            if(cohort){
                s.time+=3*stage-1;
                s.reviewFamilies();
                if(!due()){fail(TEXT("birth"));return;}
                const int years[]={0,6,13,18};
                s.time+=Storm::yearSeconds*years[sample];
                s.people[0].pos={4.83,0.};
                s.people[4].pos={3.82,0.};
                s.people[4].task=Think;
                s.facing[4]=1.57;
                s.people[2].pos={13.,0.};
            }else{
                s.time+=stage*sample+720;
                s.people[2].pos={13.,0.};
            }
            s.reviewFamilies();
            s.fireside=!generated;
            rebuild();
        }
        if(at==48){
            ++s.time;
            for(int i:{0,4}) if(i<s.size()){
                s.people[i].task=Walk;
                if(cohort) s.navigate(s.people[i],{s.people[i].pos.x,1.},1.);
                else s.people[i].pos.y+=1.;
            }
        }
        Angle=generated?(order?-78:-155):(order?68:22);
        Focus={order?4.:4.32,at<48?0.:.45};
        if(cohort && !sample && at>=49 && at<=76 && (at-49)%3==0)
            shot(FString::Printf(TEXT("Scoot_%02d"),at));
        if(at==42 || at==65)
            shot(FString::Printf(TEXT("%02d_%s"),sample,at==42?TEXT("Idle"):TEXT("Walk")));
        return;
    }
    if(boundaries){
        StoryRate=0;
        if(!at){
            s.time=s.people[0].gestation.at+stage*(sample+1)-1;
            s.reviewFamilies();
        }
        if(at==24){
            if(sample==2){
                if(!due()){fail(TEXT("birth"));return;}
            }else {++s.time;s.reviewFamilies();}
        }
        if(at==48 && sample==1){
            auto& attempt=s.people[0].gestation;
            const int helper=attempt.helper;
            s.people[2].consent=false;
            s.people[0].project.condition=.1;
            s.reviewFamilies();
            if(attempt.shelter || !helper || attempt.helper==helper){fail(TEXT("support change"));return;}
        }
        if(at==72 && !reload()){fail(TEXT("disk"));return;}
        const int expected=at<24?sample+1:(sample+2)%5;
        if(s.familyStage(0)!=expected){fail(TEXT("stage"));return;}
        Angle=62; Focus={4.,0.};
        if(at%24==21){
            if(Grove && (sample==3 || (sample==2 && at>24))){
                const auto toward=(Grove->Character(4)-Grove->Character(0)).Rotation().Yaw;
                const double error=FMath::Abs(FMath::FindDeltaAngleDegrees(toward,Grove->ReviewHeading(0)));
                const bool visit=Motion::appearance(s,0).patient==4;
                UE_LOG(LogTemp,Display,TEXT("Family visit stage=%d at=%d visit=%d tending=%d error=%.3f"),
                    sample,at,int(visit),int(Grove->ReviewTending(0)),error);
                if(Grove->ReviewHandBlend(0))
                    UE_LOG(LogTemp,Error,TEXT("Family paused visit holds prior arms stage=%d at=%d"),sample,at);
                // The scene is destroyed on reload. Retain the two local
                // wrist points only between these paired editor samples.
                static FVector wrists[2];
                if(at==69 || at==93) for(int hand=0;hand<2;++hand){
                    const FVector current=Grove->ReviewHand(0,hand!=0);
                    if(at==69) wrists[hand]=current;
                    else{
                        const double shift=FVector::Distance(wrists[hand],current);
                        UE_LOG(LogTemp,Display,TEXT("Family restored wrist stage=%d hand=%d shift=%.3f"),sample,hand,shift);
                        if(shift>.1) UE_LOG(LogTemp,Error,TEXT("Family paused wrist changed on disk restore"));
                    }
                }
                if(visit!=Grove->ReviewTending(0) || (visit && error>.2)){
                    fail(TEXT("visit pose"));return;
                }
            }
            const TCHAR* labels[]={TEXT("Before"),TEXT("After"),TEXT("Paused"),TEXT("Reload")};
            shot(FString::Printf(TEXT("%02d_%s"),sample,labels[at/24]));
        }
        return;
    }
    if(automatic){
        if(!frame) s.injureParticipant(0);
        if(frame==60 || frame==180 || frame==240){
            s.controlled.fill(true);
            s.controlled[2]=frame==180;
            s.step();
        }
        if(frame==120 && !reload()){fail(TEXT("automatic restore"));return;}
        const bool helping=(frame>=60 && frame<120) || frame>=240;
        const int care=frame<60?0:frame<240?1:2;
        const int target=Motion::appearance(s,2).patient;
        if(target!=(helping?0:-1) || s.people[0].careSeconds!=care || s.people[2].helped>=0){
            fail(TEXT("automatic treatment"));return;
        }
        if(frame%60==0)
            UE_LOG(LogTemp,Display,TEXT("Family automatic frame=%d care=%d target=%d task=%d"),
                frame,care,target,int(s.people[2].task));
    }else if(loss){
        if(frame==60){
            s.facing[2]=PI;
            s.facing[4]=PI;
            s.die(0,Person::Starvation);
            if(!s.grieving(4) || s.people[4].carer || !s.grieving(2)){fail(TEXT("loss"));return;}
        }
        if(frame==120 || frame==240){
            if(!reload() || !s.grieving(4) || !s.grieving(2) || s.member(0)){fail(TEXT("loss reload"));return;}
        }
        if(frame==180){
            s.controlled.fill(true);
            s.people[2].consent=true;
            s.people[2].task=Think;
            s.step();
        }
        if(frame>=180 && s.support(4).caregiver!=3){fail(TEXT("care handoff"));return;}
        if(frame%60==0)
            UE_LOG(LogTemp,Display,TEXT("Family loss frame=%d grief=%d child=%d care=%d"),frame,
                int(s.grieving(2)),int(s.grieving(4)),s.support(4).caregiver);
    }else if(injury){
        if(frame==30) s.people[0].tired=.92;
        if(frame==60){
            s.injureParticipant(0);
            s.injureParticipant(0);
        }
        if(frame==120){
            // The offline council resets control each frame. Issue this one
            // command with the fixture's manual input mask in force.
            const bool before=s.mayOfferCare(2,0);
            const int controlled=s.controlled[2];
            s.controlled.fill(true);
            UE_LOG(LogTemp,Display,TEXT("Family offer controlled=%d allowed=%d restored=%d"),
                controlled,int(before),int(s.mayOfferCare(2,0)));
            if(!s.commit(2,{"first-aid",1},s.options(2))){fail(TEXT("first aid"));return;}
            s.step();
            if(!s.people[0].dressed){fail(TEXT("dressing"));return;}
        }
        if(frame==150 && !reload()){fail(TEXT("aid reload"));return;}
        if(frame>=120 && frame<180 && Motion::appearance(s,2).patient!=0){fail(TEXT("treatment"));return;}
        if(frame==180){
            s.controlled.fill(true);
            for(int j=0;j<20 && s.people[0].collapse;j++) s.step();
            if(s.people[0].collapse || !s.people[0].injury || s.people[0].dressed){fail(TEXT("convalescence"));return;}
        }
        if(frame==210 || frame==240){
            ++s.time;
            s.people[0].task=Walk;
            s.people[0].pos.y+=1.;
        }
        if(frame==270){
            for(int j=0;j<16;j++){s.people[0].task=Rest;s.step();}
            if(s.people[0].injury || !reload()){fail(TEXT("recovery"));return;}
        }
        if(frame==300 || frame==330){
            ++s.time;
            s.people[0].task=Walk;
            s.people[0].pos.y-=1.;
        }
        if(frame%30==0)
            UE_LOG(LogTemp,Display,TEXT("Family injury frame=%d wound=%d bandage=%d injury=%d collapse=%d"),frame,
                s.wound[0],int(s.people[0].dressed),s.people[0].injury,s.people[0].collapse);
    }else if(handling){
        auto& p=s.people[0];
        if(!frame) s.people[2].pos={12.,0.};
        if(frame%30==0){
            ++s.time;
            if(frame<90) s.facing[0]=1.57+frame*.032;
            else if(frame<150){p.task=Lift;p.source=0;}
            else if(frame<270){p.task=Deliver;p.load=1;if(frame>=180) p.pos.y+=1.;}
            else {p.load=0;p.task=Think;s.facing[0]=1.57;}
        }
        if(Grove) Focus={4.,-Grove->Character(0).X*.01};
        Angle=59;
    }else {fail(TEXT("unknown study"));return;}
    shot(FString::Printf(TEXT("Frame%04d"),frame));
    return;
}
