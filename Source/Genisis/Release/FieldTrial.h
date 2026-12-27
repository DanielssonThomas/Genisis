#pragma once
#include "CoreMinimal.h"
#include <string>

// Presentation counters are deliberately outside the journal and the decision layer.
struct FPresentationCosts {
    double Actors=0,Wildlife=0,Buildings=0;
};
struct FFieldTrial {
    enum class EView { Village,Close,Overview,Travel };
    EView Camera=EView::Village;
    int Seconds=30,Warmup=6,Loads=0;
    int ResidentMiB=0,FreeMiB=0,VideoMiB=-1,VideoFreeMiB=-1;
    double Start=0,Ready=0,Base=0,Previous=0,NextMemory=0,Visual=0;
    int64 EpochMs=0;
    int Components=0;
    bool Local=false;
    int AlbumFrame=-1;
    std::string Before;
    FPresentationCosts Costs;
    FDelegateHandle LoadHandle;
    FString Buffer;
};
