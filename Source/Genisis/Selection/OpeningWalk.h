#pragma once

class AStormMode;

// One disposable, offline review per game process. No state in the world or tape.
struct FOpeningWalk {
    enum class EPhase { Preview, Start, Shortcuts, Select, Follow, Settle, Walk, BeforeSave, Save, Edit, Resume, Load, Restore, Done };
    EPhase Phase=EPhase::Preview;
    int Seed=0,Founder=0,Frames=0,Steps=0,Index=0,Wait=0,Visits=0,Approaches=0;
    bool Reload=false,Repeated=false,Pending=false;
    FString Output,Picture,Failure;
    FKey Held,ReleasedShortcut;
    TArray<FKey> Keys;
    std::string Checkpoint,Continuation;
    bool LostLighting=false,UnexpectedScreenshot=false;
    int PairedViews=0;
    FVector SavedEye=FVector::ZeroVector;
    FRotator SavedRotation=FRotator::ZeroRotator;
    FIntPoint SavedPixel=FIntPoint::ZeroValue;
    float SavedFov=0;
    Clearing::Point Previous;
    double Length=0,SavedLength=0;
    int Trips=0,Drinks=0,Eaten=0,Fruit=0,Event=0,Views=0;

    int Advances() const {return Steps+(Repeated?8:0);}
    bool Pause() const {
        return Phase!=EPhase::Walk || Visits==3 || Advances()>=600 || !Failure.IsEmpty();
    }
    bool Configure();
    void Observe(const Clearing::Person& Actor);
    void Sample(Clearing::Storm& World);
    void Capture(const TCHAR* Label);
    void Finish(AStormMode& Owner,const TCHAR* Error);
};
