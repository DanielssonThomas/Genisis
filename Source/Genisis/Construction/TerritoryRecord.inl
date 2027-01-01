// Only work and declarations need a record. Occupants and terms already have owners.
void archiveTerritory(Record& r){
    int count=int(regionalUse.size());
    auto next=regionalUse.begin();
    r(count);
    auto reject=[&](){r.data.setstate(std::ios::failbit);};
    auto validCell=[&](Cell key){
        int limit=resourceCell(mapRadius());
        return key.first>=-limit-1 && key.first<=limit && key.second>=-limit-1 && key.second<=limit;
    };
    if(!r.data || count<0 || count>200000) return reject();
    for(int n=0;n<count;++n){
        Cell key{};
        if(!r.reading) key=next->first;
        r(key.first,key.second);
        if(!r.data || !validCell(key) || (r.reading && regionalUse.contains(key))) return reject();
        std::set<int> seen;
        auto& rows=regionalUse[key];
        r.list(rows,[&](RegionalUse& row){
            r(row.worker,row.visits);
            if(row.worker<0 || row.worker>=size() || row.visits<1 || row.visits>2 ||
               !seen.insert(row.worker).second) reject();
        },unsigned(size()));
        if(!r.data || rows.empty()) return reject();
        if(!r.reading) ++next;
    }
    int total=0;
    for(auto& [cell,group]:acknowledgements) total+=int(group.size());
    r(total);
    if(!r.data || total<0 || total>200000) return reject();
    auto entry=[&](Cell key,int signer,int party){
        r(key.first,key.second,signer,party);
        if(!r.data || !validCell(key) || signer<0 || signer>=size() || party<0 || party>=campCount() ||
           (r.reading && !acknowledgements[key].emplace(signer,party).second)) reject();
    };
    if(r.reading){
        for(int n=0;n<total && r.data;++n) entry({},-1,-1);
    }else for(auto& [cell,group]:acknowledgements)
        for(auto [signer,party]:group) entry(cell,signer,party);
}
