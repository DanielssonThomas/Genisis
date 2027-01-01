// Persist only unsettled accounts. Settling moves real stock and erases the
// account in the same tick, so no outstanding balance survives a second time.
void archiveIncidents(Record& r){
    std::set<std::array<int,3>> pending;
    auto reject=[&](){r.data.setstate(std::ios::failbit);};
    auto valid=[&](int actor){return actor>=0 && actor<size();};
    r.list(incidents,[&](SiteIncident& row){
        r(row.site,row.actor,row.right,row.seen,row.challenger);
        if(!r.data || !valid(row.site) || !valid(row.actor) ||
           (row.right!=Alter && row.right!=Extract) || row.seen<0 || row.seen>time ||
           row.challenger< -1 || row.challenger>=size() || row.challenger==row.actor ||
           !pending.insert({row.site,row.actor,row.right}).second) return reject();
        std::set<int> seen;
        r.list(row.informed,[&](int& person){
            r(person);
            if(!valid(person) || person==row.actor || !seen.insert(person).second) reject();
        },unsigned(size()));
        if(row.informed.empty() || (row.challenger>=0 && !row.knows(row.challenger))) reject();
    });
}
