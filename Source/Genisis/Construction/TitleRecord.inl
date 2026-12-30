// Invoke after the roster and construction records at the integration schema.
// Decode into staging so a bad suffix cannot publish part of an agreement.
bool archiveTitles(Record& r){
    int count=int(titles.size());
    r(count);
    auto reject=[&](){r.data.setstate(std::ios::failbit);return false;};
    if(!r.data || count<0 || count>size()) return reject();
    std::map<int,SiteTitle> staged;
    auto next=titles.begin();
    for(int n=0;n<count;++n){
        int site=-1;
        SiteTitle entry;
        if(!r.reading){
            site=next->first;
            entry=next->second;
            ++next;
        }
        r(site);
        r.list(entry.holders,[&](int& actor){r(actor);},unsigned(size()));
        r.list(entry.grants,[&](SiteGrant& g){r(g.issuer,g.recipient,g.rights,g.until);});
        r(entry.candidate,entry.replace,entry.expires);
        r.list(entry.approvals,[&](int& actor){r(actor);},unsigned(size()));
        if(!r.data || !validTitle(site,entry)) return reject();
        if(r.reading && !staged.emplace(site,std::move(entry)).second) return reject();
    }
    if(r.reading) titles.swap(staged);
    return true;
}
