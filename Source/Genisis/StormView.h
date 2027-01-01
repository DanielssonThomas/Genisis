#pragma once
#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "GameFramework/GameModeBase.h"
#include "Council.h"
#include "UI/SetupState.h"
#include "UI/RosterState.h"
#include "Environment/Quality.h"
#include "Release/FieldTrial.h"
#include "Release/SoundRoute.h"
#include "Selection/Target.h"
#include "Interiors/Room.h"
#include "Selection/OpeningWalk.h"
#include "StormView.generated.h"

namespace CampUI {struct Sheet;}

UCLASS()
class AStormMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    AStormMode();
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;
    float PreviousLimit=-1;
    void ShareGpu(bool Active);
    TFuture<FString> Saving;
    void SaveCamp(bool Automatic);
    void FinishSave();
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    FProcHandle Speaker;
    FString VoiceJob;
    int Spoken=0;
    bool Voices=true,PaceDialogue=false;
    double VoiceStarted=0;
    void StopSpeech();
    bool SpeechBusy();
    Storm Sim;
    Clearing::Council Minds;
    double Achieved=0,WorldSpeed=0,Elapsed=0;
    int Progress=0,WorldProgress=0,CompletedSteps=0;
    FString Message,LoadId;
    bool LoadEarlier=false;
    double Seconds=0,SimMs=0;
    TOptional<FOpeningWalk> Opening;
    int Rate=1,Restores=0;
    bool Setup=true,Finished=false;
    bool SoundCheck=false;
    TSharedPtr<struct FRendererProbe> RendererProbe;
    int LoadRequest=-1,TickFrame=0,StorageFrames=0;
    bool TickPassed=true;
    TOptional<Storm> QueuedSave;
    void LoadCamp(bool Automatic);
    void PollStorage();
    void Write(Storm Copy,bool Automatic);
};

UCLASS()
class AStormView : public AHUD
{
    GENERATED_BODY()
    friend struct CampUI::Sheet;
    int FocusIndex=-1,ControlCount=0,FocusPage=-1;
    bool Traverse=false;
    CampUI::SetupState Form;
    FRosterState Roster;
    void WorldSetup(FKey& command);
    void Saves(FKey& command);
    void SetupFooter(FKey& command);
    bool SetupHeader(FKey& command);
    bool RosterPage(FKey& command);
    void ModelField(float x,float y,float width,int menu);
    int SettingsOffset=0,SettingsScroll=0;
    TSharedPtr<Storm> PreviewWorld;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    struct Sample {
        double Seconds,Frame,Sim,Gpu,Backlog;
        int Time,Paths,Memory,Arrivals,Calls,Completed,Validated,Decisions,Failed,Queue,Roofs,Leg;
        double QueueAge,QueuePeak;
        int64 EligibleMask;
    };
    TArray<Sample> Samples;
    FString SamplePath;
    double RouteStart=0,LastFrame=0,NextMemory=0;
    bool OpeningWalkReview();
    void OpeningWalkCamera();
    void TargetReview(const FString& Path,bool Film);
    FIntPoint ReviewPixel=FIntPoint(-1,-1);
    void ReviewPointer(FIntPoint Pixel);
    void LakeReview();
    double WoodlandDensity=1;
    int LakeFrame=0,LakeRecorded=-1;
    int StoryStep=0,StoryRate=0;
    double LakeStamp=0;
    FString LakeSamples;
    int RouteRate=0,Resident=0;
    bool Quick=false,StormLeg=false,Finished=false;
    void PrepareRoute();
    void StartRoute();
    TOptional<Clearing::SoundRoute> SoundPath;
    int SoundActor=0;
    int SoundProjectionTime=-1;
    bool SoundMoved=false,SoundTown=false;
    FVector SoundEntry=FVector::ZeroVector;
    void DrawSoundRoute(double Stamp);
    void FollowSubject(double Delta);
    void PlaceEye(double Delta,FVector& Aim,FRotator& View);
    void Route();
    TOptional<FFieldTrial> Trial;
    void StartTrial(const TCHAR* Args);
    void MeasureTrial();
    void TrialAlbum();
    AStormMode& Camp() const;
    void SaveCamp(bool Automatic);
    void LoadCamp(bool Automatic);
    int SeenRestore=0,LastCapture=-1;
    bool Following=false,Chronicle=false,SettingsPage=false;
    Clearing::Storm::GroundLayer SurveyLayer=Clearing::Storm::GroundLayer::Off;
    void DrawSurvey(CampUI::Sheet& ui);
    using Subject=Picking::Subject;
    Picking::Target UnderCursor,Cycled;
    FVector2D CyclePixel=FVector2D::ZeroVector;
    int ObjectPart=0;
    bool OverSpeech=false;
    Picking::Target Current() const {
        if(!Inspect) return {};
        if(Inspected==Subject::Resident) return {Inspected,Selected};
        return {Inspected,ObjectIndex,ObjectPart};
    }
    Subject Inspected=Subject::Resident;
    int ObjectIndex=0;
    int InspectedAnimal=0;
    Clearing::Point ObjectSpot{};
    void PointAtWorld(CampUI::Sheet& Ui,bool Blocked);
    void ObjectDetails(CampUI::Sheet& Ui,float X,float Y);
    bool InspectorMore=false;
    int ChatPage=0;
    float LogHeight=0,InspectorHeight=0;
    bool PauseMenu=false,QuitAfterSave=false,InConversation=false;
    int ResumeRate=0,ChatTab=0,ChatOffset=0;
    double OldZoom=0,OldTilt=0;
    Clearing::Point OldFocus;
    int HistoryTop=-1,OpenThought=-1,ThoughtPage=0;
    bool OpinionsOnly=false;
    int Page=0,Filter=-1,Offset=0,DayOffset=0;
    void Experiment(float W,float H);
    void Timeline(float W,float H);
    void Details(float W,float H);
    int Partner=1,EditorRow=0;
    bool Panel=false,Editing=false,EqualRoster=false,GatePicture=false;
    TArray<FString> SavedWorlds;
    FString DeleteId;
    bool Listed=false;
    bool StartedDiscovery=false,RosterExpanded=false;
    int ModelMenu=0,ModelOffset=0,ModelCursor=-1;
    void PickModel(float X,float Y);
    int WorldIndex=0;
    int OpeningCamps=1;
    int Count=8,Region=0,PreviousRegion=-1;
    unsigned WorldSeed=731;
    void Recreate();
    void Observer(float Width,float Height,bool Test);
    double Zoom=14,Desired=14,Angle=0,Tilt=55;
    bool Debug=false,HiddenUI=false,Inspect=false;
    int DiagnosticOffset=0;
    int VillageTab=0,DecisionTab=0,DetailOffset=0,LastPage=-1,LastPerson=-1;
    bool HelpOpen=false,Previewing=false;
    float InspectorSlide=0,LogSlide=0,SpeedSlot=-1,BodySlide=0,MenuSlide=0;
    int LastMenu=-1;
    float VillageCursor=-1,DecisionCursor=-1;
    struct Indicator {int intent=-1,need=0;double began=0,warning=0;};
    std::vector<Indicator> Icons;
    struct ReputationFlash {
        std::vector<int> points;
        int change=0,other=-1;
        double start=-10;
        unsigned identity=0;
    };
    std::vector<ReputationFlash> TrustFlash;
    Meadow::Scenery Graphics;
    int RenderPreset=2;
    int Fidelity=2,EnvironmentEffects=0;
    bool CustomGraphics=false;
    void Rendering(CampUI::Sheet& UI,float X,float Y,float Width,float Foot);
    void ReadDisplay(const TCHAR* Section);
    void WriteDisplay(const TCHAR* Section);
    void ApplyFidelity(bool RouteDefaults=false);
    static constexpr int DrawMetres[]={180,320,500,0};
    bool DraggingMap=false,ManualCamera=false;
    float DragX=0,DragY=0;
    double UIStamp=0;
    float UIDelta=0;
    FString LastMessage;
    double NoticeUntil=0;
    void Preview();
    void NewCamp();
    void WeatherInput(FKey Key);
    bool WorldOpen=false;
    int WorldTab=0,RankOffset=0,ChartDay=-1,HistoryOffset=0,CurrencyOffset=0;
    bool MarketOpen=false;
    FVector2D MarketToggle{},MarketDeposit{},MarketSale{},MarketPrevious{},MarketNext{};
    int MarketBuyer=-1,MarketSeller=-1,MarketOrigin=-1,ReceiptOffset=0;
    void WorldOverview();
    void Interface();
    void SettlementMark(CampUI::Sheet& UI);
    void InterfaceCheck();
    void DesktopCheck();
    void CampPartitionCheck();
    int JourneyActor=-1,JourneyLocal=-1,JourneyPanelFrame=0;
    TSharedPtr<Storm> JourneyControl;
    FString JourneyFrames;
    void DisplayCheck();
    std::string DisplayOriginal;
    FString DisplayLog;
    uint32 BeforeControls=0;
    void InspectionCheck();
    void ResourceCheck();
    int ResourcePackFrame=0;
    FHomeRoom EnteredRoom,CameraRoom;
    double RoomProgress=0;
    void ChooseRoom(FHomeRoom Room);
    void RoomCamera(const Storm& World,double Delta,FVector& Aim,FRotator& View,double& Distance);
    void ShelterTitleCheck();
    int TitleGrantEnd=0,TitlePanelFrame=0;
    void InteriorCheck();
    TSharedPtr<Storm> InteriorControl;
    FVector PreviousPosition=FVector::ZeroVector;
    bool DesktopPassed=true;
    UPROPERTY() TObjectPtr<class AGrove> Grove;
    UPROPERTY() TObjectPtr<class ACameraActor> Eye;
    virtual void BeginPlay() override;
    Clearing::Point Focus;
    int CivicMotion=1,CivicRules=0;
    unsigned RecallIndex=0;
    int SurveyLimit=4;
    int Selected=0;
    int CheckFrame=0,Helper=-1,RateStart=0;
    virtual void DrawHUD() override;
};
