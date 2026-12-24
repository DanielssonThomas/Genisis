#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Storm.h"
#include "Grove.generated.h"

class UInstancedStaticMeshComponent;
class UDirectionalLightComponent;
class UExponentialHeightFogComponent;

UCLASS()
class AGrove : public AActor
{
    GENERATED_BODY()
    TMap<FName,UInstancedStaticMeshComponent*> Batches;
    UDirectionalLightComponent* Sun=nullptr;
    UExponentialHeightFogComponent* Mist=nullptr;
    FVector Last[8]{};
    double Heading[8]{};
    int Stage[8]{};
    int LastTime=-1;
    double Clock=0;
    struct Canopy {
        UInstancedStaticMeshComponent* Mesh;
        int32 Index;
        FTransform Pose;
        bool Hidden=false;
    };
    TArray<Canopy> Trees;
    FVector PreviousEye=FVector::ZeroVector;
    void Landscape(const Clearing::Storm& S);
    void Shelter(int Index,int Phase,FVector Origin);
public:
    AGrove();
    FVector Character(int index) const {return Last[index]+FVector(0,0,85);}
    void Create(const Clearing::Storm& S);
    void ClearSight(FVector Eye,FVector Aim);
    void Sync(const Clearing::Storm& S,double Delta,FVector Target);
    static FVector Ground(Clearing::Point P);
    static double Height(double X,double Y);
};
