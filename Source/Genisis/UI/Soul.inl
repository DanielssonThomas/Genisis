#include "Framework/Application/SlateApplication.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Input/SMultiLineEditableTextBox.h"
#include "Widgets/Layout/SBox.h"
#include "Slate/SGameLayerManager.h"
#include "Brushes/SlateColorBrush.h"
#include "Fonts/FontMeasure.h"
#include "Misc/MessageDialog.h"

bool FRosterState::typing() const {
    if(numberRow>=0) return true;
    for(auto& widget:{searchBox,proseBox,settingsBox})
        if(widget && widget->GetVisibility().IsVisible() && widget->HasFocusedDescendants()) return true;
    return false;
}
bool FRosterState::dirty() const {
    return !draft.Equals(original,ESearchCase::CaseSensitive) || !numbers.Equals(block,ESearchCase::CaseSensitive);
}
void FRosterState::release(){
    if(viewport.IsValid()){
        for(auto& widget:{searchBox,proseBox,settingsBox})
            if(widget) viewport->RemoveViewportWidgetContent(widget.ToSharedRef());
    }
    searchBox.Reset();
    proseBox.Reset();
    settingsBox.Reset();
    search.Reset();
    prose.Reset();
    settings.Reset();
    index=-1;
    numberRow=drag=-1;
    editor=false;
    camp=nullptr;
    draft.Empty();
    original.Empty();
    numbers.Empty();
    block.Empty();
}
void FRosterState::reload(Clearing::Storm& sim,int selected){
    using Clearing::VillageFiles;
    index=selected;
    camp=&sim;
    error.Empty();
    revision.clear();
    tail.clear();
    if(!VillageFiles::openSoul(sim,index,revision)){
        revision.clear();
        error=TEXT("Cannot read SOUL.md. Check file access and UTF-8 encoding, then reload.");
    }
    auto start=revision.find("[offline]");
    auto stop=revision.find("[/offline]");
    if(start==std::string::npos || stop==std::string::npos || stop<start){
        original=CampUI::str(revision);
        block=TEXT("Add the missing offline values");
        expanded=true;
    } else {
        original=CampUI::str(revision.substr(0,start));
        block=CampUI::str(revision.substr(start+9,stop-start-9));
        tail=revision.substr(stop+10);
    }
    original.ReplaceInline(TEXT("\r\n"),TEXT("\n"));
    block.ReplaceInline(TEXT("\r\n"),TEXT("\n"));
    excerpt.Reset();
    draft=original;
    numbers=block;
    original.ParseIntoArrayLines(excerpt,false);
    if(prose) prose->SetText(FText::FromString(draft));
    if(settings) settings->SetText(FText::FromString(numbers));
}
std::string FRosterState::encode(FString value) const {
    value.ReplaceInline(TEXT("\r\n"),TEXT("\n"));
    if(revision.find("\r\n")!=std::string::npos) value.ReplaceInline(TEXT("\n"),TEXT("\r\n"));
    return std::string(TCHAR_TO_UTF8(*value));
}
bool FRosterState::save(){
    if(!camp || revision.empty()) return false;
    auto next=encode(draft)+"[offline]"+encode(numbers)+"[/offline]"+tail;
    error=Clearing::VillageFiles::saveSoul(*camp,index,revision,next);
    if(!error.IsEmpty()) return false;
    revision=next;
    excerpt.Reset();
    original=draft;
    block=numbers;
    original.ParseIntoArrayLines(excerpt,false);
    return true;
}
bool FRosterState::guard(){
    if(!camp || !dirty()) return false;
    auto answer=FMessageDialog::Open(EAppMsgType::YesNoCancel,
        FText::FromString(TEXT("Save SOUL.md changes before leaving?\nYes saves and applies. No discards the draft. Cancel keeps editing.")));
    return resolve(answer);
}
bool FRosterState::resolve(EAppReturnType::Type answer){
    if(answer==EAppReturnType::Yes) return !save();
    if(answer!=EAppReturnType::No) return true;
    reload(*camp,index);
    return false;
}

// Position native editing surfaces in the viewport's local units. Only the
// input rectangles accept pointer events, leaving the Canvas controls usable.
void FRosterState::field(CampUI::Sheet& ui,float x,float y,float width,float height,int kind){
    using namespace CampUI;
    auto* client=ui.hud.GetWorld()->GetGameViewport();
    if(!client) return;
    auto layers=client->GetGameLayerManager();
    if(!layers) return;
    viewport=client;
    // Viewport content is inside the game layer manager's DPI scaler.
    float unit=layers->GetViewportWidgetHostGeometry().GetLocalSize().X/ui.w;
    if(unit<=0) return;
    auto& shell=kind==0?searchBox:kind==1?proseBox:settingsBox;
    if(!shell){
        auto font=FCoreStyle::GetDefaultFontStyle(kind?TEXT("Mono"):TEXT("Regular"),Body*unit);
        static const FEditableTextBoxStyle style=[](){
            auto result=FCoreStyle::Get().GetWidgetStyle<FEditableTextBoxStyle>("NormalEditableTextBox");
            FSlateColorBrush plain(FLinearColor::White);
            result.SetBackgroundImageNormal(plain).SetBackgroundImageHovered(plain).SetBackgroundImageFocused(plain);
            return result;
        }();
        SAssignNew(shell,SBox).HAlign(HAlign_Left).VAlign(VAlign_Top).Visibility(EVisibility::SelfHitTestInvisible);
        if(!kind){
            shell->SetContent(SAssignNew(search,SEditableTextBox)
                .Style(&style).HintText(FText::FromString(TEXT("Search settlers..."))).Font(font)
                .BackgroundColor(Field).ForegroundColor(Paper).FocusedForegroundColor(Paper)
                .OnTextChanged_Lambda([this](const FText&){offset=0;}));
        } else {
            auto& box=kind==1?prose:settings;
            shell->SetContent(SAssignNew(box,SMultiLineEditableTextBox)
                .Style(&style).Text(FText::FromString(kind==1?draft:numbers)).Font(font)
                .ForegroundColor(Paper).FocusedForegroundColor(Paper).BackgroundColor(Ink)
                .Padding(FMargin(5)).AutoWrapText(false).RevertTextOnEscape(false)
                .IsCaretMovedWhenGainFocus(false).ModiferKeyForNewLine(EModifierKey::None)
                .OnTextChanged_Lambda([this,kind](const FText& value){
                    (kind==1?draft:numbers)=value.ToString();
                }));
        }
        client->AddViewportWidgetContent(shell.ToSharedRef(),20);
    }
    shell->SetVisibility(EVisibility::SelfHitTestInvisible);
    shell->SetPadding(FMargin(x*unit,y*unit,FMath::Max(0.f,(ui.w-x-width)*unit),FMath::Max(0.f,(ui.h-y-height)*unit)));
    shell->SetHAlign(HAlign_Fill);
    shell->SetVAlign(VAlign_Fill);
}
