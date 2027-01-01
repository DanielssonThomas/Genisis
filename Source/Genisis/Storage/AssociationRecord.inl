void archiveAssociations(Record& r){
    r.list(associations,[&](Association& pact){
        r(pact.chair.delegate,pact.chair.camp,pact.partner.delegate,pact.partner.camp,
          pact.terms,pact.agreement,pact.spent,pact.hall,pact.region.first,pact.region.second);
    },unsigned(campCount()-1));
}
bool validAssociations(){
    for(auto& pact:associations){
        int actor=pact.chair.delegate,peer=pact.partner.delegate;
        if(actor<0 || actor>=size() || peer<0 || peer>=size() || sameCamp(actor,peer) ||
           pact.chair.camp!=campOf(actor) || pact.partner.camp!=campOf(peer) ||
           pact.terms<Charter::Cooperate || pact.terms>Charter::Unite ||
           (pact.spent && pact.terms!=Charter::Cooperate)) return false;
        for(auto& prior:associations){
            if(&pact==&prior) break;
            if(!compatiblePacts(prior,pact)) return false;
        }
        auto* receipt=fact(pact.agreement);
        if(!receipt || receipt->kind!=PoliticalPact || receipt->outcome!=1 || receipt->from!=actor ||
           receipt->to!=peer) return false;
        for(auto* row:{account(actor,peer),account(peer,actor)})
            if(!row || row->source>=0 || !row->verified()) return false;
        if(pact.hall==-1){
            if(pact.region!=Cell{}) return false;
        }else{
            // The building can cease to be usable. The signature remains historical.
            auto evidence=acknowledgements.find(pact.region);
            if(pact.terms==Charter::Cooperate || pact.hall!=actor || evidence==acknowledgements.end() ||
               !evidence->second.contains({peer,pact.chair.camp})) return false;
        }
    }
    for(auto& a:agreements) if(a.kind==PoliticalPact &&
        (a.care || a.started<0 || a.started>time || a.finished!=a.started || sameCamp(a.from,a.to) ||
         (a.outcome!=-1 && a.outcome!=1))) return false;
    return true;
}
