#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Storm.h"
#include "Grove.generated.h"

class UInstancedStaticMeshComponent;
class UDirectionalLightComponent;
class UPointLightComponent;
class UMaterialInstanceDynamic;
class UExponentialHeightFogComponent;

namespace Meadow {
enum Effect { Lighting=1, Reflections=2, Undergrowth=4, Shadows=8, Atmosphere=16 };
inline constexpr int Effects[]={Shadows,Shadows,Shadows|Undergrowth,Lighting|Reflections|Undergrowth|Shadows|Atmosphere};
struct Quality {
    const TCHAR* Name;
    int Scale,AA,Shadow,ShadowSize,Facets,FPS;
};
inline constexpr Quality Levels[]={
    {TEXT("Low"),75,1,2,512,8,24},
    {TEXT("Medium"),85,1,3,1024,12,40},
    {TEXT("High"),100,2,4,2048,32,60},
    {TEXT("Ultra"),100,2,5,4096,48,120}
};
}

UCLASS()
class AGrove : public AActor
{
    GENERATED_BODY()
    TMap<FName,UInstancedStaticMeshComponent*> Batches;
    UDirectionalLightComponent* Sun=nullptr;
    UDirectionalLightComponent* Sky=nullptr;
    UPointLightComponent* Glow=nullptr;
    UMaterialInstanceDynamic* Water=nullptr;
    int Effects=0;
    void Daylight(const Clearing::Storm& S);
    void Firelight(double Time);
    UExponentialHeightFogComponent* Mist=nullptr;
    FVector Last[30]{},From[30]{};
    struct AnimalPose {
        FVector Origin=FVector::ZeroVector,Position=FVector::ZeroVector;
        double Yaw=0;
        bool Visible=false;
    };
    TArray<AnimalPose> Fauna;
    double Blend=1;
    Clearing::Outfit Wardrobe[30]{};
    void Dress(int Index,const Clearing::Person& Resident);
    USkeletalMeshComponent* Actors[30]{};
    USkeletalMeshComponent* Cords[30]{};
    UPROPERTY(Transient) TMap<FName,TObjectPtr<class UAnimSequence>> Clips;
    TArray<USkeletalMeshComponent*> Hares;
    UMaterialInstanceDynamic* MeadowFloor=nullptr;
    bool WinterMesh[30]{},Alternate[30]{},Natural=false;
    void LakeOutfit(int Index,const Clearing::Person& Resident);
    bool Shoreline=false,ReviewRelief=false;
    int LastBank=-2;
    UInstancedStaticMeshComponent* PlantBatch(const TCHAR* Id,const TCHAR* Asset);
    void Shore(const Clearing::Storm& S);
    void Supplies(const Clearing::Storm& S);
    void LakeCast(const Clearing::Storm& S);
    void Bound(const Clearing::Storm& S,int Index,AnimalPose& Pose,bool Moving);
    bool LakePerson(int Index,const Clearing::Storm& S,bool Walking);
    int Range=50000;
    int Detail=2;
    const TCHAR* Surface(bool water=false) const {
        if(Detail<2 && !(water && (Effects&Meadow::Reflections))) return TEXT("/Game/Art/Meadow.Meadow");
        return water && (Effects&Meadow::Reflections)?TEXT("/Game/Art/Ripple.Ripple"):TEXT("/Game/Art/Satin.Satin");
    }
    double Heading[30]{},Stride[30]{},Gait[30]{},Reach[30][2]{};
    double Flex[30][2]{},Knees[30]{},Seat[30]{};
    int Stage[30]{};
    decltype(Clearing::Storm::explored) Chart;
    int LastTime=-1;
    double Clock=0,Deferred=0;
    int StockRevision=-1,Concealed=0;
    struct Canopy {
        UInstancedStaticMeshComponent* Mesh;
        int32 Index;
        FTransform Pose;
        bool Shrub=false,Hidden=false;
    };
    TArray<Canopy> Trees;
    FVector PreviousEye=FVector::ZeroVector,PreviousAim=FVector::ZeroVector;
    struct Gesture {
        int Session=-1,Turn=-1;
        double Start=0,Length=0;
        bool Offer=false;
    };
    Gesture Speaking[30]{};
    bool Expressive[30]{};
    int IsolatedSubject=-1,StudyIndex=0;
    bool Tracking=false;
    Clearing::Watershed Map;
    void Landscape(const Clearing::Storm& S);
    void Shelter(int Index,int Phase,FVector Origin,const Clearing::Person& Resident);
public:
    AGrove();
    void SurveyGround();
    void Isolate(int Subject,int Index=0){IsolatedSubject=Subject; StudyIndex=Index;}
    void Refresh(int i){Stage[i]=-1;}
    FVector Animal(int index) const {return Fauna.IsValidIndex(index)?Fauna[index].Position:FVector::ZeroVector;}
    FVector Character(int index) const {return Last[index]+FVector(0,0,85);}
    void Create(const Clearing::Storm& S,int QualityIndex,int Features);
    void SetRange(int metres);
    void ClearSight(FVector Eye,FVector Aim,bool Follow=false);
    void Sync(const Clearing::Storm& S,double Delta,FVector Target,int Rate);
    FVector Ground(Clearing::Point P) const;
    double Height(double X,double Y) const;
};
