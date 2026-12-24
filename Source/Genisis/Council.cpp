#include "Council.h"
#include "Async/Async.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace Clearing {
void Council::invalidate(Storm& world){
    ++Serial;
    StepRequested=false;
    Active=-1;
    Blocked=0;
    for(int i=0;i<30;i++){
        world.controlled[i]=Waiting[i]=Fallback[i]=false;
        Queued[i]=0;
    }
}
void Council::settings(bool save){
    FString path=FPaths::ProjectSavedDir()/TEXT("Experiment.txt");
    TArray<FString> rows;
    if(save){
        rows={Global,Strict?TEXT("strict"):TEXT("continuous"),FString::FromInt(Effort),FString::FromInt(PresetSize)};
        for(auto& id:Override) rows.Add(id);
        for(int budget:Budget) rows.Add(FString::FromInt(budget));
        Status=FFileHelper::SaveStringArrayToFile(rows,*path)?TEXT("Experiment saved"):TEXT("Save failed");
        return;
    }
    PresetSize=0;
    if(!FFileHelper::LoadFileToStringArray(rows,*path) || rows.Num()!=64) return;
    for(int j=0;j<34;j++){
        if(j==1 || j==2 || j==3 || rows[j].IsEmpty() || (j>=4 && rows[j]==TEXT("*"))) continue;
        if(!Models.Contains(rows[j])){Status=TEXT("Preset requires installed ID: ")+rows[j];return;}
    }
    Global=rows[0];Strict=rows[1]==TEXT("strict");Effort=rows[2]==TEXT("1");
    PresetSize=FMath::Clamp(FCString::Atoi(*rows[3]),1,30);
    for(int i=0;i<30;i++){
        Override[i]=rows[4+i];
        Budget[i]=FMath::Clamp(FCString::Atoi(*rows[34+i]),-1,1);
    }
    Status=TEXT("Experiment loaded / check offline lock");
}
void Council::scan(){
    if(ForcedOffline || Locked || Pending.IsValid() || Active>=0) return;
    Models.Empty();
    Status=TEXT("Checking cloud lock and installed GGUF files...");
    int token=++Serial;
    Pending=Async(EAsyncExecution::ThreadPool,[token]{return invoke({},0,token,0,{});});
}
// Completed futures exercise the real validation / scheduling path without transport.
bool Council::fixtures(){
    Storm a(731,false,8);
    a.observe(a.people[0]);
    a.people[1].remember("PRIVATE_SENTINEL");
    auto data=a.options(0);
    if(data.find("PRIVATE_SENTINEL")!=std::string::npos) return false;
    auto menu=a.menu(0);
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
    Storm locked(731,false,30);
    Council offline;
    offline.Global=offline.Override[0]=TEXT("fixture");
    offline.Models.Add(TEXT("fixture"));
    offline.Strict=true;
    for(int t=0;t<720;t++) if(!offline.advance(locked,true) || offline.Calls || offline.Blocked) return false;
    return locked.time==720 && locked.modelDecisions==0 && locked.decisions>0;
}
bool Council::advance(Storm& world,bool running){
    double now=FPlatformTime::Seconds();
    if(Pending.IsValid() && Pending.IsReady() && (running || Active<0)){
        auto answer=Pending.Get();
        if(answer.Actor>0) ++Completed;
        Pending=TFuture<Reply>();
        if(answer.Serial==Serial && !Locked && !ForcedOffline){
            if(Active<0){
                Models=answer.Models;
                Status=answer.Error.IsEmpty()?FString::Printf(TEXT("Connected / %d installed"),Models.Num()):answer.Error;
                if(!Models.IsEmpty() && Global.IsEmpty() && Pinned.IsEmpty()) Global=Models[0];
            } else {
                int i=Active;
                Latency=now-Sent;
                Tokens+=answer.Tokens;
                PerTokens[i]+=answer.Tokens;
                ResponseTime[i]=Latency;
                if(Expired || (!Strict && (Latency>Timeout || now-Queued[i]>Timeout))) answer.Error=TEXT("Timeout");
                if(!Waiting[i] || effective(i)!=Pinned) answer.Error=TEXT("Superseded");
                if(answer.Error.IsEmpty() && answer.Actor==i+1 && world.commit(i,answer.Action,Snapshot)){
                    FString summary=UTF8_TO_TCHAR(answer.Action.action.c_str());
                    summary+=TEXT(" / ")+answer.Reason;
                    if(!answer.Speech.IsEmpty()) summary+=TEXT(" / ")+answer.Speech;
                    Tape.validated(world,i,answer.Action,TCHAR_TO_UTF8(*summary));
                    world.decision(i,"Local",TCHAR_TO_UTF8(*summary));
                    Status=FString::Printf(TEXT("%s   %.2fs   %.1f tok/s"),*Pinned,Latency,answer.Throughput);
                    UE_LOG(LogTemp,Display,TEXT("Local validated #%d actor %d %s %s ctx=2048 %.1f tok/s %.2fs action=%s target=%d"),
                        Serial,i+1,*Pinned,*answer.Quant,answer.Throughput,Latency,UTF8_TO_TCHAR(answer.Action.action.c_str()),answer.Action.target);
                } else if(!Expired){
                    ++Failed;
                    ++PerFailures[i];
                    Status=answer.Error.IsEmpty()?TEXT("Stale or infeasible"):answer.Error;
                    Fallback[i]=!Strict && Waiting[i];
                }
                Waiting[i]=false;
                Active=-1;
                Next=now+(Strict && !answer.Error.IsEmpty()?1.:.15);
            }
        }
    }
    if(!running) return false;
    Blocked=0;
    Age=0;
    int next=-1;
    for(int i=0;i<world.size();i++) world.controlled[i]=!effective(i).IsEmpty();
    for(int offset=0;offset<world.size();offset++){
        int i=(Cursor+offset)%world.size();
        auto& p=world.people[i];

        if(!world.controlled[i] || !world.boundary(i)){
            Fallback[i]=false;
            if(i==Active && Waiting[i]){
                ++Serial;
                Active=-1;
            }
            Waiting[i]=false;
            continue;
        }
        if(!Waiting[i] && !Fallback[i]){
            Waiting[i]=true;
            ++Arrivals;
            Queued[i]=now;
            world.observe(p);
        }
        if(Waiting[i] && !Strict && now-Queued[i]>=Timeout){
            if(Active==i) Expired=true;
            Waiting[i]=false;
            Fallback[i]=true;
            Status=TEXT("Timeout / rules fallback");
            ++Failed;
            ++PerFailures[i];
        }
        if(!Waiting[i]) continue;
        Age=FMath::Max(Age,now-Queued[i]);
        ++Blocked;
        if(next<0) next=i;
    }
    if(next>=0 && !Pending.IsValid() && now>=Next){
        Active=next;
        Cursor=(next+1)%world.size();
        auto model=effective(next);
        if(Pinned.IsEmpty() && Models.Contains(model)) Pinned=model;
        Sent=now;
        Expired=false;
        Snapshot=world.options(next);
        int token=++Serial;
        if(model!=Pinned || !Models.Contains(model)){
            Reply denied;
            denied.Serial=token;
            denied.Error=TEXT("One resident model per run / change global or reset overrides");
            Pending=MakeFulfilledPromise<Reply>(MoveTemp(denied)).GetFuture();
        } else {
            ++Calls;
            ++PerCalls[next];
            Pending=Async(EAsyncExecution::ThreadPool,[model,next,token,budget=budgetFor(next),data=Snapshot,choices=world.menu(next)]{
                return invoke(model,next+1,token,budget,data,choices);
            });
        }
    }
    if(Strict && Blocked) return false;
    for(int i=0;i<world.size();i++){
        world.waiting[i]=Waiting[i];
        world.fallback[i]=Fallback[i];
        Fallback[i]=false;
    }
    StepRequested=false;
    Tape.step(world);
    world.step();
    return true;
}
}
