#pragma once
#include "Phrasing.h"
#include "CoreMinimal.h"

namespace Motion {
// Cached in Grove, never serialized. Motion time advances only with presentation.
struct Performance {
    Stride gait;
    Beat line;
    Phrasing phrase{};
    double nod=0,shake=0,tilt=0,lean=0;
    FName clip;
    double sampled=-1,changed=0,speed=0,turn=0,recline=0,handChange=0;
    FName hands;
    TArray<FTransform> from,lastHands;
    Action event=Action::Idle;
    Action performing=Action::Idle;
    double began=0,phase=0;
    bool gripped=false;
    static constexpr double feedback=.94;
    double packingUntil=0;
    bool pickedStone=false;
    double until=0;
    int stone=0,sticks=0,fibre=0,load=0,wood=0,water=0,food=0,harvest=0;
    Clearing::Point site{};
    int course=-1;
    bool initialized=false,starting=false,stepOver=false;
    void observe(const Clearing::Person& p,double now,int rate){
        Action next=Action::Idle;
        if(initialized && rate==1){
            if(p.stone>stone){packingUntil=now+1.6;pickedStone=true;}
            if(load && !p.load){
                // A failed haul creates a drop. Only a receipt can play SetDown.
                event=Action::Idle;
                if(p.wood==wood+load && p.site.distance(site)<.01 && p.task==Clearing::Think)
                    next=Action::Release;
            }
            else if(p.load && !load && p.load!=3) next=Action::Lift;
            else if(p.harvestAt>harvest) next=Action::Tend;
            else if(p.stone>stone) next=p.tool?Action::Mine:Action::Lift;
            else if(p.fibre>fibre || p.sticks>sticks) next=Action::Tend;
            else if(water!=p.water || (p.task==Clearing::Think && p.last=="drank" && previous==Clearing::Drink)) next=Action::Sip;
            else if((food!=p.provisions || previous==Clearing::Eat) && p.last.starts_with("ate")) next=Action::Bite;
        }
        if(next!=Action::Idle){event=next;until=now+feedback;}
        if(load && p.load && load!=p.load) event=Action::Idle;
        if(rate>1 || now>=until || p.collapse || p.job.type>=0 ||
           (p.task!=Clearing::Think && p.task!=Clearing::Carry && p.task!=Clearing::Deliver)) event=Action::Idle;
        if(rate>1 || p.job.type>=0 || p.load || p.collapse || p.stone<stone || p.task!=Clearing::Think || now>=packingUntil)
            pickedStone=false;
        if(rate>1 || p.site.distance(site)>.01 || (event==Action::Release && (p.load || p.wood<wood)))
            event=Action::Idle;
        previous=p.task;initialized=true;wood=p.wood;site=p.site;
        stone=p.stone;sticks=p.sticks;fibre=p.fibre;load=p.load;water=p.water;food=p.provisions;harvest=p.harvestAt;
    }
    Clearing::Task previous=Clearing::Think;
};

struct Expression {
    const TCHAR* hands[3];
    double nod,shake,tilt,lean;
};
inline const Expression& expression(Feeling feeling){
    static constexpr Expression signals[]={
        {{TEXT("Offer"),TEXT("Beat"),TEXT("Idle")},4,0,0,0},
        {{TEXT("Reassure"),TEXT("Offer"),TEXT("Welcome")},16,0,0,3},
        {{TEXT("Refuse"),TEXT("Check"),TEXT("Refuse")},-3,16,0,-5},
        {{TEXT("Fold"),TEXT("Check"),TEXT("Fold")},-3,9,-4,-5},
        {{TEXT("Point"),TEXT("ChopBeat"),TEXT("Check")},7,5,0,10},
        {{TEXT("Question"),TEXT("Question"),TEXT("Arc")},-12,0,10,-6},
        {{TEXT("Shrug"),TEXT("Offer"),TEXT("Beat")},2,3,14,-3},
        {{TEXT("Reassure"),TEXT("Cuff"),TEXT("Reassure")},7,0,-10,8},
        {{TEXT("Welcome"),TEXT("Arc"),TEXT("Offer")},12,0,3,-3},
        {{TEXT("Cuff"),TEXT("Idle"),TEXT("Fold")},17,0,-4,7},
        {{TEXT("Shield"),TEXT("Check"),TEXT("Shield")},-8,10,0,-9},
        {{TEXT("Point"),TEXT("Offer"),TEXT("Beat")},5,0,3,5}
    };
    static_assert(UE_ARRAY_COUNT(signals)==int(Feeling::Explain)+1);
    return signals[int(feeling)];
}
}
