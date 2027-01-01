#include "Council.h"
#include "Async/Async.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "HAL/PlatformProcess.h"

namespace Clearing {
static int requestTimeout(const FString& model){
    return model.StartsWith(TEXT("Hermes / "))?150:model.StartsWith(TEXT("ChatGPT / "))?100:12;
}
void Council::promote(){
    if(Pending.IsValid() || Queue.IsEmpty()) return;
    static_cast<Flight&>(*this)=MoveTemp(Queue[0]);
    Queue.RemoveAt(0);
}
void Council::invalidate(Storm& world){
    ensureSlots(world.size());
    for(auto& job:Queue) Retired.Add(MoveTemp(job.Pending));
    Queue.Reset();
    Issued=FMath::Max(Issued,Serial);
    ++Serial;
    TrackUsage=false;
    Snapshot.clear();
    ContextSession=-1;Preview=false;
    ProviderPaused=false;
    StepRequested=false;
    Active=-1;
    Blocked=0;
    Schedule={};
    Measurement={};
    for(int i=0;i<int(Override.size());i++){
        if(i<world.size()) world.controlled[i]=false;
        Waiting[i]=Fallback[i]=false;
        Queued[i]=0;Correction[i].clear();
    }
}
void Council::settings(bool save,bool setup){
    FString path=FPaths::ProjectSavedDir()/TEXT("Experiment.txt");
    TArray<FString> rows;
    if(save){
        // Experiment files retain the legacy number of override and budget rows.
        rows={Global,Strict?TEXT("strict"):TEXT("continuous"),FString::FromInt(Effort),FString::FromInt(PresetSize)};
        for(int i=0;i<LegacySlots;i++) rows.Add(Override[i]);
        for(int i=0;i<LegacySlots;i++) rows.Add(FString::FromInt(Budget[i]));
        rows.Add(FString::FromInt(Parallelism));
        Status=FFileHelper::SaveStringArrayToFile(rows,*path)?TEXT("Experiment saved"):TEXT("Save failed");
        return;
    }
    PresetSize=0;
    if(!FFileHelper::LoadFileToStringArray(rows,*path) || (rows.Num()!=4+2*LegacySlots && rows.Num()!=5+2*LegacySlots)) return;
    for(int j=0;j<4+LegacySlots;j++){
        if(j==1 || j==2 || j==3 || rows[j].IsEmpty() || (j>=4 && rows[j]==TEXT("*"))) continue;
        if(!Models.Contains(rows[j])){Status=TEXT("Preset requires installed ID: ")+rows[j];return;}
    }
    if(setup) Parallelism=rows.Num()==5+2*LegacySlots?FMath::Clamp(FCString::Atoi(*rows[4+2*LegacySlots]),1,4):1;
    Global=rows[0];Strict=rows[1]==TEXT("strict");Effort=rows[2]==TEXT("1");
    PresetSize=FMath::Clamp(FCString::Atoi(*rows[3]),1,PublicPopulation);
    for(int i=0;i<LegacySlots;i++){
        Override[i]=rows[4+i];
        Budget[i]=FMath::Clamp(FCString::Atoi(*rows[4+LegacySlots+i]),-1,1);
    }
    Status=TEXT("Experiment loaded / check offline lock");
}
void Council::scan(bool includeSubscription,bool manualSelection){
    if(ForcedOffline || Locked || Pending.IsValid() || Active>=0) return;
    ChooseExplicitly=manualSelection;
    Models.Empty();
    Capacity.Empty();
    Status=TEXT("Checking cloud lock and installed GGUF files...");
    Serial=++Issued;
    int token=Serial;
    Pending=Async(EAsyncExecution::ThreadPool,[token,includeSubscription]{return includeSubscription?discover(token):invoke({},0,token,0,{});});
}
// Completed futures exercise the real validation / scheduling path without transport.
bool Council::fixtures(){
    if(ModelCapacity{}.estimate()!=0 || ModelCapacity{4*ModelCapacity::GiB,TEXT("Q4")}.estimate()!=6) return false;
    Storm a(731,false,8);
    a.observe(a.people[0]);
    a.people[1].remember("PRIVATE_SENTINEL");
    auto data=a.options(0);
    if(data.find("PRIVATE_SENTINEL")!=std::string::npos) return false;
    auto menu=a.menu(0);
    // Smuggle an access request alongside an otherwise feasible action.
    for(auto payload:{
        TEXT(R"({"actor":1,"decision":9,"choice":"eat:1","reason":"Hunger","web":"https://example.invalid"})"),
        TEXT(R"({"actor":1,"decision":9,"choice":"eat:1","reason":"Hunger","file":"PRIVATE_FILE"})"),
        TEXT(R"({"actor":1,"decision":9,"choice":"eat:1","reason":"Hunger","ide":{"command":"open"}})"),
        TEXT(R"({"actor":1,"decision":9,"choice":"unknown:1","reason":"PRIVATE_COMMAND"})")}){
        auto denied=decode({},payload,1,9,menu);
        if(denied.Error.IsEmpty() || denied.Actor || !denied.Action.action.empty()) return false;
    }
    auto valid=decode({},TEXT(R"({"actor":1,"decision":9,"choice":"eat:1","reason":"Hunger"})"),1,9,menu);
    if(!valid.Error.IsEmpty() || valid.Action!=Storm::Choice{"eat",1} ||
       decode({},TEXT(R"({"actor":1,"decision":9,"choice":"eat:0","reason":"Hunger"})"),1,9,menu).Error.IsEmpty() ||
       decode({},TEXT(R"({"actor":1,"decision":9,"choice":"forage:1","reason":"Hunger"})"),1,9,menu).Error.IsEmpty()) return false;
    Storm b=a;
    auto drink=decode({},TEXT(R"({"actor":1,"decision":9,"action":"drink","target":0,"reason":"Dry mouth"})"),1,9);
    auto eat=decode({},TEXT(R"({"actor":1,"decision":9,"action":"eat","target":1,"reason":"Stock berries"})"),1,9);
    if(!drink.Error.IsEmpty() || !eat.Error.IsEmpty() ||
       !a.commit(0,drink.Action,data) || !b.commit(0,eat.Action,data)) return false;
    a.step();b.step();
    if(a.people[0].pos.distance(b.people[0].pos)<1) return false;
    if(decode({},TEXT(R"({"actor":2,"decision":9,"action":"drink","target":0,"reason":"wrong"})"),1,9).Error.IsEmpty() ||
       decode({},TEXT(R"({"actor":1,"decision":8,"action":"drink","target":0,"reason":"late"})"),1,9).Error.IsEmpty() ||
       decode({},TEXT(R"({"actor":1,"decision":9,"action":"eat","target":1,"reason":"x","tools":[]})"),1,9).Error.IsEmpty() ||
       decode({},TEXT("not-json"),1,9).Error.IsEmpty()) return false;
    // Late work cannot cross a generation, even with the same seed and actor.
    for(int test=0;test<8;++test){
        Storm trial(731,false,1);
        Council provider;
        provider.Locked=false;
        provider.Global=provider.Pinned=TEXT("fixture");
        provider.Active=0;
        provider.Waiting[0]=true;
        provider.Queued[0]=provider.Sent=FPlatformTime::Seconds();
        trial.observe(trial.people[0]);
        provider.Snapshot=trial.options(0);
        provider.Serial=9;
        drink=decode({},TEXT(R"({"actor":1,"decision":9,"action":"drink","target":0,"reason":"Thirst"})"),1,9);
        drink.Serial=9;
        if(test==0) provider.Sent-=20;
        if(test==1) drink.Error=TEXT("Disconnected");
        if(test==2) drink.Error=TEXT("Quota exhausted");
        if(test==3){provider.invalidate(trial);provider.Global.Empty();}
        if(test==4){provider.Locked=true;provider.Override[0]=TEXT("fixture");}
        if(test==5) drink.Action={"teach-invented",20000};
        if(test==7){
            trial.people[0].remember("New information");
            provider.Strict=true;
        }
        if(test==6){
            provider.Strict=true;
            provider.invalidate(trial);
            provider.Models.Add(TEXT("fixture"));
            provider.Next=FPlatformTime::Seconds()+5;
        }
        provider.Pending=MakeFulfilledPromise<Reply>(MoveTemp(drink)).GetFuture();
        provider.advance(trial,true);
        if((test==1 || test==2) && (provider.Diagnostics.Num()!=1 || provider.Failed!=1)) return false;
        if(test==6 || test==7){
            if(trial.time!=0 || trial.modelDecisions || provider.Calls || !provider.Blocked) return false;
            continue;
        }
        if(trial.modelDecisions || trial.time!=1 || provider.Calls) return false;
        if(test!=3 && test!=4 && trial.sourceLabel[0]!="Fallback"){
            UE_LOG(LogTemp,Error,TEXT("Expected fallback fixture %d"),test);
            return false;
        }
    }
    Storm walking(731,false,1);
    walking.settle();walking.turns=0;
    walking.people[0].pos={0,0};
    walking.beasts.clear();walking.observe(walking.people[0]);
    walking.people[0].task=Walk;walking.destination[0]={3,0};
    Council live;
    live.Locked=false;live.Global=TEXT("fixture");
    live.Next=FPlatformTime::Seconds()+100;
    if(!walking.previewWalk(0) || !live.advance(walking,true) || live.Arrivals) return false;
    walking.people[0].task=Think;
    live.advance(walking,true);
    if(live.Arrivals!=1) return false;
    if(!schedulingFixtures() || !walkingFixtures() || !groupFixture() || !allowanceFixtures()) return false;
    if(FParse::Param(FCommandLine::Get(),TEXT("EncounterStudy")) && !encounterStudy()) return false;
    // A slow decision must not turn into endless emergency trips while the model is queued.
    Storm delayed(731,false,1);
    delayed.settle();delayed.turns=0;
    Council slow;
    slow.Locked=false;slow.Global=TEXT("fixture");
    slow.Next=FPlatformTime::Seconds()+100;
    for(int tick=0;tick<30;tick++) slow.advance(delayed,true);
    if(!slow.Pacing || delayed.time!=8 || slow.Calls) return false;
    Storm locked(731,false,30);
    Council offline;
    offline.Global=offline.Override[0]=TEXT("fixture");
    offline.Models.Add(TEXT("fixture"));
    offline.Strict=true;
    for(int t=0;t<720;t++) if(!offline.advance(locked,true) || offline.Calls || offline.Blocked) return false;
    return locked.time==720 && locked.modelDecisions==0 && locked.decisions>0;
}
bool Council::walkingFixtures(){
    // Same simulated routes, replies and interruptions. Only the admission predicate varies.
    for(int interrupt=0;interrupt<2;interrupt++){
        int calls[2]{},validated[2]{};
        for(int baseline=0;baseline<2;baseline++){
            for(int path=0;path<8;path++){
                Storm route(731,false,1);
                route.settle();route.turns=0;
                route.beasts.clear();
                auto& scout=route.people[0];
                scout.pos={-20,0};
                scout.task=Walk;
                scout.hunger=scout.tired=scout.thirst=.1;
                scout.known.set();scout.wood=1;
                route.destination[0]={-16.,path*.25};
                Council policy;
                policy.Locked=false;policy.Global=TEXT("fixture");
                policy.Models.Add(policy.Global);
                policy.FixturePreview=baseline!=0;
                policy.FixtureTransport=[&](int actor,int token){
                    Reply mock;
                    mock.Actor=actor+1;mock.Serial=token;
                    mock.Action={route.tactical()?"guard":"look",0};
                    return MakeFulfilledPromise<Reply>(MoveTemp(mock)).GetFuture();
                };
                for(int frame=0;frame<16 && !route.modelDecisions;frame++){
                    if(frame==1 && interrupt){
                        route.beasts={{scout.pos,Storm::Bear}};
                        route.beginEncounter(0,0,-1);
                    }
                    policy.Next=0;
                    policy.advance(route,true);
                }
                calls[baseline]+=policy.Calls;
                validated[baseline]+=route.modelDecisions;
            }
        }
        UE_LOG(LogTemp,Display,TEXT("Walk dispatches interrupted=%d previous=%d current=%d decisions=%d/%d"),
            interrupt,calls[1],calls[0],validated[1],validated[0]);
        if(calls[1]!=8*(1+interrupt) || calls[0]!=8 || validated[1]!=8 || validated[0]!=8) return false;
    }
    return true;
}
bool Council::groupFixture(){
    Storm fresh(5,false,30);
    fresh.settle();
    Council rulesOnly;
    rulesOnly.ForcedOffline=true;
    for(int tick=0;tick<600 && !fresh.time;++tick) rulesOnly.advance(fresh,true);
    UE_LOG(LogTemp,Display,TEXT("Timber search offline seed=5 leader=%d assignments=%d calls=%d"),
        fresh.leader,int(fresh.groupPlan.members.size()),rulesOnly.Calls);
    if(fresh.leader<0 || fresh.groupPlan.members.size()!=5 || rulesOnly.Calls) return false;
    Storm world(731,false,5);
    world.settle();
    world.turns=0;
    world.leader=3;
    for(int i=0;i<5;i++){
        auto& p=world.people[i];
        p.pos=i==3?Point{}:Point{1.5,double(i)-2};
        world.facing[i]=0;
        p.task=Think;
        p.thirst=p.hunger=p.tired=0;
        p.consent=true;p.trust=1;
        if(i!=3) p.remember("PARTY_PRIVATE_SENTINEL");
    }
    Storm unclaimed=world;
    Council solo;
    solo.Locked=false;solo.Strict=true;solo.Global=TEXT("fixture");
    solo.Models.Add(solo.Global);
    solo.FixtureTransport=[&](int actor,int token){
        Reply reply;
        reply.Actor=actor+1;reply.Serial=token;
        reply.Action={"walk",0};
        return MakeFulfilledPromise<Reply>(MoveTemp(reply)).GetFuture();
    };
    solo.advance(unclaimed,true);
    solo.Next=0;
    solo.advance(unclaimed,true);
    // Completing a local request sets the inter-request throttle. Advance
    // one eligible frame after the solo choice without a wall-clock sleep.
    if(solo.Calls==1){
        solo.Next=0;
        solo.advance(unclaimed,true);
    }
    if(solo.Calls!=2 || solo.PerCalls[3]!=1 || solo.Active<0 || solo.Active==3 || !unclaimed.groupPlan.members.empty()){
        UE_LOG(LogTemp,Error,TEXT("Solo crew release: %d calls, active %d"),solo.Calls,solo.Active);
        return false;
    }
    Storm prior=world;
    prior.leader=-1;
    Council active;
    active.Locked=false;active.Strict=true;active.Global=TEXT("fixture");
    active.Models.Add(active.Global);
    TPromise<Reply> delayed;
    active.FixtureTransport=[&](int,int){return delayed.GetFuture();};
    active.advance(prior,true);
    int serial=active.Serial;
    prior.leader=3;
    active.advance(prior,true);
    bool retained=active.Active==0 && active.Serial==serial && active.Waiting[0] && active.Calls==1;
    delayed.SetValue(Reply{});
    if(!retained){
        UE_LOG(LogTemp,Error,TEXT("Active crew member lost: %d calls, actor %d"),active.Calls,active.Active);
        return false;
    }

    Council test;
    test.Locked=false;test.Strict=true;
    test.Global=TEXT("ChatGPT / fixture");
    test.Models.Add(test.Global);
    test.Parallelism=4;
    test.FixturePreview=true;
    test.FixtureTransport=[&](int actor,int token){
        Reply answer;
        auto options=world.options(actor);
        auto choices=world.menu(actor);
        for(auto& c:choices) if(c.action.starts_with("party-scout-") &&
            options.find("PARTY_PRIVATE_SENTINEL")==std::string::npos){
            auto json=FString::Printf(TEXT("{\"actor\":%d,\"decision\":%d,\"choice\":\"%s\",\"reason\":\"I will map our camp.\"}"),
                actor+1,token,UTF8_TO_TCHAR(c.token().c_str()));
            answer.Serial=token;
            answer=decode(MoveTemp(answer),json,actor+1,token,choices);
            break;
        }
        if(answer.Actor!=actor+1 || !answer.Error.IsEmpty()){
            UE_LOG(LogTemp,Error,TEXT("Party reply rejected: actor %d, menu %d private %d / %s"),actor,int(choices.size()),
                int(options.find("PARTY_PRIVATE_SENTINEL")!=std::string::npos),*answer.Error);
        }
        return MakeFulfilledPromise<Reply>(MoveTemp(answer)).GetFuture();
    };
    for(int frame=0;frame<3 && !world.modelDecisions;++frame){
        test.Next=0;
        test.advance(world,true);
    }
    const int count=int(world.groupPlan.members.size());
    if(count!=5 || test.Calls!=1 || world.modelDecisions!=1 || test.PerCalls[3]!=1){
        UE_LOG(LogTemp,Error,TEXT("Party planning failed: %d members, %d calls, actor %d, decisions %d failed %d"),
            count,test.Calls,test.Active,world.modelDecisions,test.Failed);
        return false;
    }
    Storm offline;
    if(!offline.restore(world.snapshot())){
        UE_LOG(LogTemp,Error,TEXT("Party restore failed"));
        return false;
    }
    Council rules;
    rules.ForcedOffline=true;
    for(int frame=0;frame<80 && !world.groupPlan.members.empty();++frame){
        test.Next=0;
        test.advance(world,true);
        rules.advance(offline,true);
        if(test.Calls!=1 || rules.Calls) return false;
    }
    UE_LOG(LogTemp,Display,TEXT("Group scouting calls=%d assignments=%d additional=%d reload offline=%d"),
        test.Calls,count,test.Calls-1,rules.Calls);
    for(int i=0;i<5;i++){
        if(world.people[i].pos.distance(offline.people[i].pos)>.001 || world.people[i].task!=Think ||
           offline.people[i].task!=Think) return false;
    }
    return world.groupPlan.members.empty() && offline.groupPlan.members.empty() && world.modelDecisions==offline.modelDecisions;
}

bool Council::encounterStudy(){
    // Optional real-time trace. The transport stays unresolved through fallback.
    for(int rate:{1,25}) for(int approach=0;approach<2;++approach){
        Storm camp(731,false,3);
        camp.settle();camp.turns=0;camp.leader=-1;
        for(int i=0;i<camp.size();++i){
            auto& p=camp.people[i];
            p.pos={100.,double(i)*20};
            p.hunger=p.thirst=p.tired=.1;
            p.task=Walk;
            camp.destination[i]={190.,p.pos.y};
        }
        auto& builder=camp.people[2];
        builder.task=Build;builder.site=builder.pos;builder.wood=6;
        camp.beasts={{{101,0},Storm::Bear}};
        camp.beginEncounter(0,0,-1);
        if(camp.turnActor()!=0 || camp.helper>=0 || !camp.ready(builder)) return false;
        Council study;
        study.Locked=false;study.Global=TEXT("fixture");
        study.Models.Add(study.Global);
        study.UnreservedTrace=approach==0;
        study.Schedule.turn.limit=approach?DecisionSchedule::Turn::CandidateLimit:0;
        TPromise<Reply> delayed;
        Reply answer;
        int transports=0;
        study.FixtureTransport=[&](int actor,int serial){
            ++transports;
            answer.Serial=serial;answer.Actor=actor+1;answer.Action={"guard",0};
            return delayed.GetFuture();
        };
        auto initial=camp.menu(0);
        const auto initialResolve=camp.beasts[0].resolve;
        const auto began=camp.time;
        const auto work=builder.work;
        const double start=FPlatformTime::Seconds();
        study.Measurement.sample(camp,study.Waiting,study.Queued,start);
        bool eligible=false,unchanged=false;
        int peakWaiting=0;
        const int originalActor=camp.turnActor();
        const int slot=camp.adversary;
        double waited=0;
        while(camp.turnActor()==0){
            if(FPlatformTime::Seconds()-start>18. || !study.advance(camp,true)) return false;
            if(study.Calls!=1 || transports!=1 || study.Arrivals!=1) return false;
            waited=FPlatformTime::Seconds()-study.Queued[0];
            if(!study.Waiting[0]) break;
            eligible=study.Schedule.turn.eligible(camp);
            unchanged=initial==camp.menu(0);
            peakWaiting=FMath::Max(peakWaiting,study.Blocked);
            // Pace only this opt-in offline study, never the scheduler's clock.
            double delay=start+double(camp.time-began)/rate-FPlatformTime::Seconds();
            if(delay>0.) FPlatformProcess::SleepNoStats(float(delay));
        }
        const double stop=FPlatformTime::Seconds();
        auto measured=study.Measurement.sample(camp,study.Waiting,study.Queued,stop);
        const double elapsed=stop-start;
        if(camp.beasts.empty() || !peakWaiting || elapsed<=0 || camp.stance.empty()) return false;
        const auto choice=camp.stance;
        const double defenderX=camp.people[0].pos.x;
        const double scoutX=camp.people[1].pos.x;
        const double threatX=camp.beasts[0].pos.x;
        const int seconds=camp.time-began;
        if(camp.combatant!=originalActor || camp.adversary!=slot || study.Schedule.turn.actor!=originalActor ||
           study.Queued[originalActor]<start || measured.peak<=0 || camp.modelDecisions) return false;
        const int ageCutoff=study.Schedule.turn.limit;
        delayed.SetValue(MoveTemp(answer));
        if(!study.advance(camp,true) || camp.modelDecisions || study.Calls!=1 || study.Waiting[0] ||
           !camp.stance.empty() || camp.turnRound!=2 || builder.work<=work || camp.people[1].pos.x<=100. ||
           camp.beasts[0].resolve>=initialResolve || study.Failed!=1) return false;
        UE_LOG(LogTemp,Display,TEXT("Encounter study local=%d rate=%d elapsed_s=%.4f age_s=%.4f peak_queue_s=%.4f world_s=%d actual_rate=%.3f actor=%d calls=%d arrivals=%d max_waiting=%d choices=%d unchanged=%d eligible=%d defender_x=%.3f scout_x=%.3f threat_x=%.3f work_delta=%d fallback=%s validated=%d resolve=%d world_limit=%d provider_wall_s=%d"),
            approach,rate,elapsed,waited,measured.peak,seconds,seconds/elapsed,study.Schedule.turn.actor,study.Calls,
            study.Arrivals,peakWaiting,int(initial.size()),int(unchanged),int(eligible),defenderX,
            scoutX,threatX,builder.work-work,UTF8_TO_TCHAR(choice.c_str()),
            camp.modelDecisions,camp.beasts[0].resolve,ageCutoff,study.Timeout);
        if(approach && (seconds!=ageCutoff || !eligible || !unchanged ||
           defenderX!=100. || threatX!=101.)) return false;
    }
    return true;
}

// Both the Tick gate and the Council checks start from a real running update.
// Hold the local slot until the fixture explicitly opens the spacing gate.
bool Council::queuedFixture(Storm& world,Council& test){
    world=Storm(731,false,2);
    world.settle();
    world.turns=0;
    world.leader=-1;
    world.beasts.clear();
    for(auto& worker:world.people){
        worker.task=Think;
        worker.thirst=.55;
        worker.hunger=worker.tired=.1;
        worker.water=1;
        worker.remember("PRIVATE_ACTOR_"+std::to_string(worker.id));
    }
    test.FixtureTransport=[](int actor,int token){
        Reply answer;
        answer.Actor=actor+1;
        answer.Serial=token;
        answer.Action={"drink",0};
        answer.Tokens=17;
        return MakeFulfilledPromise<Reply>(MoveTemp(answer)).GetFuture();
    };
    test.Locked=test.ForcedOffline=test.Strict=false;
    test.Global=TEXT("fixture");
    test.Models.Add(test.Global);
    test.Next=FPlatformTime::Seconds()+3600;
    const bool advanced=test.advance(world,true);
    const bool ready=advanced && world.time==1 && test.Waiting[0] && test.Waiting[1] &&
        test.Arrivals==2 && !test.Calls && !test.Pending.IsValid();
    if(!ready){
        UE_LOG(LogTemp,Error,TEXT("Queue setup advanced=%d time=%d waiting=%d/%d arrivals=%d calls=%d pending=%d"),
            int(advanced),world.time,int(test.Waiting[0]),int(test.Waiting[1]),test.Arrivals,test.Calls,int(test.Pending.IsValid()));
    }
    return ready;
}

bool Council::handoffFixtures(){
    Storm world(731,false,2);
    Council test;
    if(!queuedFixture(world,test)) return false;
    auto frame=[&](){test.serviceLocalQueue(world);};
    frame();
    if(test.Calls){
        UE_LOG(LogTemp,Error,TEXT("Local spacing calls=%d next=%.6f"),
            test.Calls,test.Next);
        return false;
    }
    test.Next=0;
    test.Strict=true;
    frame();
    test.Strict=false;
    test.ForcedOffline=true;
    frame();
    test.ForcedOffline=false;
    test.Locked=true;
    frame();
    test.Locked=false;
    test.ProviderPaused=true;
    frame();
    test.ProviderPaused=false;
    test.StepRequested=true;
    frame();
    test.StepRequested=false;
    test.Models.Reset();
    frame();
    test.Models.Add(test.Global);
    test.Global=TEXT("ChatGPT / fixture");
    test.Models.Add(test.Global);
    frame();
    test.Global=TEXT("fixture");
    if(test.Calls || test.Issued || test.Failed){
        UE_LOG(LogTemp,Error,TEXT("Local gates calls=%d issued=%d failed=%d"),
            test.Calls,test.Issued,test.Failed);
        return false;
    }

    // Let just the first resident see the world. The second keeps the exact
    // menu and memories already present, without an extra perception update.
    world.sense();
    test.Cursor=1;
    auto before=world.snapshot();
    if(before.empty()){
        UE_LOG(LogTemp,Error,TEXT("Local snapshot empty time=%d phase=%d"),
            world.time,world.phaseIndex);
        return false;
    }
    auto queued=test.Queued;
    frame();
    if(test.Calls!=1 || test.Active!=1 || !test.Pending.IsValid() || test.Snapshot!=world.options(1) ||
       test.Snapshot.find("PRIVATE_ACTOR_1")!=std::string::npos || test.Snapshot.find("PRIVATE_ACTOR_2")==std::string::npos){
        UE_LOG(LogTemp,Error,TEXT("Local handoff: expected queued actor 2 before next step, calls=%d active=%d pending=%d menu_match=%d foreign_memory=%d own_memory=%d"),
            test.Calls,test.Active,int(test.Pending.IsValid()),int(test.Snapshot==world.options(1)),
            int(test.Snapshot.find("PRIVATE_ACTOR_1")!=std::string::npos),int(test.Snapshot.find("PRIVATE_ACTOR_2")!=std::string::npos));
        return false;
    }
    for(int i=0;i<5;i++) frame();
    if(test.Calls!=1 || test.Completed || test.Tokens || test.Arrivals!=2 || test.Queued!=queued ||
       world.snapshot()!=before || world.phaseIndex!=1 || world.time!=1 || world.modelDecisions){
        UE_LOG(LogTemp,Error,TEXT("Local idle calls=%d completed=%d tokens=%d arrivals=%d queue_changed=%d snapshot_changed=%d phase=%d time=%d decisions=%d"),
            test.Calls,test.Completed,test.Tokens,test.Arrivals,int(test.Queued!=queued),int(world.snapshot()!=before),
            world.phaseIndex,world.time,world.modelDecisions);
        return false;
    }
    test.advance(world,true);
    if(world.modelDecisions!=1 || world.usage.bySettler[1]!=17 || test.Completed!=1 || test.Calls!=1 ||
       test.Next<test.Sent+.15 || test.PerTokens[1]!=17){
        UE_LOG(LogTemp,Error,TEXT("Local apply decisions=%d actor_tokens=%lld completed=%d calls=%d gap=%.9f per_tokens=%d"),
            world.modelDecisions,world.usage.bySettler[1],test.Completed,test.Calls,test.Next-test.Sent,test.PerTokens[1]);
        return false;
    }

    // A changed active actor can lose its wait between draws. Keep the peak
    // and the original denominator even when no decision was applied.
    test.Next=0;
    frame();
    if(test.Active!=0 || test.Calls!=2){
        UE_LOG(LogTemp,Error,TEXT("Local second dispatch active=%d calls=%d"),
            test.Active,test.Calls);
        return false;
    }
    double now=FPlatformTime::Seconds();
    test.Queued[0]=now-9;
    auto start=test.Measurement.sample(world,test.Waiting,test.Queued,now);
    world.people[0].task=Rest;
    frame();
    auto end=test.Measurement.sample(world,test.Waiting,test.Queued,FPlatformTime::Seconds());
    if(test.Waiting[0] || start.eligible!=end.eligible || end.peak<9 || end.age>=9 ||
       test.Completed!=2 || test.Pending.IsValid() || test.Calls!=2 ||
       world.modelDecisions!=1 || world.usage.lifetime.local!=34 || world.usage.bySettler[0]!=17){
        UE_LOG(LogTemp,Error,TEXT("Local changed actor waiting=%d eligible=%d/%d peak=%.6f age=%.6f completed=%d pending=%d calls=%d decisions=%d local=%lld actor_tokens=%lld"),
            int(test.Waiting[0]),int(start.eligible),int(end.eligible),double(end.peak),double(end.age),test.Completed,
            int(test.Pending.IsValid()),test.Calls,world.modelDecisions,world.usage.lifetime.local,world.usage.bySettler[0]);
        return false;
    }
    test.advance(world,true);
    if(test.Completed!=2 || world.modelDecisions!=1 || world.usage.lifetime.local!=34){
        UE_LOG(LogTemp,Error,TEXT("Local follow-up completed=%d decisions=%d local=%lld"),
            test.Completed,world.modelDecisions,world.usage.lifetime.local);
        return false;
    }

    // A cancelled local reply still occupies the provider until collection.
    // Keep a second eligible settler queued to expose a same-frame dispatch.
    Council cancelled;
    if(!queuedFixture(world,cancelled)) return false;
    world.sense();
    cancelled.Next=0;
    cancelled.serviceLocalQueue(world);
    if(cancelled.Active!=0 || cancelled.Calls!=1 || !cancelled.Pending.IsValid() ||
       !cancelled.Pending.IsReady() || !cancelled.Waiting[1]){
        UE_LOG(LogTemp,Error,TEXT("Cancellation setup active=%d calls=%d pending=%d ready=%d waiting_second=%d"),
            cancelled.Active,cancelled.Calls,int(cancelled.Pending.IsValid()),
            int(cancelled.Pending.IsValid() && cancelled.Pending.IsReady()),int(cancelled.Waiting[1]));
        return false;
    }
    world.people[0].task=Rest;
    auto otherQueued=cancelled.Queued[1];
    double collected=FPlatformTime::Seconds();
    cancelled.serviceLocalQueue(world);
    if(cancelled.Calls!=1 || cancelled.Pending.IsValid() || cancelled.Next<collected+.15-1e-6){
        UE_LOG(LogTemp,Error,TEXT("Cancelled local reply: expected 150 ms before actor 2, calls=%d active=%d pending=%d gap=%.9f"),
            cancelled.Calls,cancelled.Active,int(cancelled.Pending.IsValid()),cancelled.Next-collected);
        return false;
    }
    if(cancelled.Waiting[0] || !cancelled.Waiting[1] || cancelled.Queued[1]!=otherQueued ||
       cancelled.Arrivals!=2 || cancelled.Completed!=1 || cancelled.Failed || world.time!=1 ||
       world.modelDecisions || world.usage.lifetime.local!=17 || world.usage.bySettler[0]!=17){
        UE_LOG(LogTemp,Error,TEXT("Cancellation collection waiting=%d/%d queue_changed=%d arrivals=%d completed=%d failed=%d time=%d decisions=%d local=%lld actor_tokens=%lld"),
            int(cancelled.Waiting[0]),int(cancelled.Waiting[1]),int(cancelled.Queued[1]!=otherQueued),cancelled.Arrivals,
            cancelled.Completed,cancelled.Failed,world.time,world.modelDecisions,world.usage.lifetime.local,world.usage.bySettler[0]);
        return false;
    }

    cancelled.Next=0;
    cancelled.serviceLocalQueue(world);
    cancelled.serviceLocalQueue(world);
    if(cancelled.Active!=1 || cancelled.Calls!=2 || cancelled.PerCalls[1]!=1 || !cancelled.Pending.IsValid() ||
       cancelled.Completed!=1 || cancelled.Arrivals!=2 || cancelled.Queued[1]!=otherQueued ||
       world.time!=1 || world.modelDecisions || world.usage.lifetime.local!=17){
        UE_LOG(LogTemp,Error,TEXT("Cancellation redispatch active=%d calls=%d actor_calls=%d pending=%d completed=%d arrivals=%d queue_changed=%d time=%d decisions=%d local=%lld"),
            cancelled.Active,cancelled.Calls,cancelled.PerCalls[1],int(cancelled.Pending.IsValid()),cancelled.Completed,
            cancelled.Arrivals,int(cancelled.Queued[1]!=otherQueued),world.time,world.modelDecisions,world.usage.lifetime.local);
        return false;
    }
    cancelled.advance(world,true);
    if(cancelled.Completed!=2 || cancelled.Calls!=2 || cancelled.Failed || world.modelDecisions!=1 ||
       world.usage.lifetime.local!=34 || world.usage.bySettler[0]!=17 || world.usage.bySettler[1]!=17){
        UE_LOG(LogTemp,Error,TEXT("Cancellation apply completed=%d calls=%d failed=%d decisions=%d local=%lld actor_tokens=%lld/%lld"),
            cancelled.Completed,cancelled.Calls,cancelled.Failed,world.modelDecisions,world.usage.lifetime.local,
            world.usage.bySettler[0],world.usage.bySettler[1]);
        return false;
    }

    // The defender already has a routine queue entry when the bear attacks.
    // Only a simulation step can admit the new turn and reserve its participants.
    enum class Handoff { BeforeAdmission, Admitted, Displaced };
    for(auto stage:{Handoff::BeforeAdmission,Handoff::Admitted,Handoff::Displaced}){
        Council encounter;
        if(!queuedFixture(world,encounter)){
            UE_LOG(LogTemp,Error,TEXT("Encounter queue setup stage=%d"),
                int(stage));
            return false;
        }
        world.people[0].pos={100.,0};
        world.people[1].pos={100.,20};
        world.beasts={{{101,0},Storm::Bear}};
        world.beginEncounter(0,0,-1);
        if(world.turnActor()!=0 || world.helper>=0 || !world.encounterIntact()){
            UE_LOG(LogTemp,Error,TEXT("Encounter setup stage=%d actor=%d helper=%d intact=%d"),
                int(stage),world.turnActor(),world.helper,int(world.encounterIntact()));
            return false;
        }
        int transports=0;
        encounter.FixtureTransport=[&](int actor,int token){
            ++transports;
            Reply answer;
            answer.Actor=actor+1;
            answer.Serial=token;
            answer.Action={"guard",0};
            return MakeFulfilledPromise<Reply>(MoveTemp(answer)).GetFuture();
        };
        auto& turn=encounter.Schedule.turn;
        auto reportAdmission=[&](bool advanced){
            UE_LOG(LogTemp,Error,TEXT("Encounter admission stage=%d advanced=%d time=%d arrivals=%d eligible=%d waiting=%d calls=%d transports=%d"),
                int(stage),int(advanced),world.time,encounter.Arrivals,int(turn.eligible(world)),int(encounter.Waiting[0]),encounter.Calls,transports);
            return false;
        };
        if(stage!=Handoff::BeforeAdmission){
            const bool advanced=encounter.advance(world,true);
            if(!advanced || world.time!=2 || encounter.Arrivals!=3 ||
               !turn.eligible(world) || !encounter.Waiting[0] || encounter.Calls || transports) return reportAdmission(advanced);
            if(stage==Handoff::Displaced){
                world.beasts[0].pos.x+=.25;
                if(turn.eligible(world)){
                    UE_LOG(LogTemp,Error,TEXT("Encounter displacement stage=%d eligible=1 x=%.3f"),
                        int(stage),double(world.beasts[0].pos.x));
                    return false;
                }
            }
        }
        auto beforeFrame=world.snapshot();
        int arrivals=encounter.Arrivals;
        encounter.Next=0;
        for(int frameIndex=0;frameIndex<4;++frameIndex) encounter.serviceLocalQueue(world);
        if(beforeFrame.empty() || world.snapshot()!=beforeFrame || encounter.Arrivals!=arrivals ||
           encounter.Completed || world.modelDecisions || !world.stance.empty()){
            UE_LOG(LogTemp,Error,TEXT("Encounter frames stage=%d empty_snapshot=%d snapshot_changed=%d arrivals=%d/%d completed=%d decisions=%d stance=%d"),
                int(stage),int(beforeFrame.empty()),int(world.snapshot()!=beforeFrame),encounter.Arrivals,arrivals,
                encounter.Completed,world.modelDecisions,int(!world.stance.empty()));
            return false;
        }
        if(stage!=Handoff::Admitted){
            if(encounter.Calls || transports || encounter.Pending.IsValid()){
                UE_LOG(LogTemp,Error,TEXT("Encounter handoff: unexpected dispatch before admission or after displacement, stage=%d actor=%d calls=%d arrivals=%d transports=%d pending=%d"),
                    int(stage),encounter.Active,encounter.Calls,encounter.Arrivals,transports,int(encounter.Pending.IsValid()));
                return false;
            }
            if(stage==Handoff::Displaced) continue;
            const bool advanced=encounter.advance(world,true);
            if(!advanced || world.time!=2 || encounter.Arrivals!=3 ||
               !turn.eligible(world)) return reportAdmission(advanced);
        }
        if(encounter.Calls!=1 || transports!=1 || encounter.Active!=0 || encounter.Round!=world.turnRound ||
           !encounter.Pending.IsValid() || encounter.Snapshot!=world.options(0) || world.modelDecisions){
            UE_LOG(LogTemp,Error,TEXT("Encounter dispatch stage=%d calls=%d transports=%d active=%d round=%d/%d pending=%d menu_match=%d decisions=%d"),
                int(stage),encounter.Calls,transports,encounter.Active,encounter.Round,world.turnRound,
                int(encounter.Pending.IsValid()),int(encounter.Snapshot==world.options(0)),world.modelDecisions);
            return false;
        }
        const bool applied=encounter.advance(world,true);
        if(!applied || world.modelDecisions!=1 || world.turnRound!=2 ||
           encounter.Completed!=1 || encounter.Failed || encounter.Calls!=1 || encounter.Waiting[0]){
            UE_LOG(LogTemp,Error,TEXT("Encounter apply stage=%d advanced=%d decisions=%d round=%d completed=%d failed=%d calls=%d waiting=%d"),
                int(stage),int(applied),world.modelDecisions,world.turnRound,encounter.Completed,encounter.Failed,encounter.Calls,int(encounter.Waiting[0]));
            return false;
        }
    }

    Council expired;
    if(!queuedFixture(world,expired)) return false;
    expired.Next=0;
    expired.Queued[0]-=9;
    expired.Override[1]=TEXT("");
    expired.serviceLocalQueue(world);
    if(expired.Calls || expired.Failed || !expired.Waiting[0] || expired.Fallback[0]){
        UE_LOG(LogTemp,Error,TEXT("Expired queue calls=%d failed=%d waiting=%d fallback=%d"),
            expired.Calls,expired.Failed,int(expired.Waiting[0]),int(expired.Fallback[0]));
        return false;
    }
    expired.advance(world,true);
    if(expired.Failed!=1 || expired.Calls){
        UE_LOG(LogTemp,Error,TEXT("Expired queue apply failed=%d calls=%d"),expired.Failed,expired.Calls);
    }
    return expired.Failed==1 && !expired.Calls;
}

#include "Decision/AllowanceCheck.inl"

bool Council::schedulingFixtures(){
    for(int limit:{1,2}){
        Storm camp(731,false,2);
        camp.settle();camp.turns=0;
        Council test;
        test.Locked=false;test.Strict=true;
        for(auto& worker:camp.people){
            worker.task=Think;
            worker.thirst=.55;
            worker.water=1;
            worker.remember("PRIVATE_ACTOR_"+std::to_string(worker.id));
        }
        test.Global=TEXT("ChatGPT / fixture");
        test.Models.Add(test.Global);
        test.Parallelism=limit;
        TPromise<Reply> delayed;
        test.FixtureTransport=[&](int actor,int token){
            if(actor==0) return delayed.GetFuture();
            Reply second;
            second.Actor=actor+1;second.Serial=token;second.Action={"drink",0};
            return MakeFulfilledPromise<Reply>(MoveTemp(second)).GetFuture();
        };
        for(int frame=0;frame<4;frame++){
            test.Next=0;
            test.advance(camp,true);
        }
        // Use the fixture's real delayed flight and a deterministic age across two draws.
        double start=test.Queued[0];
        auto entry=test.Measurement.sample(camp,test.Waiting,test.Queued,start+7.999);
        auto flight=test.Measurement.sample(camp,test.Waiting,test.Queued,start+8.02);
        if(entry.eligible!=3 || entry.age>=8 || flight.age<=8 || test.Age>=8) return false;
        bool ordered=test.Calls==limit && !camp.modelDecisions && test.Active==0;
        auto isolated=[](const Flight& job,int actor){
            return job.Active==actor && job.Snapshot.find("PRIVATE_ACTOR_"+std::to_string(actor+1))!=std::string::npos &&
                job.Snapshot.find("PRIVATE_ACTOR_"+std::to_string(2-actor))==std::string::npos;
        };
        bool privatePrompts=isolated(test,0) && test.Queue.Num()==limit-1 && (limit==1 || isolated(test.Queue[0],1));
        Reply first;
        first.Actor=1;first.Serial=test.Serial;first.Action={"drink",0};
        delayed.SetValue(MoveTemp(first));
        if(!privatePrompts){
            UE_LOG(LogTemp,Error,TEXT("Actor isolation failed at admission limit %d"),limit);
            return false;
        }
        if(!ordered){
            UE_LOG(LogTemp,Error,TEXT("Admission limit=%d sent=%d active=%d"),limit,test.Calls,test.Active);
            return false;
        }
        test.Next=0;
        test.advance(camp,true);
        if(camp.modelDecisions!=1 || test.Active!=1){
            UE_LOG(LogTemp,Error,TEXT("First application limit=%d decisions=%d active=%d"),limit,camp.modelDecisions,test.Active);
            return false;
        }
        test.advance(camp,true);
        if(camp.modelDecisions!=2 || test.Calls!=2){
            UE_LOG(LogTemp,Error,TEXT("Second application limit=%d decisions=%d calls=%d"),limit,camp.modelDecisions,test.Calls);
            return false;
        }
    }
    Storm village(731,false,4);
    village.settle();village.turns=0;village.leader=-1;
    village.beasts.clear();
    for(int actor:{2,3}){
        auto& scout=village.people[actor];
        scout.task=Walk;
        scout.pos={100.,double(actor)};
        village.destination[actor]={190.,double(actor)};
        scout.thirst=scout.hunger=scout.tired=.1;
        village.facing[actor]=0;
    }
    Council continuous;
    continuous.Locked=false;continuous.Global=TEXT("fixture");
    continuous.Models.Add(continuous.Global);
    continuous.Next=FPlatformTime::Seconds()+100;
    continuous.advance(village,true);
    village.beasts={{{107,2},Storm::Boar}};
    for(int actor:{2,3}) village.observe(village.people[actor]);
    TPromise<Reply> stall;
    continuous.FixtureTransport=[&](int actor,int token){
        if(actor==2) return stall.GetFuture();
        Reply routine;
        routine.Actor=actor+1;routine.Serial=token;routine.Action={"look",0};
        return MakeFulfilledPromise<Reply>(MoveTemp(routine)).GetFuture();
    };
    double witnessStartX=village.people[3].pos.x;
    double observer=village.people[2].pos.x;
    continuous.Measurement.sample(village,continuous.Waiting,continuous.Queued,FPlatformTime::Seconds());
    continuous.Next=0;
    continuous.advance(village,true);
    auto witnesses=continuous.Measurement.sample(village,continuous.Waiting,continuous.Queued,FPlatformTime::Seconds());
    if(witnesses.eligible!=15) return false;
    bool prioritized=continuous.Active==2 && continuous.Waiting[0] && continuous.Calls==1 &&
        !continuous.Waiting[3] && continuous.Arrivals==3;
    bool witnessed=village.time==2 && !village.tactical() && village.people[3].pos.x>witnessStartX &&
        village.people[2].pos.x==observer && village.seesThreat(village.people[3],village.beasts.front());
    village.beasts.clear();
    double start=village.people[3].pos.x;
    for(int tick=0;tick<30;++tick) continuous.advance(village,true);
    bool progressed=village.time>=30 && village.people[3].pos.x>start && continuous.Calls==1;
    stall.SetValue(Reply{});
    continuous.Next=0;
    continuous.advance(village,true);
    bool resumed=continuous.Calls==2 && (continuous.Active==0 || continuous.Active==1);
    if(!prioritized || !witnessed || !progressed || !resumed){
        UE_LOG(LogTemp,Error,TEXT("Continuous priority=%d witness=%d time=%d calls=%d"),int(prioritized),int(witnessed),village.time,continuous.Calls);
        return false;
    }
    UE_LOG(LogTemp,Display,TEXT("Shared threat calls=1, advancing scout %.1fm, resumed actor=%d at t=%d"),
        village.people[3].pos.x-start,continuous.Active,village.time);
    Storm encounter(731,false,1);
    encounter.settle();encounter.turns=0;
    encounter.beasts={{encounter.people[0].pos,Storm::Bear}};
    encounter.beginEncounter(0,0,-1);
    Council turns;
    turns.Strict=true;
    turns.Locked=false;turns.Global=TEXT("fixture");
    turns.Models.Add(turns.Global);
    TPromise<Reply> slow;
    turns.FixtureTransport=[&](int,int){return slow.GetFuture();};
    int before=encounter.time;
    bool held=!turns.advance(encounter,true) && turns.Calls==1 && encounter.stance.empty();
    for(int tick=0;tick<10;++tick)
        if(turns.advance(encounter,true) || !turns.Strict || turns.Calls!=1 ||
           encounter.time!=before || !encounter.stance.empty() || !turns.Waiting[0]) return false;
    turns.Measurement.sample(encounter,turns.Waiting,turns.Queued,turns.Sent);
    turns.Strict=false; // Resume continuous fallback after a genuine strict wait.
    turns.Queued[0]-=9;
    turns.Sent-=20;
    turns.advance(encounter,true);
    slow.SetValue(Reply{});
    auto expired=turns.Measurement.sample(encounter,turns.Waiting,turns.Queued,FPlatformTime::Seconds());
    if(expired.peak<9 || expired.age) return false;
    if(!held || turns.Failed!=1 || encounter.stance.empty() || encounter.time!=before){
        UE_LOG(LogTemp,Error,TEXT("Tactical timeout fixture / held=%d failures=%d"),int(held),turns.Failed);
        return false;
    }
    // Repeat the same single defender and timeout in continuous mode.
    auto single=encounter;
    single.interruptEncounter();
    single.beginEncounter(0,0,-1);
    single.people[0].hunger=single.people[0].thirst=single.people[0].tired=.1;
    Council local;
    local.Locked=false;local.Global=TEXT("fixture");
    local.Models.Add(local.Global);
    TPromise<Reply> late;
    Reply old;
    local.FixtureTransport=[&](int actor,int token){
        old.Actor=actor+1;old.Serial=token;old.Action={"guard",0};
        return late.GetFuture();
    };
    if(!local.advance(single,true) || single.time!=before+1 || local.Calls!=1 || !single.stance.empty()) return false;
    local.Sent-=20;
    local.advance(single,true);
    if(local.Failed!=1 || single.stance.empty() || single.time!=before+1 || local.Waiting[0]) return false;
    late.SetValue(MoveTemp(old));
    local.advance(single,true);
    if(single.modelDecisions || local.Calls!=1 || single.turnRound!=2 || single.time!=before+1) return false;

    Storm interrupted(731,false,1);
    interrupted.settle();interrupted.turns=0;
    Council stale;
    stale.Locked=false;stale.Global=TEXT("fixture");
    stale.Models.Add(stale.Global);
    TPromise<Reply> orphan;
    stale.FixtureTransport=[&](int,int){return orphan.GetFuture();};
    stale.advance(interrupted,true);
    interrupted.beasts={{interrupted.people[0].pos,Storm::Bear}};
    interrupted.beginEncounter(0,0,-1);
    stale.advance(interrupted,true);
    stale.Measurement.sample(interrupted,stale.Waiting,stale.Queued,FPlatformTime::Seconds());
    stale.Queued[0]-=9;
    stale.advance(interrupted,true);
    orphan.SetValue(Reply{});
    auto cancelled=stale.Measurement.sample(interrupted,stale.Waiting,stale.Queued,FPlatformTime::Seconds());
    if(cancelled.peak<9 || cancelled.age) return false;
    bool recovered=stale.Calls==1 && stale.Failed==1 && !interrupted.stance.empty();
    if(!recovered) UE_LOG(LogTemp,Error,TEXT("Tactical cancellation fixture calls=%d failures=%d"),stale.Calls,stale.Failed);
    // Deferred transport through real Council admission and answer processing.
    // The test advances game ticks; the provider is deliberately unresolved.
    enum class Outcome { Valid, Invalid, Displaced, Timeout, Missing, Restored, WallOnly };
    for(auto scenario:{Outcome::Valid,Outcome::Invalid,Outcome::Displaced,Outcome::Timeout,Outcome::Missing,Outcome::Restored,Outcome::WallOnly}){
        Storm live(731,false,2);
        live.settle();live.turns=0;live.leader=-1;
        live.people[0].pos={100.,0};
        live.people[1].pos={100.,20};
        live.people[0].task=Walk;
        live.destination[0]={190.,0};
        live.people[1].task=Walk;
        live.destination[1]={190.,20};
        for(auto& actor:live.people) actor.hunger=actor.thirst=actor.tired=.1;
        live.beasts={{{101,0},Storm::Bear}};
        live.beginEncounter(0,0,-1);
        Council pendingTurn;
        pendingTurn.Locked=false;
        pendingTurn.Global=TEXT("fixture");
        if(scenario!=Outcome::Missing) pendingTurn.Models.Add(pendingTurn.Global);
        TPromise<Reply> delayed;
        Reply answer;
        pendingTurn.FixtureTransport=[&](int actor,int serial){
            answer.Serial=serial;
            answer.Actor=actor+1;
            answer.Action={"guard",0};
            return delayed.GetFuture();
        };
        if(scenario==Outcome::WallOnly){
            // Keep production defaults and let the world pass the study cutoff
            // while the actual provider clock stays inside its local deadline.
            const int began=live.time;
            const auto& turn=pendingTurn.Schedule.turn;
            if(turn.limit!=0 || pendingTurn.Strict) return false;
            for(int tick=1;tick<=9;++tick){
                if(!pendingTurn.advance(live,true) || live.time!=began+tick || !pendingTurn.Waiting[0] ||
                   pendingTurn.Active!=0 || pendingTurn.Calls!=1 || pendingTurn.Arrivals!=1 ||
                   turn.start!=began || !turn.eligible(live) || turn.due(live) || live.modelDecisions ||
                   !live.stance.empty() || pendingTurn.Failed) return false;
            }
            if(live.people[1].pos.x<=100. || FPlatformTime::Seconds()-pendingTurn.Sent>=pendingTurn.Timeout) return false;
            delayed.SetValue(MoveTemp(answer));
            if(!pendingTurn.advance(live,true) || pendingTurn.Latency>=pendingTurn.Timeout ||
               pendingTurn.Waiting[0] || pendingTurn.Pending.IsValid() || pendingTurn.Calls!=1 ||
               pendingTurn.Completed!=1 || pendingTurn.Failed || live.modelDecisions!=1 ||
               live.turnRound!=2 || !live.stance.empty() || live.time!=began+9) return false;
            UE_LOG(LogTemp,Display,TEXT("Encounter wall deadlines PASS world_s=%d provider_age_s=%.6f provider_wall_s=%d calls=%d validated=%d"),
                live.time-began,pendingTurn.Latency,pendingTurn.Timeout,pendingTurn.Calls,live.modelDecisions);
            continue;
        }
        pendingTurn.Schedule.turn.limit=DecisionSchedule::Turn::CandidateLimit;
        auto admission=live.time;
        if(!pendingTurn.advance(live,true) || live.time!=admission+1 || live.turnActor()!=0 ||
           live.people[1].pos.x<=100. || live.people[0].pos.x!=100.) return false;
        // Missing models create an immediate, already-fulfilled denial. The
        // second pass consumes rules without charging another world second.
        bool missing=scenario==Outcome::Missing;
        if(!pendingTurn.advance(live,true) || live.time!=admission+(missing?1:2) || pendingTurn.Waiting[1] ||
           pendingTurn.Calls!=(missing?0:1)) return false;
        if(missing && (pendingTurn.Failed!=1 || live.stance.empty() || pendingTurn.Arrivals!=1)) return false;
        if(scenario==Outcome::Restored){
            if(!live.restore(live.snapshot())) return false;
            // Exercise identity rejection before the usual load-time invalidation.
            pendingTurn.Global.Empty();
        } else if(scenario==Outcome::Timeout){
            for(int tick=2;tick<DecisionSchedule::Turn::CandidateLimit;++tick)
                if(!pendingTurn.advance(live,true) || pendingTurn.Calls!=1 || !live.stance.empty()) return false;
        } else if(scenario==Outcome::Displaced) live.beasts[0].pos.x+=.25;
        else if(scenario==Outcome::Invalid) answer.Action={"drink",0};
        delayed.SetValue(MoveTemp(answer));
        if(!missing && !pendingTurn.advance(live,true)) return false;
        int expected=missing?0:1;
        if(pendingTurn.Calls!=expected || live.modelDecisions!=(scenario==Outcome::Valid?1:0) ||
           pendingTurn.Waiting[0] || live.beasts[0].opponent!=0) return false;
        if(scenario==Outcome::Valid){
            if(!live.stance.empty() || live.turnRound!=2) return false;
        } else if(live.stance.empty() || live.beasts[0].resolve!=6) return false;
        UE_LOG(LogTemp,Display,TEXT("Tactical fixture case=%d calls=%d actor=%d world_s=%d validated=%d rules=%d"),
            int(scenario),pendingTurn.Calls,live.combatant,live.time-admission,live.modelDecisions,int(!live.stance.empty()));
    }
    return recovered && handoffFixtures();
}
bool Council::advance(Storm& world,bool running){
    return update(world,running?Update::Step:Update::Poll);
}

void Council::serviceLocalQueue(Storm& world){
    update(world,Update::LocalQueue);
}

bool Council::update(Storm& world,Update mode){
    const bool running=mode==Update::Step;
    ensureSlots(world.size());
    double now=FPlatformTime::Seconds();
    Measurement.beforeUpdate(Waiting,Queued,now);
    Retired.RemoveAll([](const TFuture<Reply>& future){return future.IsReady();});
    promote();
    Timeout=requestTimeout(Pinned);
    Pacing=false;
    auto report=[&](int i,const FString& issue){
        FString line=FString::Printf(TEXT("t=%d  #%d  %s  /  %s  /  %.1fs  /  %s"),world.time,Serial,
            UTF8_TO_TCHAR(world.people[i].name.c_str()),*Pinned,now-Sent,*issue);
        if(Diagnostics.Num()>=100) Diagnostics.RemoveAt(0);
        Diagnostics.Add(line);
        UE_LOG(LogTemp,Display,TEXT("Model diagnostic: %s"),*line);
    };
    auto relevant=[&](int i){
        if(!world.member(i)) return false;
        if(Round>=0 && (!Schedule.turn.current(world) || Schedule.turn.actor!=i)) return false;
        if(ContextSession<0) return true;
        if(Round!=(world.tactical()?world.turnRound:-1)) return false;
        return world.session==ContextSession && world.talking()==Social &&
            (!Social || world.turn==ContextTurn) && world.inbox[i].sender==ContextSender &&
            (world.reconsider(i)==Reconsidering || (Round>=0 && !Strict)) &&
            (world.boundary(i) || (Preview && world.previewWalk(i)));
    };
    // Reject even a ready answer on the deadline tick, before it can commit.
    if(running && !Strict && Active>=0 && Round>=0 && Waiting[Active] && relevant(Active) &&
       (!Schedule.turn.eligible(world) || Schedule.turn.due(world) || now-Sent>=Timeout)){
        Expired=true;
        Waiting[Active]=false;
        Fallback[Active]=true;
        ++Failed;
        ++PerFailures[Active];
        report(Active,TEXT("Encounter changed or expired / rules fallback"));
    }
    if(Active>=0 && (!relevant(Active) || !Waiting[Active])){
        if(!Expired) report(Active,TEXT("Cancelled / situation changed"));
        Waiting[Active]=false;Correction[Active].clear();
        ++Serial;
        Active=-1;
        Preview=false;
    }
    bool travelling=Active>=0 && Preview && world.previewWalk(Active);
    if(Pending.IsValid() && Pending.IsReady() && !travelling && (running || Active<0)){
        auto answer=Pending.Get();
        // Every provider returns the issued serial even on failure. Zero carries no request identity.
        if(answer.Serial!=0 && answer.Serial!=Serial && TrackUsage && !OnlineRequest && !Strict && !Locked && !ForcedOffline){
            Next=FMath::Max(Next,now+.15);
        }
        if(TrackUsage && world.member(RequestActor)){
            world.usage.add(world.time/720,RequestActor,answer.Tokens,OnlineRequest,answer.Price);
            Tape.usage(world,RequestActor,answer.Tokens,OnlineRequest,answer.Price);
        }
        TrackUsage=false;
        if(answer.Actor>0) ++Completed;
        Pending=TFuture<Reply>();
        if(answer.Serial==Serial && !Locked && !ForcedOffline){
            if(Active<0){
                Models=answer.Models;
                Capacity=MoveTemp(answer.Capacity);
                Status=answer.Error.IsEmpty()?FString::Printf(TEXT("Found %d models"),Models.Num()):answer.Error;
                if(!ChooseExplicitly && !Models.IsEmpty() && !Models[0].StartsWith(TEXT("ChatGPT / ")) && Global.IsEmpty() && Pinned.IsEmpty()) Global=Models[0];
            } else {
                int i=Active;
                Latency=now-Sent;
                Tokens+=answer.Tokens;
                PerTokens[i]+=answer.Tokens;
                ResponseTime[i]=Latency;
                if(Expired || (!Strict && Latency>Timeout)) answer.Error=TEXT("Timeout");
                if(!Waiting[i] || effective(i)!=Pinned) answer.Error=TEXT("Superseded");
                // Movement, weather and normal need drift change the observation string.
                // Recheck the actual target and feasibility against the live menu.
                bool localTurn=Round>=0 && !Strict;
                bool live=!localTurn && (!Strict || Parallelism>1) && world.fireside && ContextSession>=0;
                if(answer.Error.IsEmpty() && answer.Actor==i+1){
                    if(!Storm::spokenAction(answer.Action) && !world.talking()) answer.Speech.Empty();
                    else if(answer.FallbackSpeech) answer.Speech=UTF8_TO_TCHAR(world.fallbackSpeech(i,answer.Action).c_str());
                    auto issue=world.speechIssue(i,answer.Action,TCHAR_TO_UTF8(*answer.Speech));
                    if(!issue.empty() && answer.RewrittenSpeech){
                        answer.Speech=UTF8_TO_TCHAR(world.fallbackSpeech(i,answer.Action).c_str());
                        issue=world.speechIssue(i,answer.Action,TCHAR_TO_UTF8(*answer.Speech));
                    }
                    if(localTurn && !issue.empty()) answer.Error=TEXT("Invalid encounter reply");
                    if(!localTurn && !issue.empty() && Correction[i].empty()){
                        Correction[i]=" | Revise your previous choice and wording. "+issue;
                        Status=TEXT("Checking facts / rephrasing");
                        Waiting[i]=false;Active=-1;Cursor=i;Next=now;
                        return false;
                    }
                    if(!issue.empty()){
                        // A second unsupported claim is withheld, never replaced with scripted dialogue.
                        if(world.meetingReply(i)){
                            answer.Error=TEXT("Direct reply failed validation / ")+FString(UTF8_TO_TCHAR(issue.c_str()));
                        }
                        answer.Speech.Empty();
                        if(world.exchange) answer.Action={"refuse",0};
                        else if(Storm::purpose(answer.Action.action)) answer.Action={"decline",0};
                        else if(Storm::suggestion(answer.Action.action) && world.turn) answer.Action.action="delegate";
                    }
                }
                Correction[i].clear();
                auto previousLines=world.transcript.size();
                if(answer.Error.IsEmpty() && answer.Actor==i+1 && world.commit(i,answer.Action,live?world.options(i):Snapshot,TCHAR_TO_UTF8(*answer.Speech),answer.Vote,answer.Feeling,TCHAR_TO_UTF8(*answer.Reason),TCHAR_TO_UTF8(*answer.ImpressionReason))){
                    FString summary=UTF8_TO_TCHAR(answer.Action.action.c_str());
                    if(answer.Action.action!="delegate" && !Storm::suggestion(answer.Action.action))
                        world.recordReflection(i,answer.Action.action,TCHAR_TO_UTF8(*answer.Reason));
                    if(!world.fireside) summary+=TEXT(" / ")+answer.Reason;
                    if(world.transcript.size()>previousLines && !world.transcript.back().words.empty())
                        summary+=TEXT(" / ")+FString(UTF8_TO_TCHAR(world.transcript.back().words.c_str()));
                    Tape.validated(world,i,answer.Action,TCHAR_TO_UTF8(*summary),TCHAR_TO_UTF8(*answer.Speech),Pinned.StartsWith(TEXT("ChatGPT / ")),answer.Vote,answer.Feeling,TCHAR_TO_UTF8(*answer.Reason),TCHAR_TO_UTF8(*answer.ImpressionReason));
                    world.decision(i,Pinned.StartsWith(TEXT("ChatGPT / "))?"ChatGPT":"Local",TCHAR_TO_UTF8(*summary));
                    Status=FString::Printf(TEXT("%s   %.2fs   %.1f tok/s"),*Pinned,Latency,answer.Throughput);
                    UE_LOG(LogTemp,Display,TEXT("Local validated #%d actor %d %s %s ctx=8192 %.1f tok/s %.2fs action=%s target=%d"),
                        Serial,i+1,*Pinned,*answer.Quant,answer.Throughput,Latency,UTF8_TO_TCHAR(answer.Action.action.c_str()),answer.Action.target);
                } else if(live && answer.Error.IsEmpty()){
                    Status=TEXT("Situation changed / reconsidering");
                } else if(!Expired){
                    ++Failed;
                    ++PerFailures[i];
                    Status=answer.Error.IsEmpty()?TEXT("Stale or infeasible"):answer.Error;
                    report(i,Status);
                    Fallback[i]=!Strict && Waiting[i];
                    ProviderPaused=Pinned.StartsWith(TEXT("ChatGPT / ")) && !answer.Error.IsEmpty();
                }
                Waiting[i]=false;
                Active=-1;
                if(OnlineRequest && !answer.Error.IsEmpty()){
                    // Stop new work until the player resumes after checking quota or connection.
                    Next=now+5.;
                } else if(!OnlineRequest) Next=now+(Strict && !answer.Error.IsEmpty()?1.:.15);
            }
        }
    }
    promote();
    if(mode==Update::Poll) return false;
    // Finish the one rejected turn before the UI pauses. The dispatch gate
    // below still forbids new remote work during the pause.
    if(ProviderPaused && (!running || Strict || world.turnActor()<0 || !Fallback[world.turnActor()])) return false;
    // Between steps the simulation still owns perception, admission, fallback
    // and reply application. Only look for work when a local slot can open.
    if(!running && (Strict || StepRequested || Locked || ForcedOffline || !Blocked ||
        Pending.IsValid() || !Retired.IsEmpty() || now<Next || Models.IsEmpty())) return false;
    // A routine wait can predate the encounter. Only a step can reserve its turn.
    if(!running && world.tactical() && (!Schedule.turn.eligible(world) || Schedule.turn.due(world))) return false;
    if(running){
        Blocked=0;
        Age=0;
        for(int i=0;i<world.size();i++) world.controlled[i]=world.member(i) && !effective(i).IsEmpty();
    }
    Storm::DeferredWitnesses deferred{};
    // Fractional frames may launch an already queued local choice. Only a
    // world step can publish deferrals or authorize rules for an actor.
    const bool limited=!Strict && world.allowance.limit>0;
    const bool exhausted=limited && world.allowance.exhausted(world.time);
    if(!running && exhausted) return false;
    auto account=[&](int i,bool sent){
        if(!limited) return;
        const bool recorded=world.accountRequest(i,sent);
        if(!recorded) UE_LOG(LogTemp,Fatal,TEXT("Invalid daily dispatch actor=%d at t=%d"),i,world.time);
        Tape.request(world,i,sent);
    };
    int next=-1;
    auto consider=[&](int i){
        if(Schedule.prefer(world,i,next,limited)) next=i;
    };
    if(!Locked && !ForcedOffline) Schedule.refresh(world,Strict);
    // Admit the planner first, even when parallel work or the rotating
    // scheduler would otherwise dispatch member prompts before its response.
    std::vector<int> reserved;
    if(!exhausted) for(int c=0;c<world.campCount();++c){
        int chair=world.council(c).leader;
        if(chair<0 || !world.controlled[chair] || Fallback[chair] || world.talking() ||
           world.tactical() || !Correction[chair].empty() || !world.boundary(chair)) continue;
        auto crew=world.workParty(chair);
        reserved.insert(reserved.end(),crew.begin(),crew.end());
    }
    const int first=limited?world.allowance.last+1:Cursor;
    for(int offset=0;offset<world.size();offset++){
        int i=(first+offset)%world.size();
        auto& p=world.people[i];

        bool preview=FixturePreview && !world.tactical() && world.previewWalk(i);
        if(running) Measurement.boundary(world,i);
        bool held=!Waiting[i] && !busy(i) && !Fallback[i] && Correction[i].empty() &&
            !world.urgent(p) && !world.reconsider(i) && world.inbox[i].sender<0 &&
            i!=world.councilFor(i).leader && std::find(reserved.begin(),reserved.end(),i)!=reserved.end();
        if(held) continue;
        if(world.controlled[i] && Schedule.deferred(world,i) && !busy(i) && !Fallback[i] && Correction[i].empty()){
            if(!running) continue;
            deferred[i]=true;
            Waiting[i]=false;
            continue;
        }
        if(!world.controlled[i] || (!world.boundary(i) && !preview)){
            if(!running) continue;
            Fallback[i]=false;Correction[i].clear();
            if(i==Active && Waiting[i]){
                ++Serial;
                Active=-1;
            }
            Waiting[i]=false;
            continue;
        }
        if(!running){
            // Rank newly urgent boundaries too. If one wins, leave it for
            // admission at the next step instead of sending a routine job.
            if(!Fallback[i] && !effective(i).IsEmpty() &&
               !(Waiting[i] && Schedule.queueExpired(world,now-Queued[i]))) consider(i);
            continue;
        }
        if(Schedule.admit(world,i,Waiting[i],Fallback[i])){
            Waiting[i]=true;
            ++Arrivals;
            Queued[i]=now;
            WaitStart[i]=world.time;
            world.observe(p);
        }
        // Keep the last flight alive. All other admitted actors get a
        // rules decision on this tick, including the reserved encounter turn.
        if(exhausted && Waiting[i] && !busy(i)){
            account(i,false);
            Waiting[i]=false;
            Fallback[i]=true;
            Correction[i].clear();
            Status=TEXT("Daily calls used / rules until tomorrow");
        }
        if(world.tactical() && Waiting[i] && !Strict &&
           (!Schedule.turn.eligible(world) || Schedule.turn.due(world))){
            Waiting[i]=false;
            Fallback[i]=true;
            Status=TEXT("Encounter unavailable / rules fallback");
            ++Failed;
            ++PerFailures[i];
        }
        // A cancelled worker still occupies its slot. Only unissued work can
        // fall back here. Flights keep their provider deadlines and usage accounting.
        if(Waiting[i] && !Strict && !busy(i) && Schedule.queueExpired(world,now-Queued[i])){
            Waiting[i]=false;
            Fallback[i]=true;
            Status=TEXT("Queue timeout / rules fallback");
            ++Failed;
            ++PerFailures[i];
        }
        if(Waiting[i] && i==Active && !Strict && now-Sent>=Timeout){
            if(Active==i) Expired=true;
            Waiting[i]=false;
            Fallback[i]=true;
            Status=TEXT("Timeout / rules fallback");
            report(i,Status);
            ++Failed;
            ++PerFailures[i];
        }
        if(!Waiting[i]) continue;
        // Give other workers a short head start, but don't starve the queue during slow inference.
        if(!preview && world.time-WaitStart[i]>=8) Pacing=true;
        Age=FMath::Max(Age,now-Queued[i]);
        ++Blocked;
        if(busy(i)) continue;
        consider(i);
    }
    if(!ProviderPaused && next>=0 && Retired.IsEmpty() && now>=Next){
        auto model=effective(next);
        bool online=model.StartsWith(TEXT("ChatGPT / "));
        if(!running && (!Waiting[next] || online || !Models.Contains(model))) return false;
        bool full=Pending.IsValid() && (Active<0 || !OnlineRequest || !online || Queue.Num()+1>=Parallelism ||
            world.tactical() || world.talking());
        if(!full){
            Flight job;
            job.Round=world.tactical()?world.turnRound:-1;
            job.Active=next;
            Cursor=(next+1)%world.size();
            job.Pinned=model;
            job.Sent=now;
            job.Expired=false;
            job.ContextSession=world.session;job.ContextTurn=world.turn;job.ContextSender=world.inbox[next].sender;
            job.Reconsidering=world.reconsider(next);job.Social=world.talking();job.Preview=FixturePreview && !world.tactical() && world.previewWalk(next);
            job.Snapshot=world.options(next,job.Preview);
            int token=job.Serial=++Issued;
            if(!Models.Contains(model)){
                Reply denied;
                denied.Serial=token;
                denied.Error=TEXT("Model unavailable / refresh installed models");
                job.Pending=MakeFulfilledPromise<Reply>(MoveTemp(denied)).GetFuture();
            } else {
                account(next,true);
                ++Calls;
                ++PerCalls[next];
                Schedule.dispatched(next);
                job.TrackUsage=true;job.RequestActor=next;
                job.OnlineRequest=model.StartsWith(TEXT("ChatGPT / "));
                if(online && Parallelism>1) Next=now+.25;
                if(FixtureTransport) job.Pending=FixtureTransport(next,token);
                else job.Pending=Async(EAsyncExecution::ThreadPool,[model,next,token,deadline=job.Sent+requestTimeout(model),budget=budgetFor(next),data=job.Snapshot+Correction[next],roster=world.decisionRoster(next,job.Preview)]{
                    auto answer=invoke(model,roster.self,token,budget,data,roster.shown,int(roster.local.size()),deadline);
                    if(answer.Actor!=roster.self || !answer.Error.IsEmpty()) return answer;
                    auto match=std::find(roster.shown.begin(),roster.shown.end(),answer.Action);
                    if(match==roster.shown.end()){
                        answer.Error=TEXT("Invalid local choice");
                        return answer;
                    }
                    answer.Actor=next+1;
                    answer.Action=roster.internal[match-roster.shown.begin()];
                    answer.Vote=roster.ballot(answer.Vote);
                    answer.Feeling=roster.impression(answer.Feeling);
                    return answer;
                });
            }
            Queue.Add(MoveTemp(job));
            promote();
        }
    }
    if(!running) return false;
    // Pace only when everyone is waiting. Unrelated work still gets a tick.
    Pacing=Pacing && Blocked==world.population();
    if(Pacing && !world.tactical()) return false;
    if((Strict || (world.talking() && world.listener<0)) && Blocked) return false;
    for(int i=0;i<world.size();i++){
        world.waiting[i]=Waiting[i];
        world.fallback[i]=Fallback[i];
        Fallback[i]=false;
    }
    StepRequested=false;
    Tape.step(world,deferred);
    if(UnreservedTrace && FixtureTransport && world.tactical() && Blocked) world.advanceWorld(deferred,{});
    else world.step(deferred);
    return true;
}
}
