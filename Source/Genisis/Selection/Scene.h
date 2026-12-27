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
// The picking ray and the follow camera must agree about low branches.
// The trunk is vertical. The crown follows the orientation of the species mesh.
struct TreeVolume {
    FVector center,extent;
    bool obscures(FVector eye,FVector body,const FQuat& rotation) const {
        const auto radius=extent+FVector(32); // allow a shoulder on either side
        const auto a=rotation.UnrotateVector(eye-center)/radius;
        const auto b=rotation.UnrotateVector(body-center)/radius;
        return FMath::PointDistToSegmentSquared(FVector::ZeroVector,a,b)<1.;
    }
};
struct TreeShape {
    TreeVolume trunk,crown;
    TreeShape(const FTransform& pose,const FBoxSphereBounds& bounds){
        const auto size=bounds.BoxExtent*pose.GetScale3D().GetAbs();
        trunk={pose.GetLocation()+FVector(0,0,size.Z*.58),{24,24,size.Z*.68}};
        crown={pose.TransformPosition(bounds.Origin)+FVector(0,0,size.Z*.32),
            (size*FVector(.85,.85,.67)).ComponentMax(FVector(5))};
    }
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
