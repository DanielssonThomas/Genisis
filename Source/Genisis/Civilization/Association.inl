// Only the two named delegates opt in. A common chair and charter motion
// identify the polity. Neither a successor nor a new resident inherits a vote.
struct Association {
    CampParty chair,partner;
    int terms=0,agreement=0;
    bool spent=false;
    int hall=-1;
    Cell region{};
    bool signedBy(int actor) const {return actor==chair.delegate || actor==partner.delegate;}
    bool citizen(int actor) const {return terms!=Charter::Cooperate && signedBy(actor);}
    bool mayCall(int actor) const {
        return !spent && signedBy(actor) && (terms!=Charter::Unite || actor==chair.delegate);
    }
    const char* jurisdiction() const {
        if(terms==Charter::Cooperate) return spent?"Survey used":"One joint survey";
        return terms==Charter::Unite?"Chair calls surveys":"Either calls surveys";
    }
};
std::vector<Association> associations;

int associationPartner(int actor,unsigned selection) const {
    std::vector<int> choices;
    for(auto& row:introductions)
        if(row.observer==actor && row.source<0 && row.verified() && nearby(actor,row.visitor))
            choices.push_back(row.visitor);
    return choices.empty()?-1:choices[selection%choices.size()];
}
std::string settlementName(int actor) const {
    auto name=villageName(actor);
    return name.empty()?"Camp "+std::to_string(campOf(actor)+1):name;
}
bool hallRecognized(const Association& pact) const {
    if(pact.hall<0 || !member(pact.hall) || !people[pact.hall].consent ||
       !member(pact.partner.delegate) || !people[pact.partner.delegate].consent ||
       !holdsTitle(pact.hall,pact.hall) || !willingTitle(pact.hall) ||
       claimCell(people[pact.hall].site)!=pact.region) return false;
    auto claim=regionClaim(pact.region.first,pact.region.second);
    auto homes=claim.homes.find(pact.chair.camp);
    if(homes==claim.homes.end() || std::find(homes->second.begin(),homes->second.end(),pact.hall)==homes->second.end())
        return false;
    auto signature=std::pair{pact.partner.delegate,pact.chair.camp};
    return std::find(claim.signatures.begin(),claim.signatures.end(),signature)!=claim.signatures.end();
}

private:
// A town can join one polity. Additional towns sign the same terms with
// its original chair. A completed one-off invitation has no further force.
static bool compatiblePacts(const Association& prior,const Association& proposal){
    return prior.partner.camp!=proposal.chair.camp && prior.partner.camp!=proposal.partner.camp &&
        prior.chair.camp!=proposal.partner.camp &&
        (prior.chair.camp!=proposal.chair.camp ||
         (prior.chair.delegate==proposal.chair.delegate && prior.terms==proposal.terms));
}
bool associationBallot(int actor,int other,int motion){
    auto& law=councilFor(actor).charter;
    WorkBallot tally;
    for(int i=0;i<size();++i){
        if(!adult(i) || !sameCamp(actor,i) || (law.form!=Charter::Assembly && !law.seated(i))) continue;
        ++tally.voters;
        // A voter considers their own representative, not a stranger's private record.
        if(civicPower(i,Charter::Work) && civicSupport(i,actor,Charter::Work,0) &&
           (motion!=Charter::Unite || civicSupport(i,actor,Charter::Nominee,0))) ++tally.yes;
    }
    bool passed=acceptsTerms(actor,other) && tally.passed(law.form==Charter::Council && law.unanimous,tally.yes);
    logEvent(actor,passed?Strategy:Refused,std::string(Charter::label(motion))+(passed?" agreed / ":" declined / ")+
        std::to_string(tally.yes)+" of "+std::to_string(tally.voters),other);
    return passed;
}
bool askAssociation(int actor,int peer,int motion){
    if(!fireside || talking() || tactical() || !localContacts() || sameCamp(actor,peer) ||
       !canDiscussUse(actor,peer) || !authorizedParty(actor,peer,false) || !authorizedParty(peer,actor,false)) return false;
    if(motion==Charter::Recognize)
        return localClaimEvidence(peer,actor) && acceptsTerms(peer,actor) && acknowledgeClaim(peer,actor);
    if(motion==Charter::JointSurvey){
        for(auto& pact:associations) if(pact.mayCall(actor) && pact.signedBy(peer)){
            if(!acceptsTerms(actor,peer) || !acceptsTerms(peer,actor)) return false;
            // Each council votes and invites its own volunteers. Either may refuse.
            bool local=approveSurvey(actor,Survey::crewLimit);
            bool remote=approveSurvey(peer,Survey::crewLimit);
            if(!local && !remote) return false;
            pact.spent=pact.terms==Charter::Cooperate;
            logEvent(actor,Cooperation,"Joint survey requested #"+std::to_string(pact.agreement),peer);
            return true;
        }
        return false;
    }
    Association proposal{{actor,campOf(actor)},{peer,campOf(peer)},motion};
    for(auto& prior:associations)
        if(!prior.spent && !compatiblePacts(prior,proposal)) return false;
    bool local=associationBallot(actor,peer,motion);
    bool remote=associationBallot(peer,actor,motion);
    proposal.agreement=promise(actor,peer,PoliticalPact);
    auto& receipt=agreements.back();
    receipt.outcome=local && remote?1:-1;
    receipt.finished=time;
    for(int signer:{actor,peer}) people[signer].remember(std::string(Charter::label(motion))+
        (receipt.outcome==1?" agreed #":" declined #")+std::to_string(receipt.id));
    if(receipt.outcome!=1) return true;
    // Record a single, already witnessed regional claim. A new signature
    // elsewhere cannot expand this agreement, even if the builder moves.
    proposal.hall=actor;
    proposal.region=claimCell(people[actor].site);
    if(motion==Charter::Cooperate || claimCell(people[actor].pos)!=proposal.region ||
       claimCell(people[peer].pos)!=proposal.region || !hallRecognized(proposal)){
        proposal.hall=-1;
        proposal.region={};
    }
    std::erase_if(associations,[](const auto& prior){return prior.spent;});
    associations.push_back(proposal);
    return true;
}
public:
