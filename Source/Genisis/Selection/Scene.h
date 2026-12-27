#pragma once
#include "Target.h"
#include "CoreMinimal.h"
#include "../Watershed.h"

class UInstancedStaticMeshComponent;
class USkeletalMeshComponent;
class UStaticMeshComponent;
namespace Picking {
inline uint32 GetTypeHash(Target key){
    return HashCombineFast(uint32(key.index),uint32(key.kind)+uint32(key.part)*16);
}
struct Piece {
    UInstancedStaticMeshComponent* batch;
    int slot;
};
struct Tree {
    Piece piece;
    Clearing::Point spot;
};
struct Scene {
    TMap<Target,Piece> trunks;
    TArray<Tree> woods;
    TMap<FIntPoint,int> woodId;
    static FIntPoint coordinate(Clearing::Point p){
        return {int(FMath::RoundToInt(100*p.x)),int(FMath::RoundToInt(100*p.y))};
    }
    TArray<Piece> sources[4];
    TArray<FIntPoint> stocks;
    TArray<int> animals,boots,tools;
    TArray<Target> poles;
    TArray<TPair<int,Piece>> handheld;
    TArray<TWeakObjectPtr<UPrimitiveComponent>> marked;
    TArray<UStaticMeshComponent*> masks;
};
}
