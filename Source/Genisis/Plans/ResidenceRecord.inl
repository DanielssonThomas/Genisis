// Founder IDs survive death. Never re-key a village to its current builder.
void archiveResidences(Record& r){
    unsigned count=unsigned(residences.size());
    r(count);
    auto reject=[&](){r.data.setstate(std::ios::failbit);};
    auto valid=[&](int i){return i>=0 && i<size();};
    if(!r.data || count>unsigned(size())) return reject();
    auto entry=residences.begin();
    for(unsigned n=0;n<count;++n){
        int i=-1,kind=-1;
        ResidencePlan plan;
        if(!r.reading){
            i=entry->first;
            plan=entry->second;
            kind=int(plan.choice);
            ++entry;
        }
        r(i,kind,plan.seam,plan.origin,plan.peer,plan.founder,plan.decided,plan.units,
          plan.timber,plan.travel,plan.collected,plan.supplied,plan.name);
        if(!r.data || !valid(i) || !valid(plan.origin) || !valid(plan.peer) || plan.peer==i ||
           plan.seam<0 || plan.seam>=int(deposits.size()) || kind<0 || kind>int(Residence::Stay) ||
           plan.founder<0 || plan.founder>size() || plan.decided<0 || plan.decided>time ||
           plan.units<1 || plan.units>9 || plan.timber<0 || plan.timber>6 || plan.travel<1 ||
           plan.collected<0 || plan.collected>3) return reject();
        plan.choice=Residence(kind);
        if((plan.choice==Residence::Village)!=bool(plan.founder) ||
           plan.collected>plan.batchLimit() ||
           (plan.founder==i+1)!=!plan.name.empty() ||
           (!plan.name.empty() && !NameOffer{plan.name,plan.name}.valid())) return reject();
        if(r.reading && !residences.emplace(i,std::move(plan)).second) return reject();
    }
    for(auto& [i,plan]:residences){
        if(!plan.founder) continue;
        auto* founder=residence(plan.founder-1);
        if(!founder || founder->founder!=plan.founder) return reject();
    }
}
