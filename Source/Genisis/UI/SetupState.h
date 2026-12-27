#pragma once
#include "../Storage/SaveInfo.h"

namespace CampUI {
struct SetupState {
    int focus=0,menu=0,cursor=-1,offset=0;
    int firstPerson=0,firstWorld=0;
    bool sliding=false,replaceSeed=false;
    FString seed,search;
    struct World {
        Clearing::SaveInfo manual,automatic;
        explicit World(const FString& id):manual(id,false),automatic(id,true){}
        const Clearing::SaveInfo& latest() const {
            return automatic.valid && (!manual.valid || automatic.modified>manual.modified)?automatic:manual;
        }
    };
    TArray<World> library;

    void type(APlayerController* pc){
        auto key=[&](FKey button){return pc->WasInputKeyJustPressed(button);};
        auto& value=focus==1?seed:search;
        if(key(EKeys::BackSpace)){
            if(replaceSeed && focus==1) value.Empty();
            else value.LeftChopInline(1);
            replaceSeed=false;
        }
        const FKey digits[]={EKeys::Zero,EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five,EKeys::Six,EKeys::Seven,EKeys::Eight,EKeys::Nine};
        for(int i=0;i<10;i++) if(key(digits[i])){
            if(focus==1 && replaceSeed) value.Empty();
            replaceSeed=false;
            if(value.Len()<(focus==1?10:48)) value.AppendChar(TCHAR('0'+i));
        }
        if(focus==2){
            for(TCHAR c='A';c<='Z';++c) if(value.Len()<48 && key(FKey(FName(FString::Chr(c))))) value.AppendChar(c);
            if(value.Len()<48 && key(EKeys::SpaceBar)) value.AppendChar(' ');
        }
    }
};
}
