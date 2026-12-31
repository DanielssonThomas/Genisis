#pragma once
#include "CoreMinimal.h"
#include "Products.h"

// The catalogue owns species names. Body, crop and cut wood use the same
// ground pivot so swapping the mesh preserves both picking and the mask.
namespace Orchard {
inline FString path(Clearing::PlantSpecies id,const TCHAR* suffix){
    FString name=UTF8_TO_TCHAR(Clearing::plantSpec(id).name);
    name+=suffix;
    return FString::Printf(TEXT("/Game/Art/Ecology/%s.%s"),*name,*name);
}
}
