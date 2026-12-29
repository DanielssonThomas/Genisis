// Inspect the visible Home rows before Sheet applies its measured ellipsis.
if(Page==6 && CheckFrame>=19 && CheckFrame%20==19 && CheckFrame<=99 && FParse::Param(FCommandLine::Get(),TEXT("ShelterTitleCheck"))){
    TitlePanelFrame=CheckFrame;
    auto visible=[&](const FString& label,const FString& value){
        for(int i=start;i<start+count;++i)
            if(rows[i].name==label && rows[i].value==value) return true;
        return false;
    };
    const bool shared=CheckFrame==39 || CheckFrame==59;
    FString expectedTitle=shared?resident(0)+TEXT(", ")+resident(1):resident(CheckFrame==19?0:2);
    bool correct=Selected==0 && Inspect && InspectorSlide>=.999f &&
        visible(TEXT("Site title"),expectedTitle) && visible(TEXT("Guest"),resident(1));
    int proposals=0,extracts=0;
    for(int i=0;i<rows.Num();++i){
        const auto& item=rows[i];
        if(item.name==TEXT("Transfer to") || item.name==TEXT("Share with")) ++proposals;
        if(item.value.StartsWith(TEXT("Extract "))) ++extracts;
        if(item.name==TEXT("Site title") || item.name==TEXT("Transfer to") ||
           item.name==resident(1) || item.name==resident(3) || item.name==TEXT("Guest")){
            const float width=ui.measure(FStringView(item.value),ui.font(Body,true));
            if(item.name==TEXT("Site title") || item.name==TEXT("Transfer to"))
                correct &= visible(item.name,item.value);
            UE_LOG(LogTemp,Display,TEXT("Shelter Home frame=%d %s | %s width=%.1f/170 hover=%d"),
                CheckFrame,*item.name,*item.value,width,int(width>170));
        }
    }
    correct &= proposals==(CheckFrame==39?1:0);
    if(CheckFrame==39) correct &= visible(TEXT("Transfer to"),resident(2)+TEXT(" until ")+stamp(s.time+Clearing::Storm::offerWindow));
    const bool activeGrant=CheckFrame>=39 && CheckFrame<99;
    correct &= extracts==(activeGrant?2:0);
    if(activeGrant){
        FString term=TEXT("Extract ")+stamp(TitleGrantEnd);
        correct &= visible(resident(1),term) && visible(resident(3),term);
    }
    if(CheckFrame>=39) correct &= visible(resident(1),TEXT("Alter "));
    if(!correct){
        DesktopPassed=false;
        UE_LOG(LogTemp,Error,TEXT("Shelter Home frame %d failed visible terms or parties"),CheckFrame);
    }
}
