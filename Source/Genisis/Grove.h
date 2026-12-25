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
    FVector Last[30]{},From[30]{};
    double Blend=1;
    double Heading[30]{};
    int Stage[30]{};
    decltype(Clearing::Storm::explored) Chart;
    int LastTime=-1;
    double Clock=0,Deferred=0;
    int StockRevision=-1,Concealed=0;
    struct Canopy {
        UInstancedStaticMeshComponent* Mesh;
        int32 Index;
        FTransform Pose;
        bool Hidden=false;
    };
    TArray<Canopy> Trees;
    FVector PreviousEye=FVector::ZeroVector,PreviousAim=FVector::ZeroVector;
    bool Tracking=false;
    Clearing::Watershed Map;
    void Landscape(const Clearing::Storm& S);
    void Shelter(int Index,int Phase,FVector Origin,const Clearing::Person& Resident);
public:
    AGrove();
    void Refresh(int i){Stage[i]=-1;}
    FVector Character(int index) const {return Last[index]+FVector(0,0,85);}
    void Create(const Clearing::Storm& S);
    void SetRange(int metres);
    void ClearSight(FVector Eye,FVector Aim,bool Follow=false);
    void Sync(const Clearing::Storm& S,double Delta,FVector Target,int Rate);
    FVector Ground(Clearing::Point P) const;
    double Height(double X,double Y) const;
};
