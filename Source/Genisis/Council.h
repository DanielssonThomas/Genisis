#pragma once
#include "CoreMinimal.h"
#include "Async/Future.h"
#include "Storm.h"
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
    double Available=0,Total=0;
    static GpuCapacity sample();
};
struct Reply {
    TMap<FString,ModelCapacity> Capacity;
    TArray<FString> Models;
    FString Error,Reason,Speech,Quant,ImpressionReason;
    int Vote=0,Feeling=0;
    Storm::Choice Action;
    int Actor=0,Serial=0,Tokens=0,Generated=0;
    double Price=-1;
    double Duration=0,Throughput=0;
};
struct Council {
    // Empty = rules, "*" = inherit. Local IDs must be installed and verified.
    Replay Tape;
    FString Global;
    TMap<FString,ModelCapacity> Capacity;
    TArray<FString> Models;
    FString Override[30],Status=TEXT("Rules only   /   M to discover local models"),Pinned;
    bool ChooseExplicitly=false,ProviderPaused=false;
    bool Locked=true,Strict=false,ForcedOffline=false;
    int Effort=0,Timeout=12,PresetSize=0;
    int Budget[30];
    int PerCalls[30]{},PerFailures[30]{},PerTokens[30]{};
    double ResponseTime[30]{};
    TFuture<Reply> Pending;
    std::string Snapshot;
    std::string Correction[30];
    int ContextSession=-1,ContextTurn=0,ContextSender=-1;
    bool Preview=false,Social=false,Reconsidering=false;
    bool StepRequested=false;
    bool Waiting[30]{},Fallback[30]{};
    TArray<FString> Diagnostics;
    int WaitStart[30]{};
    bool Pacing=false;
    int Arrivals=0,Completed=0;
    int Serial=0,Active=-1,Cursor=0,Calls=0,Failed=0,Tokens=0,Blocked=0;
    double Sent=0,Next=0,Latency=0,Age=0;
    double Queued[30]{};
    bool Expired=false,TrackUsage=false,OnlineRequest=false;
    int RequestActor=0;
    Council(){
        for(auto& id:Override) id=TEXT("*");
        for(int& budget:Budget) budget=-1;
    }
    int budgetFor(int i) const {return Budget[i]<0?Effort:Budget[i];}
    FString effective(int i) const {
        return (ForcedOffline||Locked)?FString():(Override[i]==TEXT("*")?Global:Override[i]);
    }
    void invalidate(Storm& world);
    void scan(bool includeSubscription=false,bool manualSelection=false);
    static Reply discover(int token);
    bool advance(Storm& world,bool running);
    void settings(bool save);
    static Reply decode(Reply result,const FString& value,int actor,int serial,const std::vector<Storm::Choice>& menu={});
    static bool fixtures();
    static Reply invoke(FString model,int actor,int serial,int effort,std::string personal,std::vector<Storm::Choice> menu={},int population=0);
};
}
