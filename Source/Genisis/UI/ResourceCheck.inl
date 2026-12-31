// Opt-in offline HUD check. Exercise ordinary movement on disposable scouts,
// then inspect the live world's Pack entries before and after a slot round trip.
namespace ResourceReview {
using namespace Clearing;

static int trip(Storm& s,Point origin,Point target){
    auto& scout=s.people[0];
    scout.pos=origin;
    scout.divert=false;
    s.crowds[0]={};
    for(int k=0;k<s.size();++k) s.tickStart[k]=s.people[k].pos;
    // Supply waypoints at a generated ford. Every stride still has to pass
    // the normal water, collision and terrain checks. Hold the survey clock fixed.
    int moves=0;
    auto walk=[&](Point goal){
        double best=scout.pos.distance(goal);
        int lastProgress=moves;
        while(scout.pos.distance(goal)>1.1){
            if(++moves>960 || moves-lastProgress>32) return false;
            s.tickStart[0]=scout.pos;
            s.navigate(scout,goal,1.1);
            if(scout.pos.distance(goal)+.1<best){
                best=scout.pos.distance(goal);
                lastProgress=moves;
            }
            if(!s.reachable(scout.pos) || s.flooded(scout.pos)) return false;
        }
        return true;
    };
    double bank=origin.y-s.channel(origin.x);
    if(bank*(target.y-s.channel(target.x))<0){
        double x=s.terrain().crossing(origin.x);
        double y=s.channel(x),side=bank>0?1.:-1.;
        if(!walk({x,y+side*6}) || !walk({x,y-side*6})) return -1;
    }
    return walk(target)?moves:-1;
}

static bool routes(){
    Storm survey(97,false,2);
    survey.settle();
    using Region=Storm::ResourceRegion;
    std::map<Region,std::vector<Point>> approaches;
    std::array<std::vector<Point>,3> targets;
    for(int y=-8;y<8;++y) for(int x=-8;x<8;++x){
        auto chunk=survey.resourceChunk(x,y);
        if(chunk.traversable && !survey.flooded(chunk.approach))
            approaches[chunk.region].push_back(chunk.approach);
        for(int k:chunk.plants)
            if(k!=Reeds && survey.harvest[k].units>0) targets[0].push_back(survey.productSite(k));
        for(int k:chunk.animals) targets[1].push_back(survey.beasts[k].pos);
        for(int k:chunk.veins) if(survey.deposits[k].units>0) targets[2].push_back(survey.deposits[k].pos);
    }
    const auto camp=survey.people[0].pos;
    std::set<std::array<int,3>> profiles;
    for(auto region:{Region::Pass,Region::Valley,Region::Desert,Region::Swamp}){
        auto& starts=approaches[region];
        std::sort(starts.begin(),starts.end(),[&](Point a,Point b){return a.distance(camp)<b.distance(camp);});
        bool complete=false;
        for(int i=0;i<std::min(8,int(starts.size())) && !complete;++i){
            auto origin=starts[i];
            survey.people[0].pos=origin;
            std::string label=std::string("Local terrain: ")+survey.landscape(region);
            if(survey.viewData(0).find(label)==std::string::npos) return false;
            std::array<int,3> steps{};
            complete=true;
            for(int category=0;category<3;++category){
                auto sites=targets[category];
                std::sort(sites.begin(),sites.end(),[&](Point a,Point b){return a.distance(origin)<b.distance(origin);});
                steps[category]=-1;
                for(auto site:sites){
                    int moves=trip(survey,origin,site);
                    if(moves<0) continue;
                    steps[category]=moves;
                    UE_LOG(LogTemp,Display,TEXT("Resource route %s (%.0f,%.0f) category=%d site=(%.1f,%.1f) steps=%d"),
                        UTF8_TO_TCHAR(survey.landscape(region)),origin.x,origin.y,category,site.x,site.y,moves);
                    break;
                }
                if(steps[category]<0){complete=false;break;}
            }
            if(complete) profiles.insert(steps);
        }
        if(!complete){
            UE_LOG(LogTemp,Error,TEXT("Resource route incomplete for %s"),UTF8_TO_TCHAR(survey.landscape(region)));
            return false;
        }
    }
    UE_LOG(LogTemp,Display,TEXT("Resource distinct route profiles=%d"),int(profiles.size()));
    return profiles.size()==4;
}

static bool prepare(Storm& s){
    s=Storm(97,false,8);
    s.settle();
    s.turns=0;
    s.time=2;
    auto& seam=s.deposits[1];
    // Balance the ledger for the earlier units. Only the last unit is under test.
    for(int i=3;seam.units>1 && i<s.size();++i){
        int count=std::min(3,seam.units-1);
        s.people[i].receiveStock({seam.kind,count});
        seam.units-=count;
    }
    for(int i:{0,1,2}){
        auto& p=s.people[i];
        p.hunger=p.thirst=p.tired=0;
        p.discover(Pack);
        p.discover(StoneAxe);
        p.pos=i==2?Point{-350,-350}:seam.pos;
        s.observe(p);
    }
    return seam.units==1 && s.people[0].seams[1] && s.people[1].seams[1] && s.people[2].seams.none();
}

static bool reload(Storm& s){
    Slots slots{FPaths::ProjectSavedDir()/TEXT("Validation/ResourceCheck")/FGuid::NewGuid().ToString()};
    auto original=s.snapshot();
    std::string bytes;
    if(!slots.publish(0,original) || !slots.unpack(0,bytes) || bytes!=original) return false;
    Storm restored;
    if(!restored.restore(bytes) || restored.snapshot()!=original) return false;
    s=std::move(restored);
    UE_LOG(LogTemp,Display,TEXT("Resource restored %s"),*slots.path(0));
    return true;
}

// Inspect every row for leakage, and require positive evidence on the visible page.
template<class Rows>
static bool pack(const Storm& s,int frame,int actor,const Rows& rows,int start,int count){
    if(frame<1 || frame>7) return false;
    constexpr int actors[]={0,0,2,1,0,2,0};
    if(actor!=actors[frame-1]) return false;
    const bool unknown=actor==2;
    const bool local=frame==1 || frame==4 || frame==7;
    const int units=frame<4?1:0;
    const auto& p=s.people[actor];
    auto site=s.deposits[1].pos;
    auto visible=s.knownDeposits(actor,s.resourceCell(site.x),s.resourceCell(site.y));
    auto row=[&](const TCHAR* label,FString expected){
        int found=0;
        for(int i=0;i<rows.Num();++i) if(rows[i].name==label){
            if(i<start || i>=start+count || rows[i].value!=expected) return false;
            ++found;
        }
        return found==(expected.IsEmpty()?0:1);
    };
    // The prompt reports carried ore. A stock count belongs only in the sighted Pack.
    auto prompt=s.options(actor);
    auto inventory=std::string("Copper 0, tin ")+std::to_string(actor==1?1:0)+", bronze ";
    bool passed=prompt.find(s.viewData(actor))!=std::string::npos &&
        (unknown?prompt.find("mine-tin")==std::string::npos:prompt.find(inventory)!=std::string::npos) &&
        p.seams[1]==!unknown && s.sees(p,site)==local && s.deposits[1].units==units &&
        (local?visible.size()==1 && visible.front().units==units:visible.empty()) &&
        row(TEXT("Tin left west"),local?FString::FromInt(units):FString{}) &&
        row(TEXT("Tin"),unknown?FString{}:FString::FromInt(actor==1?1:0)) &&
        row(TEXT("Copper left east"),{}) && row(TEXT("Seams known"),unknown?TEXT(""):TEXT("West tin"));
    UE_LOG(LogTemp,Display,TEXT("Resource Pack frame=%d actor=%d known=%d sight=%d expected remaining=%d carried=%d result=%s"),
        frame,actor,int(p.seams[1]),int(s.sees(p,site)),local?units:-1,p.tin,passed?TEXT("PASS"):TEXT("FAIL"));
    return passed;
}
}

void AStormView::ResourceCheck(){
    using namespace Clearing;
    auto& owner=Camp();
    auto& s=owner.Sim;
    const bool finite=FParse::Param(FCommandLine::Get(),TEXT("FiniteCheck"));
    auto finish=[&](bool passed){
        AcceptanceReceipt(finite?TEXT("Finite"):TEXT("Resource"),passed);
        UE_LOG(LogTemp,Display,TEXT("Resource gate: %s frame=%d provider calls=%d"),passed?TEXT("PASS"):TEXT("FAIL"),CheckFrame,owner.Minds.Calls);
        UKismetSystemLibrary::QuitGame(this,GetOwningPlayerController(),EQuitPreference::Quit,false);
    };
    if(!owner.Minds.ForcedOffline || owner.Minds.Calls || (!finite && ResourcePackFrame!=CheckFrame)){
        finish(false);
        return;
    }
    ++CheckFrame;
    owner.Setup=false;
    owner.Rate=0;
    if(finite){
        // Isolated survey fixture. Spawn a scout beside a distant seam of
        // the chart, walk across it, then use an ordinary on-disk slot.
        Point site{1028,-512};
        if(CheckFrame==1){
            s=Storm(731,false,8,Forest,false,Storm::ContinentalTerrain);
            s.settle();
            if(s.revealed(site) || !s.reachable(site) ||
               ResourceReview::trip(s,{995,-512},site)<=0){finish(false);return;}
            s.explore(s.people[0].pos);
            s.observe(s.people[0]);
            Focus=site;
            Desired=Zoom=7;
            Following=false;
            ManualCamera=true;
            Recreate();
        }
        if(CheckFrame==6){
            auto control=MakeUnique<Storm>(s);
            if(!ResourceReview::reload(s)){finish(false);return;}
            const int resumeUntil=s.time+20;
            for(int i=0;i<300 && s.time<resumeUntil;++i){s.step();control->step();}
            if(s.time!=resumeUntil || s.snapshot()!=control->snapshot()){finish(false);return;}
            Recreate();
        }
        if(CheckFrame==12){
            Point picked{};
            if(!Grove){finish(false);return;}
            const auto eye=Grove->Ground(site)+FVector(0,0,5000);
            const bool hit=Grove->SampleSurface(eye,FVector(0,0,-1),picked);
            bool ok=hit && picked.distance(site)<.01 && s.surveyGround(picked,0).has_value() &&
                !s.revealed({499,-499}) && !s.revealed({2048,-512}) &&
                !s.reachable({2047,-512}) && s.people[0].pos.x>1000;
            UE_LOG(LogTemp,Display,TEXT("Finite gate: %s pick=(%.2f,%.2f) actor=%.2f time=%d calls=%d"),
                ok?TEXT("PASS"):TEXT("FAIL"),picked.x,picked.y,s.people[0].pos.x,s.time,owner.Minds.Calls);
            finish(ok);
        }
        return;
    }
    if(CheckFrame==1){
        if(!ResourceReview::routes() || !ResourceReview::prepare(s)){finish(false);return;}
        Recreate();
    }
    if(CheckFrame==2){
        s.people[0].pos={-350,-350};
        s.observe(s.people[0]);
    }
    if(CheckFrame==4){
        // Compare sight separately because a remembered mining action can disappear.
        auto distantView=s.viewData(0);
        auto strangerOptions=s.options(2);
        if(!s.mineOre(1,1)){finish(false);return;}
        for(int k=0;k<Storm::metalSeconds(Storm::MineTin);++k) s.advanceMetal(1);
        if(s.people[1].job.type>=0 || s.people[1].tin!=1 || s.deposits[1].units ||
           s.viewData(0)!=distantView || s.options(2)!=strangerOptions){
            finish(false);
            return;
        }
        s.time=90;
        s.growPlants();
        if(!ResourceReview::reload(s)){finish(false);return;}
        Recreate();
    }
    if(CheckFrame==7){
        s.people[0].pos=s.deposits[1].pos;
        s.observe(s.people[0]);
    }
    if(CheckFrame>=8){finish(true);return;}
    Inspect=true;
    Inspected=Subject::Resident;
    InspectorSlide=BodySlide=1;
    Selected=CheckFrame==3 || CheckFrame==6?2:CheckFrame==4?1:0;
    Page=2;
    DetailOffset=0;
}
