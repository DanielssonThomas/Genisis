#include "Council.h"
#include "Async/Async.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace Clearing {
void Council::invalidate(Storm& world){
    ++Serial;
    TrackUsage=false;
    Snapshot.clear();
    ContextSession=-1;Preview=false;
    ProviderPaused=false;
    StepRequested=false;
    Active=-1;
    Blocked=0;
    for(int i=0;i<30;i++){
        world.controlled[i]=Waiting[i]=Fallback[i]=false;
        Queued[i]=0;Correction[i].clear();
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
void Council::scan(bool includeSubscription,bool manualSelection){
    if(ForcedOffline || Locked || Pending.IsValid() || Active>=0) return;
    ChooseExplicitly=manualSelection;
    Models.Empty();
    Capacity.Empty();
    Status=TEXT("Checking cloud lock and installed GGUF files...");
    int token=++Serial;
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
    // A completed walking preview waits for arrival, and a new conversation supersedes it.
    for(int test=0;test<2;test++){
        Storm walking(731,false,2);
        walking.settle();walking.turns=0;
        walking.people[0].pos={0,0};walking.people[1].pos={0,2};
        walking.people[0].task=Walk;walking.destination[0]={3,0};
        Council live;
        live.Locked=false;live.Global=live.Pinned=TEXT("fixture");
        live.Serial=9;live.Active=0;live.Waiting[0]=live.Preview=true;
        live.ContextSession=walking.session;
        live.Queued[0]=live.Sent=FPlatformTime::Seconds();
        live.Next=live.Sent+100;
        live.Snapshot=walking.options(0,true);
        Reply preview;
        preview.Actor=1;preview.Serial=9;preview.Action={"look",1};
        live.Pending=MakeFulfilledPromise<Reply>(MoveTemp(preview)).GetFuture();
        if(!live.advance(walking,true) || walking.time!=1 || walking.people[0].pos.x<=0 || walking.modelDecisions) return false;
        if(test){
            walking.speak(1,{"ask",1},"Where can I find wood?");
            live.advance(walking,true);
            if(walking.modelDecisions || live.Active>=0) return false;
            while(walking.hold) walking.step();
            int before=walking.time;
            if(!live.advance(walking,true) || walking.time!=before+1 || walking.speaker()!=0) return false;
        } else {
            for(int t=0;t<10 && !walking.modelDecisions;t++) live.advance(walking,true);
            if(walking.modelDecisions!=1 || walking.people[0].pos.distance({3,0})>.15) return false;
        }
    }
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
bool Council::advance(Storm& world,bool running){
    double now=FPlatformTime::Seconds();
    Timeout=Pinned.StartsWith(TEXT("Hermes / "))?150:Pinned.StartsWith(TEXT("ChatGPT / "))?100:12;
    Pacing=false;
    auto report=[&](int i,const FString& issue){
        FString line=FString::Printf(TEXT("t=%d  #%d  %s  /  %s  /  %.1fs  /  %s"),world.time,Serial,
            UTF8_TO_TCHAR(world.people[i].name.c_str()),*Pinned,now-Sent,*issue);
        if(Diagnostics.Num()>=100) Diagnostics.RemoveAt(0);
        Diagnostics.Add(line);
        UE_LOG(LogTemp,Display,TEXT("Model diagnostic: %s"),*line);
    };
    auto relevant=[&](int i){
        if(ContextSession<0) return true;
        return world.session==ContextSession && world.talking()==Social &&
            (!Social || world.turn==ContextTurn) && world.inbox[i].sender==ContextSender &&
            world.reconsider(i)==Reconsidering && (world.boundary(i) || (Preview && world.previewWalk(i)));
    };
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
        if(TrackUsage && RequestActor<world.size()){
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
                bool live=!Strict && world.fireside && ContextSession>=0;
                if(answer.Error.IsEmpty() && answer.Actor==i+1){
                    if(!Storm::spokenAction(answer.Action) && !world.talking()) answer.Speech.Empty();
                    auto issue=world.speechIssue(i,answer.Action,TCHAR_TO_UTF8(*answer.Speech));
                    if(!issue.empty() && Correction[i].empty()){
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
                Next=now+(Strict && !answer.Error.IsEmpty()?1.:.15);
            }
        }
    }
    if(!running || ProviderPaused) return false;
    Blocked=0;
    Age=0;
    int next=-1;
    for(int i=0;i<world.size();i++) world.controlled[i]=!effective(i).IsEmpty();
    for(int offset=0;offset<world.size();offset++){
        int i=(Cursor+offset)%world.size();
        auto& p=world.people[i];

        bool preview=!Strict && world.previewWalk(i);
        if(!world.controlled[i] || (!world.boundary(i) && !preview)){
            Fallback[i]=false;Correction[i].clear();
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
            WaitStart[i]=world.time;
            world.observe(p);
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
        if(next<0 || (!preview && world.previewWalk(next))) next=i;
    }
    if(next>=0 && !Pending.IsValid() && now>=Next){
        Active=next;
        Cursor=(next+1)%world.size();
        auto model=effective(next);
        Pinned=model;
        Sent=now;
        Expired=false;
        ContextSession=world.session;ContextTurn=world.turn;ContextSender=world.inbox[next].sender;
        Reconsidering=world.reconsider(next);Social=world.talking();Preview=!Strict && world.previewWalk(next);
        Snapshot=world.options(next,Preview);
        int token=++Serial;
        if(!Models.Contains(model)){
            Reply denied;
            denied.Serial=token;
            denied.Error=TEXT("Model unavailable / refresh installed models");
            Pending=MakeFulfilledPromise<Reply>(MoveTemp(denied)).GetFuture();
        } else {
            ++Calls;
            ++PerCalls[next];
            TrackUsage=true;RequestActor=next;
            OnlineRequest=model.StartsWith(TEXT("ChatGPT / "));
            Pending=Async(EAsyncExecution::ThreadPool,[model,next,token,budget=budgetFor(next),data=Snapshot+Correction[next],choices=world.menu(next,Preview),population=world.size()]{
                return invoke(model,next+1,token,budget,data,choices,population);
            });
        }
    }
    if(Pacing && !(Active>=0 && Preview && world.previewWalk(Active))) return false;
    if((Strict || (world.talking() && world.listener<0)) && Blocked) return false;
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
