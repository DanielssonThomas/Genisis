// Inspect the visible Home rows before Sheet applies its measured ellipsis.
if(Page==6 && ((CheckFrame>=19 && CheckFrame%20==19 && CheckFrame<=99) || CheckFrame==109) &&
   FParse::Param(FCommandLine::Get(),TEXT("ShelterTitleCheck"))){
    TitlePanelFrame=CheckFrame;
    auto visible=[&](const FString& label,const FString& value){
        for(int i=start;i<start+count;++i)
            if(rows[i].name==label && rows[i].value==value) return true;
        return false;
    };
    const bool shared=CheckFrame==39 || CheckFrame==59;
    bool correct=Selected==0 && Inspect && InspectorSlide>=.999f && visible(TEXT("Guest"),resident(1));
    int titleRows=0,proposals=0,extracts=0;
    for(int i=0;i<rows.Num();++i){
        const auto& item=rows[i];
        if(item.name==TEXT("Site title")) ++titleRows;
        if(item.name==TEXT("Transfer to") || item.name==TEXT("Share with")) ++proposals;
        if(item.value.StartsWith(TEXT("Extract "))) ++extracts;
        if(item.name==TEXT("Site title") || item.name==TEXT("Transfer to") ||
           item.name==resident(1) || item.name==resident(3) || item.name==TEXT("Guest")){
            const float width=ui.measure(FStringView(item.value),ui.font(Body,true));
            // Match Sheet::text's bold Home value column. Hover cannot recover a missing ID at a glance.
            correct &= i>=start && i<start+count && width<=170;
            if(CheckFrame==109 && item.name==TEXT("Site title")){
                const FString suffix=FString::Printf(TEXT("  #%02d"),s.people[2].id);
                const FString fullHolder=resident(2);
                correct &= ui.measure(FStringView(fullHolder),ui.font(Body,true))>170 &&
                    item.value.StartsWith(TEXT("Alex")) && item.value.EndsWith(suffix);
            }
            UE_LOG(LogTemp,Display,TEXT("Shelter Home frame=%d %s | %s width=%.1f/170 hover=%d"),
                CheckFrame,*item.name,*item.value,width,int(width>170));
        }
    }
    if(shared){
        correct &= (titleRows==1 && visible(TEXT("Site title"),resident(0)+TEXT(", ")+resident(1))) ||
                   (titleRows==2 && visible(TEXT("Site title"),resident(0)) && visible(TEXT("Site title"),resident(1)));
    } else {
        correct &= titleRows==1;
        if(CheckFrame!=109) correct &= visible(TEXT("Site title"),resident(CheckFrame==19?0:2));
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
