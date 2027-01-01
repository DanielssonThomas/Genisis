void archiveTreaties(Record& r){
    r(silverLeft);
    if(silverLeft<0 || silverLeft>SilverReserve){r.data.setstate(std::ios::failbit);return;}
    std::set<int> guests;
    r.list(treaties,[&](Treaty& row){
        auto& host=row.host;
        auto& guest=row.guest;
        r(host.delegate,host.camp,guest.delegate,guest.camp,row.signedAt,row.until,row.mining,row.delivered);
        auto validParty=[&](const CampParty& party){
            return party.delegate>=0 && party.delegate<size() && party.camp==campOf(party.delegate);
        };
        if(!r.data || !validParty(host) || !validParty(guest) || host.camp==guest.camp ||
           row.signedAt<0 || row.signedAt>time || row.until-1LL*row.signedAt!=Charter::term ||
           row.delivered<0 || row.delivered>1 || (row.mining && row.delivered) ||
           !guests.insert(guest.delegate).second) r.data.setstate(std::ios::failbit);
    },unsigned(size()));
}
bool validSilverWork(int index) const {
    auto& p=people[index];
    auto& job=p.job;
    if(p.task!=Think || job.other!=-1 || job.skill<0 || job.skill>size() || !p.knowsSeam(silverSeam()) ||
       job.remaining>metalSeconds(MineTin) || !adult(index) || restrictedWork(index) || p.payer || p.obligation) return false;
    for(auto& row:treaties) if(row.guest.delegate==index && row.mining)
        return row.host.delegate+1==job.skill;
    return !job.skill;
}
bool validSilver(int schema) {
    int balance=silverLeft;
    for(auto& p:people){
        if(p.silver<0 || p.silver>SilverReserve-balance ||
           (schema<TreatySchema && (p.silver || p.offer.goods.kind==Good::Silver || p.job.type==MineSilver))) return false;
        balance+=p.silver;
        if(p.offer.goods.kind==Good::Silver){
            if(p.offer.goods.units<0 || p.offer.goods.units>SilverReserve-balance) return false;
            balance+=p.offer.goods.units;
        }
        for(auto& d:p.deposits) if(d.goods.kind==Good::Silver){
            if(schema<TreatySchema || d.goods.units<=0 || d.goods.units>SilverReserve-balance) return false;
            balance+=d.goods.units;
        }
    }
    std::set<int> pending;
    int paid=0;
    for(auto& row:treaties){
        paid+=2*row.delivered;
        if(paid>SilverReserve-silverLeft) return false;
        int host=row.host.delegate,guest=row.guest.delegate;
        if(row.mining){
            auto* a=fact(row.mining);
            if(!a || a->kind!=SilverShift || a->from!=guest || a->to!=host || a->outcome || a->finished ||
               a->started<row.signedAt || a->started>time || a->started>=row.until || !pending.insert(a->id).second)
                return false;
        }
        if(!account(host,guest) || !account(host,guest)->verified() ||
           !account(guest,host) || !account(guest,host)->verified()) return false;
        if(row.mining && row.until>time && member(guest) && member(host) && !validPassage(row)) return false;
    }
    for(auto& a:agreements) if(a.kind==SilverShift){
        if(schema<TreatySchema || a.care || a.started<0 || a.started>time ||
           a.from<0 || a.to<0 || a.from>=size() || a.to>=size() || sameCamp(a.from,a.to) ||
           (a.outcome==0 && !pending.contains(a.id)) || (a.outcome &&
           (a.finished<a.started || a.finished>time || (a.outcome!=1 && a.outcome!=-1)))) return false;
    }
    return balance==SilverReserve;
}
