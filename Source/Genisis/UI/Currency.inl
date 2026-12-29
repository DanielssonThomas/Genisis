// The World sheet supplies layout, focus, pause and keyboard handling.
const auto& terms=s.currency;
const bool ready=s.currencyReady();
const bool adopted=terms.adopted();
const int candidate=adopted?terms.issuer-1:s.nominateIssuer();
ui.text(x,top+74,width,adopted?TEXT("Terms adopted"):terms.proposedAt>=0?
    TEXT("Proposal declined"):TEXT("Barter in use"),adopted?Mint:Gold,Section,true);
ui.text(x,top+105,width,TEXT("Bronze axe work   /   ")+FString(s.history.bronze.at>=0?TEXT("Complete"):TEXT("Pending"))+
    TEXT("       Settled exchanges   /   ")+number(terms.exchanges)+TEXT(" of ")+number(terms.requiredExchanges),Paper,Body);
ui.text(x,top+137,width,TEXT("Each unit requires ")+number(terms.bronzePerUnit)+TEXT(" bronze deposited with the issuer."),Paper,Body);
ui.text(x,top+162,width,TEXT("Settlers can decline. Food and timber barter stays open to everyone."),Muted,Body);
ui.box(x,top+189,width,1,Rule);
if(terms.proposedAt>=0){
    const auto& smith=s.people[terms.issuer-1];
    ui.text(x,top+218,width,str(terms.name)+TEXT("    /    ")+str(smith.fullName())+TEXT("   #")+number(terms.issuer),Gold,Section,true);
    ui.text(x,top+245,width,TEXT("Proposed issuer and name chosen by the camp"),Muted,Body);
    ui.text(x,top+279,width,TEXT("Accepted   /   ")+number(terms.accepted),Mint,Body,true);
    int declined=0;
    for(int i=0;i<s.size();++i) if(terms.opponents.contains(i)) ++declined;
    ui.text(x+170,top+279,width-170,TEXT("Declined   /   ")+number(declined),Gold,Body,true);
    int visible=FMath::Max(1,int((bottom-top-375)/24));
    if(key(EKeys::Up) || key(EKeys::MouseScrollUp)) --CurrencyOffset;
    if(key(EKeys::Down) || key(EKeys::MouseScrollDown)) ++CurrencyOffset;
    CurrencyOffset=FMath::Clamp(CurrencyOffset,0,FMath::Max(0,terms.accepted+declined-visible));
    int row=-CurrencyOffset;
    for(int i=0;i<s.size() && row<visible;++i){
        if(!terms.supporters.contains(i) && !terms.opponents.contains(i)) continue;
        if(row<0){++row;continue;}
        ui.text(x,top+316+row*24,width*.5f,str(s.people[i].fullName()),Paper,Body);
        bool joined=terms.accepts(s.people[i].id);
        ui.text(x+width*.5f,top+316+row*24,width*.5f,joined?TEXT("Accepted"):TEXT("Declined"),joined?Mint:Gold,Body);
        ++row;
    }
    if(terms.accepted+declined>visible)
        ui.text(right-185,bottom-32,185,TEXT("Scroll    /    ")+number(CurrencyOffset+1)+TEXT(" to ")+
            number(CurrencyOffset+visible),Muted,Body);
}
if(!adopted){
    if(ready && candidate>=0){
        if(ui.button(x,bottom-44,205,Control,TEXT("Ask for a vote"))){
            CurrencyOffset=0;
            s.proposeCurrency();
            Camp().Minds.Tape.currencyProposal(s);
        }
    } else {
        ui.text(x,bottom-36,width,ready?TEXT("Waiting for a willing smith."):
            TEXT("Complete bronze axe work and two exchanges to request a vote."),Muted,Body);
    }
}
