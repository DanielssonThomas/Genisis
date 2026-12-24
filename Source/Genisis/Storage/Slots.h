#pragma once
#include "CoreMinimal.h"
#include <string>

namespace Clearing {
// The packed world contains all authoritative personal state. Sibling text files
// are human-readable exports of that same generation, never mixed into a load.
struct Slots {
    FString Base;
    bool Automatic=false;
    FString path(int index) const;
    int count() const {return Automatic?3:2;}
    int newest() const;
    int next() const {return (newest()+1)%count();}
    static bool promote(const FString& Staging,const FString& Directory);
    static bool replace(const FString& path,const TArray<uint8>& bytes);
    bool publish(int index,const std::string& raw) const;
    bool unpack(int index,std::string& raw) const;
};
}
