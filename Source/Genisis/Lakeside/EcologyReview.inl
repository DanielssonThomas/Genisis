// Opt-in review cameras. Only EcoTour advances an ordinary generated game.
if(FParse::Param(args,TEXT("EcoTour")) || FParse::Param(args,TEXT("EcoFox"))){
    using namespace Clearing;
    const bool fox=FParse::Param(args,TEXT("EcoFox"));
    const int frame=f-150;
    const int count=fox?540:4140;
    const double t=FMath::Max(frame,0)/24.;
    if(frame==0){
        UGameViewportClient::OnScreenshotCaptured().AddWeakLambda(this,[this,path](int32 w,int32 h,const TArray<FColor>& pixels){
            const auto bytes=MakeArrayView(reinterpret_cast<const uint8*>(pixels.GetData()),pixels.Num()*4);
            if(w!=1280 || h!=720 || !FFileHelper::SaveArrayToFile(bytes,*(path/FString::Printf(TEXT("%04d.bgra"),LakeRecorded))))
                UE_LOG(LogTemp,Error,TEXT("Invalid ecology readback"));
        });
    }
    if(fox){
        if(f==1){
            s.beasts={{{-6,-1.92},Storm::Fox}};
            s.time=360;s.start=605;s.end=699;
            s.explored.set();++s.stockRevision;
        }
        owner.Rate=0;
        const TCHAR* actions[]={TEXT("Idle"),TEXT("Walk"),TEXT("Stalk"),TEXT("Run"),TEXT("Leap"),
            TEXT("Alert"),TEXT("Threat"),TEXT("Eat"),TEXT("Drink"),TEXT("Rest"),TEXT("Rise")};
        int n=FMath::Min(10,int(t*.5));
        if(Grove) Grove->WildlifeStudy(actions[n],FMath::Min(1.,t*.5-n),90);
        Focus=s.beasts.front().pos;Zoom=139;Tilt=15;Angle=-17+24*sin(t*.4);
    }else{
        owner.Rate=frame<0?0:t<21?1:t<47?5:t<83?25:t<102?1:t<138?25:t<151?5:1;
        Focus={};Zoom=25;Tilt=35;Angle=-25+10*sin(t*.15);
        if(t<12){Zoom=44-t*1.35;Tilt=25+t*.9;}
        else if(t<38){
            double u=sin(PI*(t-12)/26);
            Zoom=28*pow(.16/28,u*u);
            Tilt=36+45*u*u;
        }else if(t<58){
            Focus={-16,5};Zoom=22;Tilt=39;Angle=109+(t-38)*1.6;
        }else if(t<83){
            Zoom=11;Tilt=54;Angle=22+(t-58)*.76;
        }else if(t<102){
            int best=-1;
            for(int i=0;i<int(s.beasts.size());++i){
                auto& animal=s.beasts[i];
                if(s.revealed(animal.pos) && animal.awayUntil<=s.time && (best<0 || animal.kind==Storm::Fox)) best=i;
                if(best==i && animal.kind==Storm::Fox) break;
            }
            if(best>=0 && Grove){
                auto a=Grove->Animal(best);
                Focus={a.Y*.01,-a.X*.01};
                Zoom=68;Tilt=29;
            }
        }else if(t<138){
            Zoom=16;Tilt=46;Angle=-32;
        }else if(t<159 && Grove){
            auto a=Grove->Character(0);
            Focus={a.Y*.01,-a.X*.01}; Zoom=54;Tilt=24;Angle=55;
        }else{Zoom=24-(t-159)*.88;Tilt=42;}
        HiddenUI=!(t>61 && t<78) && !(t>142 && t<157);
        if(frame>=0 && frame%24==0) UE_LOG(LogTemp,Display,TEXT("Tour %d time=%d rate=%d calls=%d roofs=%d wet=%.2f"),frame,s.time,owner.Rate,owner.Minds.Calls,s.roofs(),s.people[0].wet);
    }
    if(frame>=0 && frame<count){
        LakeRecorded=frame;
        FScreenshotRequest::RequestScreenshot(false);
    }
    if(frame>=count+3) quit();
    return;
}
if(FParse::Param(args,TEXT("EcoDetail"))){
    using namespace Clearing;
    if(f==1){
        s.explored.set();s.time=360;s.start=600;s.end=711;
    }
    int n=(f-1)/60;
    const TCHAR* labels[]={TEXT("Oak"),TEXT("Spruce"),TEXT("Birch"),TEXT("Willow"),TEXT("Herbs"),
        TEXT("Fungi"),TEXT("Reeds"),TEXT("Berries"),TEXT("Stone"),TEXT("Soil"),TEXT("Body"),TEXT("Rain"),TEXT("Fox"),
        TEXT("Meadow"),TEXT("Shore"),TEXT("Woodland"),TEXT("Upland")};
    if(n>=UE_ARRAY_COUNT(labels)){quit();return;}
    Focus={}; Zoom=51;Tilt=37;Angle=-30;
    Inspect=false;
    InConversation=n>=4;
    if(n<4){
        // Isolated stands in the unmodified seed 473 opening.
        constexpr int specimens[]={67,21,48,54};
        Focus=s.trees[specimens[n]].pos;
        Zoom=22; Tilt=26; Angle=70;
    }else if(n<9){
        Focus=n<6?s.productSite(n-2):s.resources[n==6?3:n==7?1:2];
        Zoom=n<6?96:58;
    }else if(n==9){
        Focus={-16,6};Zoom=26;
        HiddenUI=false;Inspect=true;Inspected=Subject::Ground;ObjectIndex=48400;ObjectPart=50600;
    }else if(n==10){
        HiddenUI=false;Inspect=true;Inspected=Subject::Resident;Selected=0;Page=1;
        Focus=s.people[0].pos;
    }else if(n==11){
        s.time=331;s.stormNow();s.time=361;Zoom=24;
    }else if(n>=13){
        const Point sites[]={{220,-280},{-260,180},{20,-185},{-215,-240}};
        Focus=sites[n-13];Zoom=11;Tilt=51;InConversation=false;
        HiddenUI=false;Inspect=true;Inspected=Subject::Ground;
        ObjectIndex=int((Focus.x+500)*100);ObjectPart=int((Focus.y+500)*100);
    }else{
        if(s.beasts.size()!=1){
            s.beasts={{{-6,-1.92},Storm::Fox}};s.time=360;s.start=600;s.end=711;++s.stockRevision;
        }
        Focus=s.beasts.front().pos;Zoom=128;Tilt=18;Angle=-133;
    }
    if(f%60==53) shot(labels[n]);
    return;
}
if(FParse::Param(args,TEXT("EcoReplay"))){
    // Identical step inputs through the normal offline replay format on every preset.
    if(f==1){
        owner.Minds.Tape.begin(*(path/TEXT("run.txt")),s);
        owner.Rate=0;
    }
    if(f>100 && f<=460){
        owner.Minds.Tape.step(s);
        s.step();
        auto bytes=s.snapshot();
        LakeSamples+=FString::Printf(TEXT("%d %08x\n"),s.time,FCrc::MemCrc32(bytes.data(),int32(bytes.size())));
    }
    if(f==461){
        if(!owner.Minds.Tape.finish(s)) UE_LOG(LogTemp,Error,TEXT("Tape failed"));
        FFileHelper::SaveStringToFile(LakeSamples,*(path/TEXT("simulation.txt")));
        UE_LOG(LogTemp,Display,TEXT("Ecology replay t=%d calls=%d"),s.time,owner.Minds.Calls);
        quit();
    }
    wide();return;
}
