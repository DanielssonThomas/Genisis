// One account per listener and visitor. Reports may outlive their source.
// Never turn an old claim into a fact merely because the checkpoint loads.
void archiveContacts(Record& r){
    std::set<std::pair<int,int>> keys;
    auto valid=[&](int actor){return actor>=0 && actor<size();};
    r.list(introductions,[&](Introduction& row){
        r(row.observer,row.visitor,row.claim,row.witness,row.source,row.response,row.standing,row.observed,row.called,row.corrected);
        if(!r.data || !valid(row.observer) || !valid(row.visitor) || sameCamp(row.observer,row.visitor) ||
           row.observed<0 || row.observed>time || row.claim<0 || row.claim>=campCount() || row.called.empty() || row.called.size()>128 ||
           row.response<0 || row.response>2 || row.standing< -1 || row.standing>1 ||
           (row.source!=-1 && (!valid(row.source) || row.source==row.observer ||
             !sameCamp(row.source,row.observer) || row.response)) ||
           (row.witness!=-1 && (!valid(row.witness) || row.witness==row.visitor ||
             !sameCamp(row.visitor,row.witness) || (row.claim!=campOf(row.visitor) && !row.corrected))) ||
           !keys.emplace(row.observer,row.visitor).second) r.data.setstate(std::ios::failbit);
    },unsigned(size()*size()));
}
