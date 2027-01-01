// Ordered sparse IDs allow retiring facts without renumbering anyone's evidence.
int lastAgreement=0;
Agreement* fact(int id){
    auto it=std::lower_bound(agreements.begin(),agreements.end(),id,
        [](const Agreement& a,int key){return a.id<key;});
    return it!=agreements.end() && it->id==id?&*it:nullptr;
}
struct Digest {
    int day=-1,counts[8]{};
};
Digest digest[10];
void countReport(int at,int topic,int count=1){
    auto& d=digest[at/720%10];
    if(d.day!=at/720) d={at/720};
    d.counts[topic]+=count;
}
void retireFacts(int pendingCare=0){
    std::set<int> keep{pendingCare};
    for(auto& pact:associations) keep.insert(pact.agreement);
    for(auto& home:agreements) if(home.kind==SharedHome){
        keep.insert(home.id);
        keep.insert(home.care);
    }
    for(auto& p:people){
        keep.insert(p.obligation);
        for(auto& link:p.ties){
            keep.insert(link.breach);
            keep.insert(link.apology);
            keep.insert(link.evidence.begin(),link.evidence.end());
        }
        for(auto& line:p.story){
            auto sep=line.find(" / ");
            if(sep!=std::string::npos) keep.insert(std::atoi(line.c_str()+sep+3));
        }
    }
    for(auto& e:events){
        auto sep=e.text.find('#');
        if(sep!=std::string::npos) keep.insert(std::atoi(e.text.c_str()+sep+1));
    }
    std::erase_if(agreements,[&](auto& a){
        return a.id<=lastAgreement-128 && a.outcome && !keep.contains(a.id);
    });
}
void trimReports(){
    constexpr size_t limit=960;
    if(events.size()<limit) return;
    // Open promises live in the facts table. Summaries are counted on arrival.
    events.erase(events.begin(),events.end()-(limit-64));
}
