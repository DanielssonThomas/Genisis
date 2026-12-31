#pragma once
#include "CoreMinimal.h"
#include "Async/Future.h"
#include "Decision/Scheduling.h"
#include "Decision/Measurement.h"
#include "Storage/Replay.h"

namespace Clearing {
struct ModelCapacity {
    // One resident GGUF, 8K context. Allow an FP16 KV cache at 32 layers
    // and 1024 KV channels plus 1 GiB for compute buffers and the runtime.
    static constexpr int Context=8192;
    static constexpr double GiB=1073741824.;
    double Weights=0;
    FString Quant;
    double estimate() const {
        if(Weights<=0 || Quant.IsEmpty()) return 0;
        return Weights/GiB+Context*32.*1024*2*2/GiB+1;
    }
};
struct GpuCapacity {
    double Available=0,Total=0,Used=0;
    static GpuCapacity sample();
};
struct Reply {
    TMap<FString,ModelCapacity> Capacity;
    TArray<FString> Models;
    FString Error,Reason,Speech,Quant,ImpressionReason;
    int Vote=0,Feeling=0;
    Storm::Choice Action;
    int Actor=0,Serial=0,Tokens=0;
    double Price=-1;
    double Duration=0,Throughput=0;
    bool FallbackSpeech=false,RewrittenSpeech=false;
};
struct Flight {
    TFuture<Reply> Pending;
    std::string Snapshot;

    int ContextSession=-1,ContextTurn=0,ContextSender=-1;
    bool Preview=false,Social=false,Reconsidering=false;
    FString Pinned;
    int Active=-1,Serial=0,RequestActor=0,Round=-1;
    double Sent=0;
    bool Expired=false,TrackUsage=false,OnlineRequest=false;
};
struct Council : Flight {
    // Empty = rules, "*" = inherit. Local IDs must be installed and verified.
    Replay Tape;
    FString Global;
    TMap<FString,ModelCapacity> Capacity;
    TArray<FString> Models;
    std::vector<FString> Override;
    FString Status=TEXT("Rules only   /   M to discover local models");
    bool ChooseExplicitly=false,ProviderPaused=false;
    bool Locked=true,Strict=false,ForcedOffline=false;
    int Effort=0,Timeout=12,PresetSize=0;
    std::vector<int> Budget;
    std::vector<int> PerCalls,PerFailures,PerTokens;
    std::vector<double> ResponseTime;
    int Parallelism=1,Issued=0;
    TArray<Flight> Queue;
    TArray<TFuture<Reply>> Retired;
    bool busy(int i) const {
        return Active==i || Queue.ContainsByPredicate([i](const Flight& job){return job.Active==i;});
    }
    void promote();
    std::vector<std::string> Correction;
    bool StepRequested=false;
    std::vector<bool> Waiting,Fallback;
    TArray<FString> Diagnostics;
    DecisionSchedule Schedule;
    RouteMeasurement Measurement;
    std::vector<int> WaitStart;
    bool Pacing=false;
    int Arrivals=0,Completed=0;
    int Cursor=0,Calls=0,Failed=0,Tokens=0,Blocked=0;
    int OpeningLimit=0; // New worlds only. Checkpoints own their own continuous policy.
    double Next=0,Latency=0,Age=0;
    std::vector<double> Queued;
    Council(){ensureSlots(PublicPopulation);}
    void ensureSlots(int count){
        if(count<=int(Override.size())) return;
        Override.resize(count,TEXT("*"));
        Budget.resize(count,-1);
        PerCalls.resize(count);
        PerFailures.resize(count);
        PerTokens.resize(count);
        ResponseTime.resize(count);
        Correction.resize(count);
        Waiting.resize(count);
        Fallback.resize(count);
        WaitStart.resize(count);
        Queued.resize(count);
    }
    int budgetFor(int i) const {return Budget[i]<0?Effort:Budget[i];}
    FString effective(int i) const {
        return (ForcedOffline||Locked)?FString():(Override[i]==TEXT("*")?Global:Override[i]);
    }
    void invalidate(Storm& world);
    void scan(bool includeSubscription=false,bool manualSelection=false);
    static Reply discover(int token);
    bool advance(Storm& world,bool running);
    void serviceLocalQueue(Storm& world);
    void settings(bool save,bool setup=false);
    static Reply decode(Reply result,const FString& value,int actor,int serial,const std::vector<Storm::Choice>& menu={});
    static bool fixtures();
    static bool queuedFixture(Storm& world,Council& test);
private:
    enum class Update { Poll, LocalQueue, Step };
    bool update(Storm& world,Update mode);
    // Only the built-in fixture supplies a transport. All paths share admission and validation.
    TFunction<TFuture<Reply>(int,int)> FixtureTransport;
    bool FixturePreview=false;
    bool UnreservedTrace=false;
    static bool encounterStudy();
    static bool walkingFixtures();
    static bool schedulingFixtures();
    static bool allowanceFixtures();
    static bool handoffFixtures();
    static bool groupFixture();
public:
    static Reply invoke(FString model,int actor,int serial,int effort,std::string personal,std::vector<Storm::Choice> menu={},int population=0,double deadline=0);
};
}
