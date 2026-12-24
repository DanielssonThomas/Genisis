#pragma once
#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "GameFramework/GameModeBase.h"
#include "Council.h"
#include "StormView.generated.h"

UCLASS()
class AStormView : public AHUD
{
    GENERATED_BODY()
    struct Sample {
        double Seconds,Frame,Sim,Gpu,Backlog;
        int Time,Paths,Memory,Arrivals,Calls,Completed,Validated,Decisions,Failed,Queue,Roofs,Leg;
    };
    TArray<Sample> Samples;
    FString SamplePath;
    double RouteStart=0,LastFrame=0,NextMemory=0,SimMs=0;
    int RouteRate=0,Resident=0;
    bool Quick=false,StormLeg=false,Finished=false;
    void StartRoute();
    void Route();
    float PreviousLimit=-1;
    void ShareGpu(bool Active);
    TFuture<FString> Saving;
    void SaveCamp(bool Automatic);
    void FinishSave();
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    Storm Sim;
    Clearing::Council Minds;
    bool Following=false,Chronicle=false,SettingsPage=false;
    int Page=0,Filter=-1,Offset=0,DayOffset=0;
    double Achieved=0,Elapsed=0;
    int Progress=0;
    void Experiment(float W,float H);
    void Timeline(float W,float H);
    void Details(float W,float H);
    FString Message;
    int Partner=1,EditorRow=0;
    bool Setup=true,Panel=false,Editing=false,EqualRoster=false,GatePicture=false;
    int Count=30,Region=0,PreviousRegion=-1;
    unsigned WorldSeed=731;
    void Recreate();
    void Observer(float Width,float Height,bool Test);
    double Seconds=0,Zoom=14,Desired=14,Angle=0,Tilt=55;
    bool Debug=false,HiddenUI=false,Inspect=false;
    UPROPERTY() TObjectPtr<class AGrove> Grove;
    UPROPERTY() TObjectPtr<class ACameraActor> Eye;
    virtual void BeginPlay() override;
    Clearing::Point Focus;
    int Rate=1,Selected=0;
    int CheckFrame=0,Helper=-1;
    virtual void DrawHUD() override;
};

UCLASS()
class AStormMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    AStormMode();
};
