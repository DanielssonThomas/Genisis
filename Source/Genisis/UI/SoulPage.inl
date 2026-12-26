void FRosterState::document(CampUI::Sheet& ui,float x,float y,float width,float bottom){
    using namespace CampUI;
    float end=x+width,foot=bottom+18;
    float accordion=bottom-32-(expanded?116:0);
    float height=accordion-y-53;
    ui.panel(x,y,width,height+24);
    ui.text(x+14,y+12,width-158,TEXT("SOUL.md   /   UTF-8"),Muted,Secondary);
    ui.text(end-145,y+12,130,dirty()?TEXT("Unsaved changes"):TEXT("Saved"),dirty()?Gold:Muted,Secondary,false,2);
    ui.box(x+1,y+23,width-2,1,Rule);
    if(!revision.empty()){
        field(ui,x+42,y+24,width-43,height,1);
        // Slate scroll offsets are fractions of the complete text layout.
        int lines=1;
        for(TCHAR ch:draft) if(ch=='\n') ++lines;
        auto bar=prose?prose->GetVScrollBar():nullptr;
        float scroll=bar?bar->DistanceFromTop()*lines:0;
        auto measure=FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
        auto font=FCoreStyle::GetDefaultFontStyle(TEXT("Mono"),Body*ui.scale);
        float spacing=measure->GetMaxCharacterHeight(font)/ui.scale;
        for(int i=int(scroll);i<lines && (i+.5f-scroll)*spacing<height-10;i++){
            float cy=y+29+(i+.5f-scroll)*spacing;
            if(cy>y+29) ui.text(x+1,cy,30,number(i+1),Muted,Secondary,false,2);
        }
        ui.box(x+40,y+24,1,height,Rule);
    }
    auto raw=encode(draft);
    auto visible=Clearing::Storm::introduction(raw);
    auto label=FString::Printf(TEXT("Model introduction    %d / 240 UTF-8 bytes    ·    First complete characters only"),int(visible.size()));
    ui.text(x+8,accordion-15,width-108,label,Paper,Body);
    if(ui.over(x,accordion-28,width-108,26)) ui.hint=str(visible);
    if(ui.button(end-92,accordion-27,92,24,TEXT("Reload")) && !guard()) reload(*camp,index);
    ui.accordion(x,accordion,width,TEXT("Offline settings  (5)"),expanded);
    if(expanded && !revision.empty()){
        field(ui,x,accordion+36,width*.46f,108,2);
        ui.text(x+width*.48f,accordion+58,width*.5f,TEXT("Giving, forgive and social   0 to 1"),Muted,Body);
        ui.text(x+width*.48f,accordion+82,width*.5f,TEXT("Colour   −1 to 1      ·      Consent   0 or 1"),Muted,Body);
        ui.text(x+width*.48f,accordion+109,width*.5f,TEXT("Text after the block is preserved."),Muted,Body);
        if(tail.size()>2 && ui.over(x+width*.48f,accordion+94,width*.5f,30)) ui.hint=str(tail);
    }
    ui.text(x,foot+35,width-340,error.IsEmpty()?TEXT("Applies to this settler at world start."):error,error.IsEmpty()?Muted:Gold,Body);
    if(ui.button(end-325,foot+19,148,32,TEXT("Discard changes"))){
        reload(*camp,index);
        editor=false;
    }
    if(ui.button(end-161,foot+19,161,32,TEXT("Save and apply"),true) && save()) editor=false;
}
