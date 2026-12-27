// Offline, disposable actor studies. Nothing in normal generation reads the study flags.
// The driver changes simulation inputs outside Grove's read-only drawing guard.
int study=0;
if(FParse::Value(args,TEXT("MotionStudy="),study)){
    using namespace Clearing;
    const int frame=f-150;
    constexpr int lengths[]={0,450,1080,360,360,360,420,360,360,360,450,360,720,720,720,360,450,540,420,480};
    if(study<1 || study>=UE_ARRAY_COUNT(lengths)){quit();return;}
    if(frame==0){
        UGameViewportClient::OnScreenshotCaptured().AddWeakLambda(this,[this,path](int32 w,int32 h,const TArray<FColor>& pixels){
            const auto bytes=MakeArrayView(reinterpret_cast<const uint8*>(pixels.GetData()),pixels.Num()*4);
            if(w!=1280 || h!=720 || !FFileHelper::SaveArrayToFile(bytes,*(path/FString::Printf(TEXT("%04d.bgra"),LakeRecorded))))
                UE_LOG(LogTemp,Error,TEXT("Invalid study readback"));
        });
    }
    const int n=FMath::Max(0,frame),second=n/30;
    auto& p=s.people[0];
    Point centre=Lakeside::Meeting;
    if(study==16){
        // Generated field, camera only. Follow revealed wildlife without teleporting actors.
        owner.Rate=frame<0?0:1;
        static constexpr int kinds[]={Storm::Bear,Storm::Boar,Storm::Deer};
        int kind=kinds[FMath::Min(2,second/5)];
        for(int i=0;i<int(s.beasts.size());i++){
            const auto& animal=s.beasts[i];
            if(animal.kind!=kind || s.time<animal.awayUntil || !s.revealed(animal.pos)) continue;
            Focus=animal.pos;
            if(Grove){
                auto at=Grove->Animal(i);
                if(!at.IsZero()) Focus={at.Y*.01,-at.X*.01};
            }
            if(frame%30==0) UE_LOG(LogTemp,Display,TEXT("Field wildlife %d t=%d %hs %hs"),i,s.time,animal.species(),animal.activity.c_str());
            break;
        }
        Zoom=42;Tilt=39;Angle=12;
    }else if(study==9 || study==10){
        // Normal generated camp. Only controls change, no actor overrides.
        const int speeds[]={0,1,1,0,0,1,5,5,25,25,1,1};
        owner.Rate=study==10?(frame>=0?1:0):speeds[FMath::Min(11,second)];
        if(study==9 && frame==103){owner.Seconds=1;owner.Minds.StepRequested=true;}
        if(frame%30==0) UE_LOG(LogTemp,Display,TEXT("Control frame=%d t=%d rate=%d calls=%d"),frame,s.time,owner.Rate,owner.Minds.Calls);
        Focus={};Zoom=second<5?33:second<9?18:6;Tilt=45;Angle=-15;
        if(study==10 || (study==9 && second<9)){
            Zoom=study==10?41:second<5?41:18;Tilt=38;
            if(Grove){
                FVector at=Grove->Character(1);
                Focus={at.Y*.01,-at.X*.01};
            }
        }
    }else{
        owner.Rate=0;
        s.time=360+second;
        s.hold=s.turns=0;
        s.session=2;
        s.facing[0]=1.01;
        p.pos=centre;
        p.task=Think;p.source=-1;
        p.load=0;p.tool=false;p.job={};p.tired=0;
        Zoom=78;Tilt=16;Angle=-12;
        auto& b=s.beasts[0];
        b.awayUntil=1000;
        if(Grove) Grove->Isolate(0);
        if(study==19){
            // Control fixture for ownership changes difficult to time in real play.
            if(Grove) Grove->Isolate(-1);
            auto& partner=s.people[1];
            p.pos.x-=.55;partner.pos=centre;partner.pos.x+=.55;
            p.partner=partner.partner=-1;partner.task=Think;
            s.combatant=s.rival=-1;
            s.facing[0]=s.facing[1]=-PI/2;
            Zoom=67;Tilt=24;Angle=7;
            if(second<5){
                p.partner=1;partner.partner=0;p.task=partner.task=Carry;p.load=3;
            }else if(second<7){
                p.task=Deliver;p.load=1;
            }else if(second<13){
                p.task=Gather;p.source=0;p.tool=true;
                if(second==11){s.combatant=0;s.rival=1;}
                if(second==12)s.trees[0].stock=0;
            }else{p.task=Rest;p.tired=.95;}
            if((second>=2 && second<5) || (second>=8 && second<11)){
                s.hold=3;s.turn=second<5?2:3;
                auto& line=s.transcript.back();
                line.actor=0;line.other=1;line.audience=3;line.tone=-1;
                line.choice="disagree";line.words="No.";line.proposal=0;
            }
        }else if(study==17){
            // Same proposal from a reserved and a sociable speaker, then a short exchange.
            if(Grove) Grove->Isolate(-1);
            p.pos.x+=.77; s.people[1].pos.x=centre.x-.77;
            p.social=.15; s.people[1].social=.95;
            int k=FMath::Min(5,n/90);
            s.hold=frame<0?0:3;s.turn=k+1;
            auto& line=s.transcript.back();
            line.actor=k%2;line.other=1-line.actor;line.audience=3;
            line.proposal=k<2?2:0;
            line.choice=k<2?"tell":k==2?"join":k==3?"disagree":"say";
            line.tone=k==2?1:k==3?-1:0;
            line.words=k<2?"I'll fetch water.":k==2?"Yes.":k==3?"No.":k==4?"Really?":"Be careful.";
            Zoom=79;Tilt=14;Angle=second<6?0:16;
        }else if(study==18){
            // Loose stock, pickup, delivery, tool work, interruption, recovery.
            constexpr int source=2;
            auto& tree=s.trees[source];
            tree.pos=centre;tree.pos.y-=.53;
            if(frame==-149 || frame==60){tree.stock=frame==60?0:1;++s.stockRevision;}
            s.facing[0]=-PI/2;
            if(second<2){p.task=Gather;p.source=source;}
            else if(second<6){p.task=Deliver;p.load=1;p.pos.x+=FMath::Max(0,second-3)*.65;}
            else if(second>=7 && second<12){p.tool=true;p.task=Build;p.pos=p.site;p.wood=5;p.work=20;}
            else if(second>=12){p.pos=p.site;p.task=Rest;p.tired=.92;}
            if(Grove){auto at=Grove->Character(0);Focus={at.Y*.01,-at.X*.01};}
            Zoom=second<7?68:74;Tilt=22;Angle=second<7?-67:-78;
        }else if(study>=12){
            const int kinds[]={Storm::Bear,Storm::Boar,Storm::Deer};
            const int which=study==15?FMath::Min(second/4,2):study-12;
            b.kind=kinds[which];
            b.awayUntil=0;
            b.pos=centre;
            if(study==15){
                if(s.beasts.size()==1){s.beasts.push_back({{centre.x+.8,centre.y+.6},Storm::Hare});++s.stockRevision;}
                s.beasts[0].pos.x-=1.4;
                s.people[0].pos.x+=.6;
                s.people[1].pos.x=centre.x+1.6;
                if(Grove){Grove->Isolate(-1);Grove->WildlifeStudy(TEXT("Idle"),0,118);}
                Zoom=second%4<3?49:16;Tilt=second%4<3?24:49;Angle=0;
            }else{
                p.pos.y+=5;s.people[1].pos.y+=5;
                const TCHAR* actions[]={TEXT("Idle"),TEXT("Idle"),TEXT("Idle"),TEXT("Idle"),TEXT("Idle"),TEXT("Idle"),
                    TEXT("Scent"),TEXT("Alert"),TEXT("Start"),TEXT("Walk"),TEXT("Stalk"),TEXT("Turn"),
                    TEXT("Run"),TEXT("Escape"),TEXT("Leap"),TEXT("Stop"),TEXT("Eat"),TEXT("Eat"),
                    TEXT("Drink"),TEXT("Rest"),TEXT("Rise"),TEXT("Threat"),TEXT("Defend"),which==2?TEXT("Escape"):TEXT("Rush")};
                static constexpr double east[]={-.65,-.35,.35,1.05,1.35,.2,-.85,-.85,-.85};
                b.pos.x+=east[FMath::Clamp(second-7,0,8)];
                if(Grove){
                    Grove->Isolate(2);
                    double yaw=90+180*FMath::SmoothStep(330.,361.,double(n));
                    Grove->WildlifeStudy(actions[FMath::Min(23,second)],(n%30)/30.,yaw);
                    auto at=Grove->Animal(0);
                    if(!at.IsZero()) Focus={at.Y*.01,-at.X*.01};
                }
                Angle=second<6?2.*n-90:second<8?-55:second<16?6:second<21?18:47;
                Zoom=which==1?92:which==2?63:68;Tilt=second<6?19:16;
            }
        }else if(study==1){
            static constexpr double positions[]={0,1,2,2,1.4,.8,.2,.2,-1.35,-2.90,-1.45,0,0,1,2};
            p.pos.x+=positions[FMath::Min(14,second)];
            p.task=Walk;
            s.facing[0]=second>=3 && second<10?PI:0;
            if(Grove){
                auto at=Grove->Character(0);
                Focus={at.Y*.01,-at.X*.01};
                Grove->JumpStudy(n>=360 && n<396?(n-360)/36.:-1.);
            }
            Angle=0; Zoom=n>=330?60:71;
        }else if(study==2){
            static constexpr const char* words[]={"Here we are.","Yes.","No.","Unacceptable.","I'm angry.",
                "Really?","Which way?","Be careful.","Thanks!","Sorry.","Danger!","This way."};
            int k=FMath::Min(11,n/90);
            auto& line=s.transcript.back();
            s.hold=3;s.turn=k+1;
            line.words=words[k];line.actor=0;line.other=1;line.proposal=k==11?2:0;
            line.choice=k==1?"join":k==2?"disagree":"say";line.tone=k==1?1:k==2?-1:0;
            p.ties[1].anger=k==4?.7:0;
            Angle=60;Zoom=78;Tilt=14;
        }else if(study==3){
            if(Grove) Grove->Isolate(-1);
            p.pos.x+=.6; s.people[1].pos.x=centre.x-.6;
            p.tired=second<6?.09:.93;
            s.people[1].tired=1-p.tired;
            s.facing[1]=1.98;
            Zoom=67;Angle=0;
        }else if(study==4 || study==5){
            const bool heavy=study==5;
            b.awayUntil=0;
            b.kind=heavy?(second<6?Storm::Boar:Storm::Bear):Storm::Hare;
            // Keep the hidden cast outside the reach of a charge.
            if(heavy){p.pos.y+=5;s.people[1].pos.y+=5;}
            int k=heavy?second%6:second%3;
            b.pos=centre;b.pos.x-=.73;
            if(heavy) b.pos.x+=k==0?.58:k==1?1.8:0;
            else{
                b.pos.x+=k==0?.65:k==1?2.45:2.45;
                b.pos.y-=.56;
                b.activity=k==0?"Roaming":k==1?"Fleeing":"Grazing";
            }
            b.activity=k==0?"Foraging":k==1?"Fleeing":k==2?"Drinking":k==3?"Grazing":k==4?"Resting":"Charging";
            if(heavy && k==5) b.pos.x+=1.4;
            if(Grove){
                Grove->Isolate(2);
                auto at=Grove->Animal(0);
                if(!at.IsZero()) Focus={at.Y*.01,-at.X*.01};
            }
            const double views[]={0,-78,83,17};
            Angle=heavy?12:views[FMath::Min(3,second/3)];
            Zoom=heavy?(second<6?86:60):120;
            Tilt=!heavy && second>=9?66:19;
        }else if(study==6){
            if(second<2){p.task=Gather;p.source=0;}
            else if(second<6){p.task=Deliver;p.load=second<4?1:2;p.pos.x+=(second-2)*.6;}
            else if(second<8){p.task=Study;p.trip=3;}
            else if(second<10)p.task=Eat;
            else if(second<12)p.task=Drink;
            else p.task=Sleep;
            if(Grove){
                auto at=Grove->Character(0);Focus={at.Y*.01,-at.X*.01};
            }
            Zoom=64;Tilt=30;
        }else if(study==7){
            p.tool=true;
            if(second<3){p.task=Gather;p.source=0;p.pos=s.trees[0].pos;p.pos.y+=1.18;}
            else if(second<6){p.task=Study;p.trip=2;s.bankStone=6;p.pos=s.resources[2];p.pos.x-=1.1;}
            else if(second<9){p.task=Build;p.pos=p.site;p.wood=5;p.work=20;}
            else {p.job={77,-1,Rope,5};}
            if(Grove){
                auto at=Grove->Character(0);Focus={at.Y*.01,-at.X*.01};
            }
            Zoom=second<3?48:61;Tilt=second<3?11:22;Angle=second<3?-68:second<6?-23:second<9?-72:0;
        }else if(study==11){
            if(Grove) Grove->Isolate(-1);
            p.pos.x+=.6; s.people[1].pos.x=centre.x-.6;
            s.hold=3;s.turn=second/3+1;
            auto& line=s.transcript.back();
            p.ties[1].anger=s.turn==3?.63:0;
            line.actor=(s.turn-1)%2;line.other=1-line.actor;line.proposal=0;
            line.words=s.turn==1?"I can carry it.":s.turn==2?"Really?":s.turn==3?"I'm angry about that.":"Be careful.";
            line.tone=s.turn==1?1:s.turn==3?-1:0;
            line.choice=line.tone==1?"join":line.tone==-1?"disagree":"say";
            Zoom=70;Tilt=18;Angle=0;
        }else if(study==8){
            p.tool=true;
            if(second<2){p.task=Gather;p.source=0;}
            else if(second<4){p.job={77,-1,Timber,4};}
            else if(second<6){p.task=Deliver;p.load=2;}
            else if(second<8){p.task=Rest;p.injury=2;}
            else if(second<10){p.task=Study;p.trip=2;s.bankStone=second==8?4:0;if(frame==270){++p.stone;p.task=Think;}}
            else p.task=Drink;
        }
    }
    if(frame>=0 && frame<lengths[study]){
        LakeRecorded=frame;
        shot(FString::Printf(TEXT("Frame%04d"),frame));
    }
    if(frame>=lengths[study]+2){
        UE_LOG(LogTemp,Display,TEXT("Study finished %d frames=%d calls=%d"),study,lengths[study],owner.Minds.Calls);
        quit();
    }
    return;
}
