#pragma once
#include "CoreMinimal.h"

class SEditableTextBox;
class SMultiLineEditableTextBox;
class SBox;
class UGameViewportClient;
namespace CampUI {struct Sheet;}
namespace Clearing {struct Storm;}

struct FRosterState {
    TWeakObjectPtr<UGameViewportClient> viewport;
    TSharedPtr<SBox> searchBox,proseBox,settingsBox;
    TSharedPtr<SEditableTextBox> search;
    TSharedPtr<SMultiLineEditableTextBox> prose,settings;
    Clearing::Storm* camp=nullptr;
    int index=-1,offset=0;
    int target=-1,drag=-1;
    int numberRow=-1;
    FString digits;
    bool editor=false,expanded=false;
    float slide=-1;
    std::string revision,tail;
    FString original,block,draft,numbers,error;
    TArray<FString> excerpt;
    bool typing() const;
    bool dirty() const;
    bool guard();
    bool resolve(EAppReturnType::Type answer);
    std::string encode(FString value) const;
    void release();
    void reload(Clearing::Storm& sim,int selected);
    bool save();
    void field(CampUI::Sheet& ui,float x,float y,float width,float height,int kind);
    void document(CampUI::Sheet& ui,float x,float y,float width,float bottom);
};
