#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Storm.h"
#include "Environment/Quality.h"
#include "Selection/Scene.h"
#include "Motion/Performance.h"
#include "Interiors/Room.h"
#include "Grove.generated.h"

class UInstancedStaticMeshComponent;
class UDirectionalLightComponent;
class UPointLightComponent;
class UPoseableMeshComponent;
class UMaterialInstanceDynamic;
class UExponentialHeightFogComponent;

UCLASS()
class AGrove : public AActor
{
    GENERATED_BODY()
    TMap<FName,UInstancedStaticMeshComponent*> Batches;
    UDirectionalLightComponent* Sun=nullptr;
    UDirectionalLightComponent* Sky=nullptr;
    UDirectionalLightComponent *Rim=nullptr,*Bounce=nullptr;
    double FireBoost=1;
    UPointLightComponent* Glow=nullptr;
    UMaterialInstanceDynamic* Water=nullptr;
    int Effects=0;
    void Daylight(const Clearing::Storm& S);
    void Firelight(double Time);
    UExponentialHeightFogComponent* Mist=nullptr;
    std::vector<FVector> Last,From;
    std::vector<bool> IndoorSpeakers;
    struct BedPassage {
        FHomeRoom Room;
        int Slot=0;
    };
    std::vector<BedPassage> Passages;
    struct EntrancePose {
        int Item=-1,First=0;
        bool Platform=false;
        int Operator=-1,Released=-1,ReturnTime=-1;
        double Start=0.,Opening=0.,Target=0.,Contact=-1.;
        FVector Grip=FVector::ZeroVector;
    };
    std::vector<EntrancePose> Entrances;
    void AnimateEntrances(const Clearing::Storm& World,bool Rebuilt);
    double EntryHeight(const Clearing::Storm& World,int Owner,FVector At) const;
    bool WalkToBed(const Clearing::Storm& World,int Index,FVector Goal,double Alpha,bool Entering);
    struct AnimalPose {
        FVector Origin=FVector::ZeroVector,Position=FVector::ZeroVector;
        double Yaw=0;
        int Kind=0,AnimalId=0;
        bool Visible=false;
        Motion::Performance MotionState;
        double Distance=0,Feed=0,Rest=0;
    };
    TArray<AnimalPose> Fauna;
    double Blend=1;
    std::vector<Clearing::Outfit> Wardrobe;
    std::vector<Motion::Appearance> Family;
    void Dress(int Index,const Clearing::Person& Resident);
    std::vector<UPoseableMeshComponent*> Actors;
    std::vector<UPoseableMeshComponent*> Cords;
    UPROPERTY(Transient) TMap<FName,TObjectPtr<class UAnimSequence>> Clips;
    TSharedPtr<struct FStreamableHandle> WildlifeLoad;
    void PrepareWildlife(const Clearing::Storm& S);
    TArray<UPoseableMeshComponent*> WildSkins;
    UMaterialInstanceDynamic* MeadowFloor=nullptr;
    std::vector<bool> WinterMesh,Alternate,GrowthMesh;
    bool Natural=false;
    void LakeOutfit(int Index,const Clearing::Person& Resident);
    bool Shoreline=false,ReviewRelief=false;
    int LastBank=-2,LastLoose=-1;
    UInstancedStaticMeshComponent* PlantBatch(const TCHAR* Id,const TCHAR* Asset);
    void Shore(const Clearing::Storm& S);
    struct GroundCover {
        UInstancedStaticMeshComponent* Plants;
        double Diameter;
        double FadeEnd=0;
    };
    TArray<GroundCover> Colonies;
    void UpdateGroundCover(FVector eye,FVector aim);
    void Supplies(const Clearing::Storm& S);
    void LakeCast(const Clearing::Storm& S);
    void Wildlife(const Clearing::Storm::Beast& Beast,int Index,AnimalPose& Pose);
    FName StudyAction;
    double StudyPhase=0,StudyYaw=90;
    void Bound(const Clearing::Storm& S,int Index,AnimalPose& Pose,bool Moving);
    bool LakePerson(int Index,const Clearing::Storm& S,bool Walking);
    int Range=50000;
    int Detail=2;
    Meadow::Scenery Options;
    const TCHAR* Surface(bool water=false) const {
        if(Detail<2 && !(water && (Effects&Meadow::Reflections))) return TEXT("/Game/Art/Meadow.Meadow");
        return water && (Effects&Meadow::Reflections)?TEXT("/Game/Art/Ripple.Ripple"):TEXT("/Game/Art/Satin.Satin");
    }
    std::vector<double> Heading,Stride,Gait;
    std::vector<std::array<double,2>> Reach;
    std::vector<double> Knees,Seat;
    std::vector<std::array<double,2>> Flex;
    std::vector<int> Stage,LotState;
    std::vector<Clearing::Point> LotOrigin;
    std::vector<bool> Prepared,BayPrepared;
    std::vector<Clearing::Point> BayOrigin;
    struct ScatterSlot {
        UInstancedStaticMeshComponent* Mesh;
        int Slot,Shrub;
        float Height;
        bool Cleared=false;
    };
    TMap<FIntPoint,TArray<ScatterSlot>> ScatterCells;
    void IndexScatter(UInstancedStaticMeshComponent* Mesh,int Slot,const FTransform& Pose,int Shrub=INDEX_NONE);
    void ClearLots(const Clearing::Storm& World,const TSet<FIntPoint>& Cells);
    TMap<FName,UInstancedStaticMeshComponent*> Parts;
    std::vector<TArray<Picking::Piece>> Modules;
    FHomeRoom OpenRoom,PreviousRoom;
    bool HearthActive=false;
    UPointLightComponent* RoomFill=nullptr;
    void Interior(const Clearing::Storm& World,bool RefreshProps);
    void Architecture(const Clearing::Storm& World);
    decltype(Clearing::Storm::explored) Chart;
    int LastTime=-1;
    double Clock=0,Deferred=0;
    int StockRevision=-1,Concealed=0;
    struct Canopy {
        UInstancedStaticMeshComponent* Mesh;
        int32 Index;
        FTransform Pose;
        bool Shrub=false,Hidden=false,Cleared=false;
    };
    TArray<Canopy> Trees;
    struct Stand {
        TArray<int> Indices;
        bool Obstructed=false;
    };
    TMap<FIntPoint,Stand> Stands;
    TMap<int,int> StandCanopies;
    FVector PreviousEye=FVector::ZeroVector,PreviousAim=FVector::ZeroVector;
    std::vector<Motion::Performance> Movement;
    double MotionDelta=0,JumpPhase=-1;
    int PlaybackRate=1;
    Picking::Target Priority;
    bool Evaluate(Motion::Performance& state,FVector point,Picking::Target key,bool important);
    bool NearbyAction=false;
    struct HandProps {
        TArray<FTransform> timber,axes,stone,food,drink,wraps,marks;
    };
    void Props(int Index,const Clearing::Person& Resident,HandProps& Held,const Clearing::Construction::Anchor& Work);
    int IsolatedSubject=-1;
    bool Tracking=false;
    Clearing::Watershed Map;
    Picking::Scene Targets;
    UPROPERTY(Transient) TObjectPtr<UMaterialInstanceDynamic> Overlay;
    UPROPERTY(Transient) TObjectPtr<UMaterialInstanceDynamic> Vista;
    FLinearColor Season=FLinearColor(0,1,0,1);
    int WidePass=-1;
    void PrepareVista(const Clearing::Storm& S);
    void Landscape(const Clearing::Storm& S);
    void SurfaceMesh(const Clearing::Storm& S,Clearing::Point Focus);
    void Shelter(int Index,int Phase,FVector Origin,const Clearing::Person& Resident);
public:
    AGrove();
    void SurveyGround();
    bool SampleSurface(FVector eye,FVector ray,Clearing::Point& spot) const;
    double TerrainHit(FVector eye,FVector ray,Clearing::Point* surfacePoint) const;
    void SurveyLot(Clearing::Point Site,int Sample) const;
    bool CheckJourney(const Clearing::Storm& S) const;
    void Compose(struct FPostProcessSettings& Post,double Zoom);
    TArray<Picking::Hit> Query(const Clearing::Storm& S,FVector Origin,FVector Ray,double Focal,double Slop,Clearing::Point* SurfacePoint=nullptr) const;
    void Highlight(Picking::Target Hover,Picking::Target Chosen);
    bool Locate(const Clearing::Storm& S,Picking::Target Key,Clearing::Point& Spot) const;
    void Reveal(FHomeRoom Room){OpenRoom=Room;}
    void Prioritize(Picking::Target key){Priority=key;}
    void WildlifeStudy(FName action,double phase,double yaw=90){StudyAction=action;StudyPhase=phase;StudyYaw=yaw;}
    void JumpStudy(double phase){JumpPhase=phase;}
#if WITH_EDITOR
    FName ReviewClip;
    double ReviewPhase=0;
    void CarrierClip(FName clip,double phase){ReviewClip=clip;ReviewPhase=phase;}
    bool ReviewCarrier(const Clearing::Person& Who) const;
    double ReviewHeading(int i) const {return Heading[i];}
    double ReviewOpening(int i) const {return Entrances[i].Opening;}
    double ReviewContact(int i) const {return Entrances[i].Contact;}
    UPoseableMeshComponent* ReviewBody(int i) const {return Actors[i];}
    FVector ReviewHand(int i,bool right) const;
    bool ReviewHandBlend(int i) const {return !Movement[i].lastHands.IsEmpty() && Clock-Movement[i].handChange<.16;}
    bool ReviewTending(int i) const {return Movement[i].clip==TEXT("Tend");}
    void StagePose(bool late,bool winter,FName clip,double phase);
#endif
    void Isolate(int Subject){IsolatedSubject=Subject;}
    void Refresh(int i){Stage[i]=-1;}
    FVector Animal(int index) const {return Fauna.IsValidIndex(index)?Fauna[index].Position:FVector::ZeroVector;}
    FVector Character(int index) const {return Last[index]+FVector(0,0,85);}
    double StepBlend() const {return Blend;}
    bool FitsRoster(const Clearing::Storm& S) const {return int(Actors.size())==S.size();}
    void Create(const Clearing::Storm& S,Meadow::Scenery Settings,int Features);
    bool Reconfigure(Meadow::Scenery Settings,int Features);
    void SetRange(int metres);
    void ClearSight(FVector Eye,FVector Aim,bool Follow=false);
    void Sync(const Clearing::Storm& S,double Delta,FVector Target,int Rate,struct FPresentationCosts* Costs=nullptr);
    FVector Ground(Clearing::Point P) const;
    double Height(double X,double Y) const;
};
