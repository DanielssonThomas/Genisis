// The World sheet supplies layout, focus, pause and keyboard handling.
const int marketCamp=Selected>=0 && Selected<s.size()?s.campOf(Selected):0;
const auto& market=s.council(marketCamp);
const auto& terms=market.currency;
if(s.campCount()>1)
    ui.text(x+150,top+22,width-150,TEXT("Camp ")+number(marketCamp+1),Gold,Body,true);
const bool ready=s.currencyReady(marketCamp);
const bool adopted=terms.adopted();
const int candidate=adopted?terms.issuer-1:s.nominateIssuer(marketCamp);
ui.text(x,top+74,adopted?width-160:width,adopted?TEXT("Terms adopted"):terms.proposedAt>=0?
    TEXT("Proposal declined"):TEXT("Barter in use"),adopted?Mint:Gold,Section,true);
if(adopted){
    MarketToggle=FVector2D(right-76,top+72)*ui.scale;
    if(ui.button(right-152,top+59,152,Control,MarketOpen?TEXT("View charter"):TEXT("Payments"))){
        MarketOpen=!MarketOpen;
        MarketBuyer=MarketSeller=-1;
        ReceiptOffset=0;
    }
}
if(!adopted || !MarketOpen){
    ui.text(x,top+105,width,TEXT("Bronze axe work   /   ")+FString(s.bronzeWork(marketCamp).at>=0?TEXT("Complete"):TEXT("Pending"))+
        TEXT("       Settled exchanges   /   ")+number(terms.exchanges)+TEXT(" of ")+number(terms.requiredExchanges),Paper,Body);
    ui.text(x,top+137,width,TEXT("Each unit requires ")+number(terms.bronzePerUnit)+TEXT(" bronze deposited with the issuer."),Paper,Body);
    ui.text(x,top+162,width,TEXT("Settlers can decline. Food and timber barter stays open to everyone."),Muted,Body);
    ui.box(x,top+189,width,1,Rule);
}
if(adopted && MarketOpen){
    const int issuer=terms.issuer-1;
    const auto& rows=market.receipts;
    if(!s.sameCamp(MarketBuyer,issuer)) MarketBuyer=issuer;
    auto nextSeller=[&](int from){
        for(int k=1;k<s.size();++k){
            int j=(from+k)%s.size();
            if(j!=MarketBuyer && s.nearby(MarketBuyer,j) && s.people[j].sticks &&
               s.acceptsUnitOffer(MarketBuyer,j)) return j;
        }
        for(int k=1;k<s.size();++k){
            int j=(MarketBuyer+k)%s.size();
            if(s.sameCamp(MarketBuyer,j)) return j;
        }
        return MarketBuyer;
    };
    if(!s.sameCamp(MarketSeller,issuer) || MarketBuyer==MarketSeller) MarketSeller=nextSeller(MarketBuyer);
    auto choose=[&](int& actor,float y,FString role,bool seller){
        if(seller){
            MarketPrevious=FVector2D(x+17,y+13)*ui.scale;
            MarketNext=FVector2D(x+57,y+13)*ui.scale;
        }
        auto cycle=[&](int step){
            do{actor=(actor+s.size()+step)%s.size();}while(!s.sameCamp(actor,issuer) || (seller && actor==MarketBuyer));
        };
        if(ui.button(x,y,34,Control,TEXT("<"))) cycle(-1);
        if(ui.button(x+40,y,34,Control,TEXT(">"))) cycle(1);
        const auto& p=s.people[actor];
        ui.text(x+86,y+13,width*.46f-86,role+who(p),Paper,Body,true);
        ui.text(x+width*.46f,y+13,width*.54f,TEXT("Units  ")+number(s.balance(actor))+TEXT("     /     Bronze  ")+
            number(p.bronze)+TEXT("     /     Sticks  ")+number(p.sticks)+TEXT("     /     ")+
            (terms.accepts(p.id)?TEXT("Joined"):TEXT("Outside")),terms.accepts(p.id)?Mint:Gold,Body);
    };
    ui.text(x,top+107,width,str(terms.name)+TEXT("    /    Issuer  ")+who(s.people[issuer]),Gold,Section,true);
    ui.text(x,top+138,width,TEXT("Issued  ")+number(terms.issued)+TEXT("     /     Retired  ")+number(terms.retired)+
        TEXT("     /     In use  ")+number(terms.issued-terms.retired)+TEXT("     /     Bronze on deposit  ")+number(terms.reserve),Paper,Body);
    ui.text(x,top+163,width,TEXT("Sales  ")+number(terms.sales)+TEXT("     /     Declined  ")+number(terms.declines)+
        TEXT("     /     One bronze backs each unit."),Muted,Body);
    ui.text(x,top+188,width,TEXT("For a sale, choose a holder and a seller. Deposits and redemptions use the issuer."),Muted,Secondary);
    const int prior=MarketBuyer;
    choose(MarketBuyer,top+210,TEXT("Holder    "),false);
    if(MarketBuyer!=prior) MarketSeller=nextSeller(MarketBuyer);
    choose(MarketSeller,top+244,TEXT("Seller    "),true);
    auto request=[&](Storm::UnitAction action,int peer,float left,float w,const TCHAR* label){
        auto q=s.unitRequest(action,MarketBuyer,peer);
        if(auto why=s.unitBlocker(q)){
            ui.text(left,top+300,w,label,Muted,Body,false,1);
            ui.text(left,top+317,w,str(why),Gold,Secondary,false,1);
        }else{
            FVector2D pixel=FVector2D(left+w/2,top+303)*ui.scale;
            if(action==Storm::DepositUnit) MarketDeposit=pixel;
            if(action==Storm::OfferUnit) MarketSale=pixel;
            if(ui.button(left,top+290,w,Control,label) && s.settleUnit(q)){
                Camp().Minds.Tape.payment(s,q);
                ReceiptOffset=0;
            }
        }
    };
    const float cell=(width-16)/3;
    request(Storm::DepositUnit,issuer,x,cell,TEXT("Deposit 1 bronze"));
    request(Storm::RedeemUnit,issuer,x+cell+8,cell,TEXT("Redeem 1 unit"));
    request(Storm::OfferUnit,MarketSeller,x+2*(cell+8),cell,TEXT("Offer 1 unit for a stick"));
    ui.text(x,top+336,width,TEXT("Meet within 3 m while free and willing. The seller may decline. Food barter remains open."),Muted,Body);
    ui.box(x,top+356,width,1,Rule);
    int visible=FMath::Max(1,int((bottom-top-397)/26));
    if(key(EKeys::Up) || key(EKeys::MouseScrollUp)) ++ReceiptOffset;
    if(key(EKeys::Down) || key(EKeys::MouseScrollDown)) --ReceiptOffset;
    ReceiptOffset=FMath::Clamp(ReceiptOffset,0,FMath::Max(0,int(rows.size())-visible));
    ui.text(x,top+375,width,rows.empty()?TEXT("No deposits yet"):TEXT("Receipts    /    Scroll for earlier exchanges"),Mint,Body,true);
    for(int k=0;k<visible && k+ReceiptOffset<int(rows.size());++k){
        const auto& r=rows[rows.size()-1-k-ReceiptOffset];
        FString line=TEXT("#")+number(r.sequence)+TEXT("    ")+stamp(r.at)+TEXT("    ")+who(s.people[r.actor]);
        if(r.action==Storm::DepositUnit) line+=TEXT(" deposited 1 bronze for 1 unit");
        else if(r.action==Storm::RedeemUnit) line+=TEXT(" retired 1 unit for 1 bronze");
        else line+=(r.action==Storm::OfferUnit?TEXT(" paid 1 unit for 1 stick to "):TEXT(" declined by "))+
            who(s.people[r.peer])+TEXT("   /   agreement #")+number(r.agreement);
        ui.text(x,top+403+26*k,width,line,r.action==Storm::DeclinedUnit?Gold:Paper,Body);
    }
    return;
}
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
            s.proposeCurrency(marketCamp);
            Camp().Minds.Tape.currencyProposal(s,marketCamp);
        }
    } else {
        ui.text(x,bottom-36,width,ready?TEXT("Waiting for a willing smith."):
            TEXT("Complete bronze axe work and two exchanges to request a vote."),Muted,Body);
    }
}
