// Stage only the opening conditions used by Tools/CampPartitionTest's
// independentCharter. Cast both ballots and deposit through the World sheet.
static bool PrepareCampMarkets(Clearing::Storm& s){
    using namespace Clearing;
    s.settle(2);
    s.turns=s.hold=0;
    for(int i=0;i<s.size();++i){
        auto& p=s.people[i];
        p.trust=s.campOf(i)?1.:0.;
        p.consent=p.pack=true;
        p.hunger=p.thirst=p.tired=.2;
        for(auto& tie:p.ties) tie.trust=tie.thanks=tie.anger=0;
    }
    for(int c=0;c<2;++c){
        std::vector<int> members;
        for(int i=0;i<s.size();++i) if(s.campOf(i)==c) members.push_back(i);
        if(members.size()!=4) return false;
        int smith=members[0],buyer=members[2],seller=members[3];
        auto& maker=s.people[smith];
        maker.metalworking=true;
        ++maker.smelts;
        ++s.freshBatches;
        s.history.batches.push_back({s.time,smith});
        s.deposits[0].units-=9;
        --s.deposits[1].units;
        maker.bronze=10;
        s.controlled[smith]=true;
        s.bronzeJob(smith,Storm::History::Brace);
        s.people[buyer].gatherFood(s.time);
        Inventory::Batch stick{Inventory::Good::Stick,1};
        stick.species.add(Oak,1);
        s.people[seller].receiveStock(stick);
        if(!s.trade(buyer,seller,"barter-timber") || !s.trade(seller,buyer,"barter-timber") ||
           !s.currencyReady(c) || s.nominateIssuer(c)!=smith) return false;
    }
    return true;
}

static const TCHAR* CheckCampWallets(Clearing::Storm& s){
    const auto& remote=s.council(1);
    const auto& terms=remote.currency;
    const int smith=s.nominateIssuer(1);
    if(smith<0 || !terms.adopted() || terms.issuer!=smith+1 || terms.accepted!=s.campSize(1) ||
       terms.reserve!=1 || terms.issued!=1 || remote.receipts.size()!=1 ||
       remote.receipts.front().actor!=smith || remote.receipts.front().peer!=smith ||
       remote.receipts.front().action!=Clearing::Storm::DepositUnit || s.people[smith].bronze!=9)
        return TEXT("off-origin issuer or reserve");
    if(s.currency.proposedAt<0 || s.currency.adopted() || s.currency.accepted ||
       s.currency.issuer!=s.nominateIssuer()+1 || s.currency.reserve || s.currency.issued || !s.receipts.empty())
        return TEXT("origin refusal or reserve");
    for(int i=0;i<s.size();++i){
        if(s.balance(i)!=int(i==smith) || terms.accepts(i+1)!=(s.campOf(i)==1) ||
           s.currency.opponents.contains(i)!=(s.campOf(i)==0))
            return TEXT("foreign vote or wallet");
    }
    return nullptr;
}
