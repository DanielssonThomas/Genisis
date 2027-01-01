// Positions are in world metres. Line of sight and earshot are independent.
std::vector<double> facing{};
ActorSet visitors,approaching,noticed;

// Batch the search for fixed obstructions around each observer. A trunk that
// could touch a sight line lies within the sight radius plus its own width.
// The extra travel margin keeps that guarantee between scheduled surveys.
enum class StandChecks { Scheduled, Exhaustive };
struct StandSurvey {
    static constexpr double margin=6;
    Point origin{};
    int due=-1;
    std::vector<Point> trunks;
    bool covers(Point at) const {
        return fabs(at.x-origin.x)<=margin && fabs(at.y-origin.y)<=margin;
    }
};
std::vector<StandSurvey> surveys;
bool surveying=false;
void refreshSurveys(){
    surveys.resize(size());
    for(int i=0;i<size();++i){
        if(!member(i)) continue;
        auto& pending=surveys[i];
        auto at=people[i].pos;
        if(time<pending.due && pending.covers(at)) continue;
        pending.origin=at;
        // Spread the five-second refresh across roster slots. Crossing the
        // margin can interrupt a batch earlier, including between two actions.
        pending.due=time+5-(time+i)%5;
        pending.trunks.clear();
        constexpr double range=sightRange+StandSurvey::margin+.3;
        for(int k=0;k<90;k++){
            auto tree=trees[k].pos;
            if(fabs(tree.x-at.x)<range && fabs(tree.y-at.y)<range) pending.trunks.push_back(tree);
        }
        nearbyTrunks(at,range,[&](Point tree){pending.trunks.push_back(tree);});
    }
}

bool sees(const Person& p,Point point) const {
    double d=p.pos.distance(point);
    if(d>sightRange) return false;
    if(!fireside || d<.01) return true;
    double angle=facing[p.id-1];
    if((point.x-p.pos.x)*cos(angle)+(point.y-p.pos.y)*sin(angle)<-1.e-8*d) return false;
    auto blocks=[&](Point center,double radius){
        return center.distance(point)>.01 && p.pos.distance(center)>radius &&
            !misses(p.pos,point,center,radius);
    };
    for(auto& q:people) if(q.work && blocks(q.site,1.8)) return false;
    // Each observer still checks their own ray. A meeting, turn, choice or
    // move out of the surveyed area falls through to the complete scan.
    int i=p.id-1;
    if(surveying && i>=0 && i<int(surveys.size()) && p.task!=Think && !waiting[i] &&
       !talking() && !tactical() && surveys[i].due>=time && surveys[i].covers(p.pos)){
        for(auto spot:surveys[i].trunks)
            if(fabs(spot.x-p.pos.x)<d+.3 && fabs(spot.y-p.pos.y)<d+.3 && blocks(spot,.23)) return false;
        return true;
    }
    for(int k=0;k<90;k++) if(blocks(trees[k].pos,.23)) return false;
    bool clear=true;
    nearbyTrunks(p.pos,d+.3,[&](Point t){if(blocks(t,.23)) clear=false;});
    return clear;
}
std::vector<std::pair<double,int>> visiblePeople(int i) const {
    std::vector<std::pair<double,int>> seen;
    auto& p=people[i];
    for(int j=0;j<size();++j) if(member(j) && i!=j &&
        (!talking() || listener>=0 || sameCamp(i,j)) && sees(p,people[j].pos))
        seen.emplace_back(p.pos.distance(people[j].pos),j);
    std::sort(seen.begin(),seen.end());
    return seen;
}
bool beside(int i,int j) const {
    auto seen=visiblePeople(i);
    for(auto [distance,k]:seen) if(j==k) return distance<=2. && distance<=seen.front().first+.05;
    return false;
}
std::string viewData(int i) const {
    auto& p=people[i];
    std::ostringstream data;
    data<<std::fixed<<std::setprecision(1)<<" | View (metres, +x east +y south, 180 degrees, range 26). Position "
        <<p.pos.x<<","<<p.pos.y<<" heading "<<facing[i]*57.29578<<" degrees clockwise from east. Local terrain: "<<landscape(resourceRegion(p.pos))<<". Relative dx,dy:";
    auto at=[&](Point a){data<<" "<<a.x-p.pos.x<<","<<a.y-p.pos.y;};
    if(sees(p,{})){data<<" fire";at({});}
    const char* labels[]={"water","berries","stone","reeds"};
    for(int k=0;k<4;k++) if(sees(p,resources[k])){data<<" "<<labels[k];at(resources[k]);}
    if(shoreFishing()){
        if(p.rod) data<<" rod, casting practice "<<p.casts;
        for(int bank=0;bank<fishingBanks();++bank){
            auto spot=fishingBank(bank);
            if(sees(p,spot)){
                data<<(bank==coastBank?" sea shore":bank?" river bank":" lake shore");
                if(risingFish(p,bank)) data<<" rising fish";
                at(spot);
            }
        }
    }
    for(auto& animal:beasts){
        if(time<animal.awayUntil || !sees(p,animal.pos)) continue;
        data<<" "<<animal.species()<<" ("<<animal.activity<<", "<<(nursing(animal)?"Young":animal.threat());
        if(accompanied(p,animal)) data<<", young following";
        data<<")";
        at(animal.pos);
    }
    if(ecology() && !historicalTasting && productSpecies(Fungi)==PlantSpecies::Embercap && sees(p,productSite(Fungi))){
        data<<" "<<productSpec(Fungi).name;
        at(productSite(Fungi));
        data<<(p.triedWoodland?" (observed bitter raw)":" (untested)");
    }
    auto seen=visiblePeople(i);
    auto labelsForPeople=addresses(i);
    data<<" | Visible people, nearest first (only those marked beside you are adjacent):";
    if(seen.empty()) data<<" none";
    for(auto [distance,j]:seen){
        auto& q=people[j];
        data<<" person#"<<labelsForPeople[j]<<" "<<knownAs(i,j)<<" "<<distance<<"m";
        if(distance<=2. && distance<=seen.front().first+.05) data<<" [beside you]";
        data<<" dx,dy";at(q.pos);
        if(q.load) data<<" carrying logs";
    }
    data<<" | Objects dx,dy:";
    for(int j=0;j<size();j++){
        if(!member(j)) continue;
        auto& q=people[j];
        if((q.project.claimed()||q.work||q.wood) && sees(p,q.site)){
            data<<(q.work==180?" shelter":" build site");at(q.site);
        }
    }
    for(int k=0;k<int(trees.size());k++){
        auto& t=trees[k];
        if((k<90 || t.stock) && sees(p,t.pos)){
            data<<(k<90?" tree":" wood");
            if(!talking()) data<<"#"<<k;
            data<<" stock="<<t.stock;
            if(t.bearsFruit()) data<<" "<<plantSpec(t.fruit).name<<" harvest="<<(t.ripe(time,yearSeconds)?t.crop.units:0);
            at(t.pos);
        }
    }
    nearbyTrunks(p.pos,sightRange,[&](Point t){if(sees(p,t)){data<<" trunk";at(t);}});
    data<<(p.localRain?" rain":" dry");
    return data.str();
}
bool canNotice(int i) const {
    if(!adult(i)) return false;
    if(trips[i].guide>=0 || !hold || !turns || turn>=chatBudget || listener<0 || participant(i) || (noticed.contains(i))) return false;
    auto& p=people[i];
    return p.consent && !urgent(p) && !p.collapse && p.task!=Sleep && p.partner<0 &&
        p.job.type<0 && p.source<0 && !p.load && p.pos.distance(people[initiator].pos)<=12 &&
        (sees(p,people[initiator].pos) || sees(p,people[listener].pos));
}
void approachDiscussion(){
    for(int i=0;i<size();i++) tickStart[i]=people[i].pos;
    for(int i=0;i<size();i++){
        if(!adult(i)) continue;
        if(canNotice(i) && (!controlled[i] || fallback[i])){
            noticed.add(i);
            if(people[i].social>.56) approaching.add(i);
        }
        if(!approaching.contains(i) || !turns) continue;
        auto& p=people[i];
        Point center;
        int n=0;
        bool close=true;
        for(int j=0;j<size();j++) if(participant(j)){
            center.x+=people[j].pos.x;center.y+=people[j].pos.y;++n;
            close&=hears(i,j);
        }
        if(!close){travel(p,{center.x/n,center.y/n},1.15);continue;}
        visitors.add(i);approaching.remove(i);++turns;cooldown[i]=time+55;
        logEvent(i,Cooperation,"joined nearby discussion",initiator);
    }
}
static std::set<std::string> terms(const std::string& value){
    std::set<std::string> result;
    std::string word;
    static const std::set<std::string> filler={"the","and","that","this","you","your","what","with","for","are","let","can","about","really","how","would","could","have","our","just"};
    for(unsigned char ch:value+" "){
        if(ch>='A' && ch<='Z') ch+=32;
        if((ch>='a' && ch<='z') || ch>=128) word+=char(ch);
        else {
            if(word.size()>2 && !filler.count(word)) result.insert(word);
            word.clear();
        }
    }
    return result;
}
bool redundant(int i,const std::string& words,int parent) const {
    auto keys=terms(words);
    for(auto it=transcript.rbegin();it!=transcript.rend() && it->session==session;++it){
        if(!(it->audience.contains(i))) continue;
        if(it->words==words) return true;
        auto prior=terms(it->words);
        int common=0;
        for(auto& token:keys) common+=int(prior.count(token));
        bool sameThread=parent>0 && it->replyTo==parent;
        if(common>=3 && 200*common>=(sameThread?55:75)*int(keys.size()+prior.size())) return true;
    }
    return false;
}
