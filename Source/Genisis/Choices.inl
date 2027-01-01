// Simulation-owned menu. Targets are local IDs, never pointers or instructions.
struct Choice {
    std::string action;
    int target=0;
    std::string token() const {
        if(action=="delegate" || Storm::suggestion(action)){
            std::string label=std::string("My job = ")+Storm::duty(target);
            if(int request=Storm::suggestion(action)) label+=" | Request = "+std::string(Storm::duty(request));
            return label;
        }
        return action+":"+std::to_string(target);
    }
    bool operator==(const Choice&) const = default;
};
#include "Inventory/GearChoices.inl"
struct Event {
    int at,actor,other,topic,count;
    Point location;
    std::string text;
};
enum Topic { Shelter, Needs, Moves, Cooperation, Refused, Learning, Promises, Strategy };
std::vector<Event> events;
#include "Retention.inl"
static constexpr int offerWindow=20;
struct Proposal {
    int sender=-1,expires=0;
    Choice choice;
};
std::vector<Proposal> inbox{};
std::vector<ActorSet> recipients{};
bool awaitingAnswer(int i) const {
    if(!recipients[i]) return false;
    for(int j=0;j<size();j++){
        if(controlled[j] && inbox[j].sender==i && inbox[j].expires>=time && nearby(i,j)) return true;
    }
    return false;
}
bool nearby(int i,int j) const {
    return adult(i) && adult(j) && i!=j && people[i].pos.distance(people[j].pos)<=3 && available(j) &&
        people[j].task==Think && people[j].consent;
}
#include "Civilization/Treaties.inl"
#include "Civilization/Silver.inl"
bool canOffer(int i,int j,const std::string& verb) const {
    if(i<0 || j<0 || i>=size() || j>=size() || !nearby(i,j) || people[i].task!=Think ||
       !available(i) || !people[i].consent) return false;
    if(treatyAction(verb)) return treatyOffer(i,j,verb=="offer-silver");
    auto& p=people[i];
    auto& q=people[j];
    if(verb.starts_with("teach-")){
        for(int k=Branches;k<Footings;k++) if(verb.substr(6)==recipes[k].name)
            return canWorkTogether(i,j) && canTeach(i,j,k);
        return false;
    }
    if(priced(verb)) return canTrade(i,j,verb);
    if(verb=="design") return canWorkTogether(i,j) && canDesign(i,j);
    if(verb=="haul"){
        int id=nearestWood(i);
        return canHaul(i,j,id) && (controlled[j] || q.assist(i)>=.55);
    }
    if(verb.starts_with("home-")) return homeOffer(i,j,verb)!=nullptr;
    if(verb=="share-home") return willingToShare(i,j) && careTogether(i,j);
    if(verb=="invite") return holdsTitle(i,i) && spareBed(i) && q.bed<0;
    if(verb.starts_with("invite-")){
        int site=offeredSite(i,verb);
        return controlled[j] && site!=j && holdsTitle(site,i) && spareBed(site) && q.bed<0 && q.partner<0;
    }
    if(titleActionName(verb))
        return controlled[j] && titleOffer(offeredSite(i,verb),i,j,verb.starts_with("transfer-"));
    if(int right=grantAction(verb)){
        int site=offeredSite(i,verb);
        return controlled[j] && holdsTitle(site,i) && !permits(site,j,right);
    }
    if(verb=="propose-site") return !q.wood && !q.work && q.proposal<0;
    if(verb!="offer-food" || !sameCamp(i,j) || !q.canStoreFood()) return false;
    if(p.offer.awaitingReply)
        return p.offer.claimant==q.id && canClaimStock(q.id,p.id);
    return p.provisions>0 && (!controlled[j] || !p.offer.goods.units);
}
bool executeOffer(int i,int j,const std::string& verb,bool offerAccepted=false){
    if(!canOffer(i,j,verb)) return false;
    if(treatyAction(verb)) return signTreaty(i,j,verb=="offer-silver",offerAccepted);
    if(titleActionName(verb))
        return approveTitle(offeredSite(i,verb),i,j,verb.starts_with("transfer-"),offerAccepted);
    if(int right=grantAction(verb)) return offerAccepted && grantSite(offeredSite(i,verb),i,{j},right);
    if(verb.starts_with("invite-")){
        if(!offerAccepted) return false;
        int site=offeredSite(i,verb);
        people[j].proposal=site;
        welcomeGuest(site,j);
        logEvent(i,Cooperation,"welcomed guest to site #"+std::to_string(site+1),j);
        return true;
    }
    if(priced(verb)) return trade(i,j,verb);
    if(auto* item=homeOffer(i,j,verb))
        return (!controlled[j] || offerAccepted) && handOver(*fact(household(i)->id),i,j,item->kind,item->description);
    if(verb=="share-home") return (!controlled[j] || offerAccepted) && formHousehold(i,j);
    if(verb.starts_with("teach-")){
        for(int k=Branches;k<Footings;k++) if(verb.substr(6)==recipes[k].name) return beginLesson(i,j,k);
        return false;
    }
    if(verb=="design") return design(i,j);
    if(verb=="haul"){
        int id=nearestWood(i);
        if(!reserveDelivery(i,id)) return false;
        startHaul(i,j,false);
        return true;
    }
    return interact(j,i,verb=="offer-food"?Gift:verb=="invite"?Invite:Camp);
}
bool askHousehold(int i,int j){
    return i>=0 && j>=0 && i<size() && j<size() && !controlled[i] && !controlled[j] &&
        executeOffer(i,j,"share-home");
}
DecisionFlags controlled{},waiting{},fallback{};
std::vector<std::string> sourceLabel{},publicReason{},personalProfile{};
static std::string introduction(const std::string& raw){
    size_t end=std::min<size_t>(240,raw.find("[offline]"));
    while(end<raw.size() && end>0 && (static_cast<unsigned char>(raw[end])&0xc0)==0x80) --end;
    return raw.substr(0,end);
}
int decisions=0,modelDecisions=0;
void logEvent(int i,int topic,std::string text,int other=-1){
    countReport(time,topic);
    // Combine routine reports for the same person even if other settlers acted in between.
    if(topic!=Strategy && topic!=Promises){
        for(auto it=events.rbegin();it!=events.rend() && it->at>=time-60 && it->at/720==time/720;it++){
            if(it->actor!=i || it->topic!=topic) continue;
            if(it->other==other && it->text==text){++it->count;return;}
            break;
        }
    }
    if(!events.empty()){
        auto& last=events.back();
        if(last.actor==i && last.other==other && last.text==text && last.at/720==time/720){
            ++last.count;
            return;
        }
    }
    trimReports();
    events.push_back({time,i,other,topic,1,people[i].pos,text});
}
bool urgent(const Person& p) const {
    // Pre-empt the policy at the same safety margin that interrupts ordinary work.
    return std::max(p.hunger,p.thirst)>=.96 || p.tired>=.86;
}
bool boundary(int i) const {
    if(!adult(i)) return false;
    if(tactical()) return i>=0 && turnActor()==i;
    if(talking()) return speaker()==i || canNotice(i);
    if(scheduled(i)) return false;
    if(trips[i].guide>=0) return false;
    if(reconsider(i)) return true;
    if(gardenRoutine(i) && gardenWork(i).crop!=Crop::Empty) return false;
    auto& p=people[i];
    return !awaitingAnswer(i) && p.task==Think && available(i) && !p.load && p.retry!=time+1 &&
        !urgent(p);
}
bool availableTimber(const Tree& stand) const {

    return stand.owner<0 && stand.stock>0 &&
        reachable(stand.pos) && !flooded(stand.pos);
}
bool visibleStock(const Person& p,int k) const {
    return sees(p,trees[k].pos) && availableTimber(trees[k]);
}
bool reserveDelivery(int i,int k){
    return canWork(i,Gather) && k>=0 && canAlterProject(i) && chooseSite(i) && reserveWood(i,k,true);
}
bool reserveWood(int i,int k,bool delivery=false){
    auto& p=people[i];
    if(!canWork(i,Gather) || k<0 || k>=int(trees.size()) || p.source>=0 || k>=int(p.discoveredMask.size()) ||
       !p.discoveredMask[k] || !visibleStock(p,k)) return false;
    if(delivery && !beginJourney(i,k)) return false;
    p.source=k;
    trees[k].owner=i;
    return true;
}
int nearestWood(int i) const {
    auto& p=people[i];
    if(routeTimber()) return preferredStand(p,false);
    double cost=1e6;
    int id=-1;
    for(int k:p.discovered){
        if(!visibleStock(p,k)) continue;
        auto& t=trees[k];
        double d=p.pos.distance(t.pos);
        if(!legacy && p.stock()<6 && std::abs(t.pos.y-channel(t.pos.x))<3 && !ford(t.pos.x)) continue;
        double travel=d*(1+.4*p.localRain+p.wet*.2)+t.pos.distance(p.site)*(1+mud);
        if(travel<cost){cost=travel;id=k;}
    }
    return id;
}
#include "Plans/Proposals.inl"
bool previewWalk(int i) const {
    if(!member(i)) return false;
    auto& p=people[i];
    return fireside && !scheduled(i) && trips[i].guide<0 && !talking() && p.task==Walk && available(i) && !urgent(p) &&
        !reconsider(i) && !awaitingAnswer(i) && inbox[i].sender<0 && p.pos.distance(destination[i])<6;
}
std::vector<Choice> menu(int i,bool preview=false) const {
    if(!adult(i)) return {};
    auto& p=people[i];
    if(tactical()) return tacticalMenu(i);
    std::vector<Choice> result;
    if(!member(i) || (!boundary(i) && !(preview && previewWalk(i)))) return result;
    auto add=[&](std::string verb,int target=0){result.push_back({verb,target});};
    if(talking()){
        if(listener<0){
            int firstJob=restrictedWork(i)?2:1;
            if(turn) for(int job=firstJob;job<=4;job++) add("delegate",job);
            if(turn<campSize(meetingCamp)+1 && extraReplies<2)
                for(auto action:{"propose-wood","propose-food","propose-water","propose-scout"})
                    for(int job=firstJob;job<=4;job++) add(action,job);
            return result;
        }
        if(canNotice(i)){add("approach");add("ignore");return result;}
        if(exchange) return responses(i);
        if(addressed()==i){
            add("reply",int(transcript.size()));
            return result;
        }
        {
            if(addressed()!=i){
                add("say");
                if(turn) add("listen");
            }
            if(!introducing(i)) add("finish");
            for(int id=int(transcript.size());id>0 && id>int(transcript.size())-8;--id){
                auto& line=transcript[id-1];
                if(line.session!=session) break;
                if(line.actor==i || !(line.audience.contains(i))) continue;
                int responses=0;
                for(int n=id;n<int(transcript.size());n++)
                    if(transcript[n].replyTo==id && (transcript[n].audience.contains(i))) ++responses;
                if(responses>=2 && addressed()!=i) continue;
                if(initiator<0 && (addressed()==i || id==int(transcript.size()))){
                    add("trust",id);add("hesitate",id);add("dislike",id);
                }
                add("reply",id);add("join",id);add("disagree",id);
                if(addressed()==i) break;
            }
        }
        return result;
    }
    if(reconsider(i)){
        add("continue");add("stop");return result;
    }
    auto clearPath=[&](Point site){return reachable(site)&&!flooded(site);};
    auto& request=inbox[i];
    if(request.sender>=0 && request.expires>=time && nearby(i,request.sender) && p.consent){
        if(canOffer(request.sender,i,request.choice.action)) add("accept",request.sender+1);
        add("decline",request.sender+1);
        return result;
    }
    if(fireside){
        for(auto& c:planChoices(i)) result.push_back(c);
        for(int j=0;j<size();j++) if(canAid(i,j)) add("first-aid",j+1);
        if(p.pos.distance({})>3) add("return-camp");
        if(canWork(i,Build) && !p.project.claimed() && !p.work && !p.wood && survey(i,false,&p.pos).project.claimed()) add("settle-here");
        for(int k=0;k<8;k++) if(clearPath(waypoint(i,k))) add("walk",k);
        for(int j=0;j<size();j++) if(canChat(i,j)){
            bool group=guestFor(i,j)>=0;
            for(int kind=1;kind<=4;++kind){
                std::string topic=topicName(kind);
                if(!doingWork(j,kind) && maySwitch(j)) add("order-"+topic,j+1);
                if(kind==4) continue;
                add("query-"+topic,j+1);
                if(knownNode(i,kind)>=0 && !doingWork(j,kind)){
                    add("together-"+topic,j+1);
                    if(group && !doingWork(guestFor(i,j),kind)) add("together-group-"+topic,j+1);
                }
            }
        }
    }
    if(fireside){
        for(int k=0;k<8;k++) add("look",k);
        int remembered=knownNode(i,1);
        if(remembered>=0 && p.pos.distance(trees[remembered].pos)>1.5) add("visit-wood",remembered);
        for(int k=0;k<4;k++) if(p.known[k] || sees(p,resources[k])) add("visit",k);
        for(int j=0;j<size();j++) if(adult(j) && i!=j && sees(p,people[j].pos)) add("meet",j+1);
    }
    if(!historicalKeepers && controlled[i] && herd[i] && readyForHome(i)){
        for(auto& b:beasts) if(herdVisit(i,b)){
            if(mayFeedHerd(i,b)) add("feed-hare",b.id);
            if(readyForHerd(b) && canHunt(p,b)) add("harvest-hare",b.id);
        }
    }
    add("decline");
    add("rest");
    if((!fireside || p.thirst>=.2) && (p.water || (p.known[0] && clearPath(resources[0])))) add("drink");
    if((!fireside || p.hunger>=.2) && (p.provisions || (p.known[1] && clearPath(resources[1])) || nearbyFruit(p)>=0 || fishingSite(p)>=0)) add("eat",1);
    if(int home=place(i);home>=0 && clearPath(people[home].sleepSite(i))) add("sleep",home+1);
    if(canWork(i,Build) && extensionSide(i)) add("extend");
    if(canWork(i,Build) && canAlterProject(i) && ready(p) && clearPath(p.workSite())) add("build");
    int id=nearestWood(i);
    if(id>=0 && clearPath(trees[id].pos)){
        if(canWork(i,Gather) && canAlterProject(i) && needsDelivery(p) && clearPath(p.site)) add("gather",id);
        if(mayStudy(p,4)) add("sticks",id);
    }
    for(int k=2;k<4;k++) if(mayStudy(p,k))
        add(k==2?"stone":"reeds",k);
    for(int k=Rope;k<Footings;k++){
        bool readyToTry=k==Pack && gearMenuActive() ? canTryGear(p,Gear::Pack) : canWork(i,Study) && canTry(p,k);
        if(readyToTry) add(std::string("try-")+recipes[k].name,k);
    }
    if(p.work==180 && clearPath(p.site))
        for(int k=Hut;k<ItemCount;k++) if(canUpgrade(i,k)) add("make-"+kit[k].id,k);
    if(p.bed>=0 && p.pos.distance(people[p.bed].pos)<=(fireside?3:12) && p.bed!=i && hosts(p.bed,i)) add("leave",p.bed+1);
    if(canCook(p)) add("cook");
    if(canSeason(i)) add("season");
    for(int kind:{DressStone,FitMasonry})
        if(canMason(i,kind)) add(masonryAction(kind),kind);
    if(!historicalTreaties && p.knowsSeam(silverSeam()) && p.pos.distance(silverSite())>SilverReach && clearPath(silverSite())){
        if(crossing(i)) add("cross-silver");
        else if(p.tool || p.bronzeAxes || civicPower(i,Charter::Work)) add("visit-silver");
    }
    if(!replayBeforeBronze && metalWorker(i)){
        if(canMineSilver(i)) add("mine-silver");
        for(int kind=MineCopper;kind<=ForgeAxe;++kind)
            if(metalInputs(p,kind)) add(metalAction(kind),kind);
    }
    if(p.furniture[Rack]) for(auto kind:rackGoods){
        if(canMoveStock(i,kind,true)) add("store",int(kind));
        if(canMoveStock(i,kind,false)) add("withdraw",int(kind));
    }
    if(!p.consent) return result;
    if(canNameVillage(i)){
        if(villageName(i)!=p.surname()) add("name-for-family");
        if(villageName(i)!="Copperfield") add("name-for-copper");
    }
    if(!incidents.empty()) for(int j=0;j<size();++j){
        if(!canDiscussUse(i,j)) continue;
        for(auto action:{"report-use","tolerate-use","challenge-use","make-amends"})
            if(std::any_of(incidents.begin(),incidents.end(),[&](const auto& incident){
                return useChoice(incident,i,j,action);
            })) add(action,j+1);
    }
    if(localContacts()) for(int j=0;j<size();++j){
        if(!canDiscussUse(i,j)) continue;
        for(auto verb:{"welcome-visitor","question-visitor","claim-local","check-membership","report-visitor"})
            if(contactChoice(i,j,verb)) add(verb,j+1);
    }
    int offerLimit=fireside?int(result.size())+12:26;
    // Reserve room for site agreements even when ordinary supplies filled the menu.
    bool siteBusiness=controlled[i] && ((p.work==180 && holdsTitle(i,i)) ||
        std::any_of(titles.begin(),titles.end(),[&](auto& entry){return entry.second.holds(i);}));
    if(siteBusiness) offerLimit=std::max(offerLimit,int(result.size())+12);
    for(int j=0;j<size() && int(result.size())<offerLimit;j++){
        auto& q=people[j];
        if(!nearby(i,j) || awaitingAnswer(j) || (inbox[j].sender>=0 && inbox[j].expires>=time)) continue;
        auto offer=[&](const std::string& verb){
            if(int(result.size())<offerLimit && canOffer(i,j,verb)) add(verb,j+1);
        };
        if(controlled[i] && household(i)==household(j) && household(i))
            for(auto& item:contributionsAtHome) offer(item.action);
        if(canRecognize(i,j)) add("recognize-claim",j+1);
        if(canRepay(i,j)) add("repay-stick",j+1);
        offer("offer-crossing");
        offer("offer-silver");
        offer("share-home");
        offer("haul");
        offer("barter-timber");
        offer("hire-wood");
        offer("offer-food");
        if(p.ties[j].breach && p.ties[j].breach!=p.ties[j].apology) add("forgive",j+1);
        offer("design");
        offer("propose-site");
        offer("invite");
        if(siteBusiness && controlled[j]){
            auto offerSite=[&](int site){
                if(site!=i) offer(siteAction(site,i,"invite"));
                for(auto action:{"share-title","transfer-title","grant-passage","grant-use","grant-alteration","grant-extraction"})
                    offer(siteAction(site,i,action));
            };
            if(p.work==180 && holdsTitle(i,i)) offerSite(i);
            for(auto& [site,title]:titles) if(site!=i && title.holds(i)) offerSite(site);
        }
        for(int k=Branches;k<Footings && int(result.size())<offerLimit;k++) if(p.skills[k]) offer(std::string("teach-")+recipes[k].name);
    }
    if(!p.historicalStores && !restrictedWork(i) && !p.collapse){
        int peer=mealPeer(i);
        if(peer>=0){
            if(p.mealAgreement) add("close-meals",peer+1);
            else if(mealAccess(i,i) && people[peer].consent) add("share-meals",peer+1);
            if(canMoveMeal(i,peer,true)) add("store-meal",peer+1);
            if(canMoveMeal(i,peer,false)) add("take-meal",peer+1);
        }
        if(canMoveMeal(i,i,true)) add("store",int(Good::Food));
        if(canMoveMeal(i,i,false)) add("withdraw",int(Good::Food));
    }
    for(auto& recipe:fruitRecipes) if(canPreserve(i,recipe)) add(recipe.action);
    if(!historicalGranaries){
        for(auto& [site,title]:titles){
            if(atFitting(p,people[site])){
                if(canMoveHarvest(i,site,true)) add("deposit-harvest",site+1);
                if(canMoveHarvest(i,site,false)) add("retrieve-harvest",site+1);
                if(deniedExtraction(i,site)) add("dispute-extraction",site+1);
            }
            if(title.holds(i) && people[site].furniture[Rack]){
                std::set<int> revocable;
                for(auto& g:title.grants) if(canRevokeExtraction(site,i,g.recipient) &&
                    revocable.insert(g.recipient).second) add(siteAction(site,i,"revoke-extraction"),g.recipient+1);
            }
        }
    }
    appendGearChoices(p,result);
    return result;
}
// Only the decision boundary uses local numbers. Commits, pending offers
// and tapes retain their stable slots even when two strangers change places.
bool socialChoice(const Choice& c) const {
    if(contactVerb(c.action)) return true;
    auto& a=c.action;
    return treatyAction(a) || useAction(a) || purpose(a) || a=="ask-group" || a=="ask" || a=="forgive" ||
        a=="haul" || a=="share-home" || a.starts_with("home-") || priced(a) ||
        a=="offer-food" || a=="propose-site" || a=="invite" || a=="design" ||
        titleActionName(a) || grantAction(a) || a.starts_with("invite-") || a.starts_with("teach-");
}
bool personChoice(const Choice& c) const {
    auto& a=c.action;
    if(!c.target) return false;
    return socialChoice(c) || a=="meet" || a=="first-aid" || a=="accept" || a=="decline" ||
        a=="sleep" || a=="leave" || a=="recognize-claim" || a=="repay-stick" ||
        a=="share-meals" || a=="close-meals" || a=="store-meal" || a=="take-meal" ||
        a=="deposit-harvest" || a=="retrieve-harvest" || a=="dispute-extraction" ||
        a.starts_with("revoke-extraction") || a.starts_with("party-granary-") ||
        a=="accept-stock" || a=="accept-overload" || a=="refuse-stock";
}
// Build this once per menu. Reusing the sight list keeps every label and
// choice consistent without tracing a fresh set of rays for each target.
std::vector<int> addresses(int i) const {
    std::vector<int> numbers(size());
    if(!localContacts()){
        for(int k=0;k<size();++k) numbers[k]=k+1;
        return numbers;
    }
    int number=0;
    for(int k=0;k<size();++k) if(sameCamp(i,k)) numbers[k]=++number;
    // Encounter numbers lie outside the public roster. Order strangers
    // by distance, including nearby speakers behind the listener.
    number=RosterReadLimit;
    std::vector<std::pair<double,int>> encounter;
    for(int k=0;k<size();++k) if(!numbers[k] && member(k)){
        double distance=people[i].pos.distance(people[k].pos);
        if(distance<=3 || (talking() && participant(k)) || sees(people[i],people[k].pos))
            encounter.emplace_back(distance,k);
    }
    std::sort(encounter.begin(),encounter.end());
    for(auto& peer:encounter) numbers[peer.second]=++number;
    // A remote building is an asset, not a way to identify its owner.
    number=2*RosterReadLimit;
    for(auto& entry:titles) if(!numbers[entry.first]) numbers[entry.first]=++number;
    for(auto& label:numbers) if(!label) label=++number;
    return numbers;
}
int personNumber(int i,int j) const {
    return localContacts()?addresses(i)[j]:j+1;
}
Choice localChoice(int i,Choice c,const std::vector<int>& numbers) const {
    if(!localContacts()) return c;
    if(personChoice(c)) c.target=numbers[c.target-1];
    if(c.action.starts_with("party-")){
        auto suffix=c.action.find('-',6);
        if(suffix!=std::string::npos){
            c.action.resize(suffix);
            for(int j:workParty(i)) c.action+="-"+std::to_string(numbers[j]);
        }
    }else if(int site=offeredSite(i,c.action);site>=0 && site!=i)
        c.action=c.action.substr(0,c.action.rfind('-')+1)+std::to_string(numbers[site]);
    return c;
}
struct DecisionRoster {
    std::vector<int> local;
    int worldSize=0,self=0;
    std::vector<Choice> shown,internal;
    int ballot(int value) const {
        if(!value) return 0;
        int n=int(local.size());
        if(value<1 || value>3*n) return 0;
        return (value-1)/n*worldSize+local[(value-1)%n]+1;
    }
    int impression(int value) const {return value<0?-ballot(-value):ballot(value);}
};
DecisionRoster decisionRoster(int i,bool preview=false) const {
    DecisionRoster result;
    result.worldSize=size();
    for(int j=0;j<size();++j) if(!localContacts() || sameCamp(i,j)) result.local.push_back(j);
    auto numbers=addresses(i);
    result.self=numbers[i];
    result.internal=menu(i,preview);
    for(auto& c:result.internal) result.shown.push_back(localChoice(i,c,numbers));
    return result;
}
std::string options(int i,bool preview=false) const {
    if(!member(i)) return {};
    if(tactical()) return tacticalPrompt(i);
    auto& p=people[i];
    std::ostringstream s;
    auto feasible=menu(i,preview);
    auto numbers=addresses(i);
    auto lists=[&](const char* action){
        return std::any_of(feasible.begin(),feasible.end(),[&](auto& choice){return choice.action==action;});
    };
    auto describeRest=[&](){
        if(!lists("rest")) return;
        auto needs=restNeeds(p);
        s<<" | Rest conditions: ";
        if(needs.hungry && needs.thirsty) s<<"hunger and thirst interrupt recovery.";
        else if(needs.hungry) s<<"hunger interrupts recovery.";
        else if(needs.thirsty) s<<"thirst interrupts recovery.";
        else if(needs.warming) s<<(needs.tired?"seeking warmth, fatigue remains.":"seeking warmth, no fatigue.");
        else s<<(needs.tired?"fatigue remains.":"no fatigue, no need for warmth.");
    };
    if(fireside){
        static constexpr const char* interests[]={"curious about unfamiliar places","values privacy",
            "fond of company","likes making things","hates being told what to do","worries about getting lost",
            "loves telling stories","likes solving puzzles","enjoys a challenge","protective of friends"};
        static constexpr const char* voices[]={"dry humour","soft-spoken","blunt","earnest","playful","skeptical","reflective"};
        s<<"You are "<<p.fullName()<<" (called "<<p.name<<")"<<" (#"<<numbers[i]<<"). "<<interests[(seed+i*3+p.rolls)%10]<<", "<<voices[(seed+i+p.rolls)%7]<<" | ";
        if(restrictedWork(i)) s<<"Light work only / avoid heavy loads and danger. ";
        if(!talking()) s<<p.brief(p,"What do you want to do?")<<" | ";
        s<<(p.giving>.5?"generous":"reserved")
         <<" | "<<(p.social>.5?"outgoing":"independent")<<" | "<<introduction(personalProfile[i]);
        s<<viewData(i);
        for(auto& row:introductions) if(row.observer==i) s<<" | Visitor: "<<accountText(row);
        if(localContacts() && !talking()) s<<" | At home in your settlement"
            <<(councilFor(i).charter.form?" / ask for a companion before welcoming visitors.":" / choose your own welcome.");
        if(lists("report-visitor")) s<<" | report-visitor tells a local only your own latest unshared account.";
        if(lists("claim-local")) s<<" | claim-local falsely says you belong to the listener's settlement.";
        if(lists("question-visitor")) s<<" | Ask about their identity. A claim alone proves no membership.";
        if(lists("check-membership")) s<<" | Verify with a nearby companion.";
        if(grieving(i)) s<<" | You are grieving for "<<knownAs(i,p.mourns-1)<<".";
        if(preview) s<<" | You are still walking. Choose your next action for arrival at "<<destination[i].x<<","<<destination[i].y<<".";
        auto& board=councilFor(i);
        if(board.leader>=0) s<<" | "<<board.government<<" "<<knownAs(i,board.leader);
        if(!talking()){
            for(int kind=1;kind<=3;kind++){
                int node=knownNode(i,kind);
                if(node>=0){
                    Point pos=nodePosition(kind,node);
                    s<<" | Known "<<topicName(kind)<<" at "<<pos.x<<","<<pos.y;
                }
            }
        }
        if(!talking() && workPlan[i]) s<<" | Initial commitment: "<<duty(workPlan[i]);
        if(canNotice(i)){
            s<<" | A discussion between "<<knownAs(i,initiator)<<" and "<<knownAs(i,listener)
             <<" is taking place nearby. Approach to try to join before it ends, or ignore it. You cannot hear the words.";
        } else if(talking() && exchange){
            if(exchange==Query){
                int node=knownNode(i,subject);
                if(node>=0){
                    auto point=nodePosition(subject,node),origin=people[initiator].pos;
                    s<<" | Verified "<<topicName(subject)<<" direction from the asker: "<<compassPoint(bearing(origin,point))
                     <<", "<<int(origin.distance(point)+.5)<<" metres. For give-directions include this bearing from their position.";
                } else s<<" | You have no verified location for that resource.";
            }
            s<<" | Goal: "<<objective()<<". "<<knownAs(i,initiator)<<" started this. Your current task: "<<p.reason
             <<". Respond to "<<knownAs(i,transcript.back().actor)<<": "<<transcript.back().words
             <<" Choose freely. Refuse preserves your task. Follow means physically walking behind the guide. Accept-order replaces your current task.";
        } else if(talking()){
            if(listener<0) s<<(meetingAtFire()?" | You are standing around a campfire with ":" | You are meeting outdoors with ")<<campSize(meetingCamp)-1
                <<" other people. You did not know them before this encounter. Decide privately whom to trust. Your only required task is Delegate work. Choose your first job from wood for houses, water, food or scouting. Everyone may gather wood or divide tasks. No invented props or backstory. Names are labels for addressing people, not evidence of familiarity.";
            s<<" Participants:";
            for(int k=0;k<size();k++) if(k!=i && participant(k) && hears(i,k)) s<<" "<<knownAs(i,k)<<" #"<<numbers[k]<<(listener<0?std::string(" ")+duty(workPlan[k])+" "+endorsement(ballots[k]):finishedTurn(k)?" (finished)":"");
            s<<" | Earlier points you heard:";
            int budget=2400;
            for(int n=int(transcript.size())-9;n>=0 && budget>0;--n){
                auto& prior=transcript[n];
                if(prior.session!=session) break;
                if(!(prior.audience.contains(i))) continue;
                auto excerpt=prior.words.substr(0,160);
                s<<" | "<<knownAs(i,prior.actor)<<" "<<excerpt;
                budget-=int(excerpt.size());
            }
            s<<" | Recent discussion, oldest first:";
            for(int n=std::max(0,int(transcript.size())-8);n<int(transcript.size());n++){
                auto& line=transcript[n];
                if(line.session!=session || !(line.audience.contains(i))) continue;
                int replies=0;
                for(int r=n+1;r<int(transcript.size());r++)
                    if(transcript[r].replyTo==n+1 && (transcript[r].audience.contains(i))) ++replies;
                s<<" | #"<<n+1<<" "<<knownAs(i,line.actor);
                if(line.replyTo && (transcript[line.replyTo-1].audience.contains(i))) s<<" replying to #"<<line.replyTo;
                s<<" ["<<replies<<" responses]: "<<line.words;
            }
            if(listener<0){
                s<<" | Decide assignments together now. My job is your own commitment. Request is what you ask others to do. Never say these field labels or codes. Do not claim anyone is next to you unless explicitly marked beside you. Speak in your own voice. Use at most one @FirstName, only for a specific request. For the group use no tags. Never list recipients. Never request work they already chose. Respond to existing proposals before making new ones.";
                if(!turn) s<<" Open with one concrete proposal for dividing work. Use exactly one recipient or address everyone.";
                if(int requested=proposedJob(i)) s<<" You were asked to take "<<duty(requested)<<". Accept with the same job or counter by committing to a different job.";
                s<<" | Choose your actual job. Do not copy any part of another message or invent tools, assignments or facts.";
                if(!meetingReply(i)) s<<" Only speak if adding something useful. Use empty utterance for silent commitment.";
                s<<" Leadership is optional: none by default, vote for a person, claim leadership yourself or crown another as monarch. Use person IDs. Keep impressions private. Default to none. Only like or dislike a speaker for a specific thing they said. Explain the effect of their latest words in impressionReason, otherwise leave it empty. If someone already took the same job, simply agree by name instead of repeating their plan.";
                if(meetingReply(i)){
                    auto& question=transcript.back();
                    s<<" | "<<knownAs(i,question.actor)<<" addressed YOU directly: "<<question.words
                     <<" | Answer them in utterance before stating your own job. Accept, decline or explain uncertainty. "
                       "Use their first name without @. Promise only your chosen job. If choosing different work, "
                       "politely decline the request. In reason explain in first person how their request affected your decision.";
                }
                if(turn>=campSize(meetingCamp)+1 || extraReplies>=2) s<<" No further challenges.";
            } else {
            s<<" | Speak as "<<p.name<<". Keep this brief. No maps, numbered landmarks, invented paths or directions. Only report what you have actually seen. Never treat another person's guesses as facts.";
            if(addressed()==i)
                s<<" Answer the question directly in one sentence, then return to work. Say you don't know if unsure. No follow-up question.";
            else
                s<<" Use listen to leave silently or finish to sign off once you have enough to act. Never restate a plan or debate a route. Reply, join or disagree targets a message number. Use @Name for a direct question only.";
            if(turn>=chatBudget-1) s<<" Wrap up now. Do not ask another question.";
            if(listener>=0){
                s<<" Talking with";
                for(int member=0;member<size();++member) if(participant(member) && member!=i) s<<" "<<knownAs(i,member);
            }
        }
        } else if(reconsider(i)) s<<(stimulusUntil[i]>time?" New observation. Continue ":" Low reserves. Continue ")<<p.reason<<" or stop?";
        else s<<" Wood "<<p.wood<<", supplies "<<p.provisions<<". Walk or look in 45 degree steps: 0 east, 2 south, 4 west, 6 north. Visit 0 water, 1 berries, 2 stone, 3 reeds. Visit-wood walks to "<<(routeTimber()?"a known stand ranked by expected delivery time per log. Check stock on arrival.":"the closest known available wood.")<<" Meet targets a visible person by number. Query asks a person for a location or guide. Together invites them to follow you to a known place. Together-group invites a second nearby person. Order asks them to change their task. Choose the subject and person number only for a specific need. They can refuse.";
        if(!talking()) for(int j=0;j<size();j++) if(canAid(i,j))
            s<<" Nearby #"<<numbers[j]<<" needs first-aid for "<<(wound[j]?wounds[wound[j]]:"collapse")<<".";
        s<<" Cold "<<int(p.cold*10)<<" wet clothes "<<int(p.wet*10);
        s<<" Thirst "<<int(p.thirst*10)<<" hunger "<<int(p.hunger*10)<<" fatigue "<<int(p.tired*10)<<" out of 10.";
        describeRest();
    } else {
        s<<p.brief(p,"Choose a feasible action")<<" | "<<(p.thirst>.45?"thirsty ":"")
         <<(p.hunger>.45?"hungry ":"")<<(p.tired>.45?"weary ":"")<<(p.wet>.4?"soaked ":"")
         <<(p.extending()?"sleeping bay wood ":"wood ")<<p.stock()<<"/6, sticks "<<p.sticks<<", fibre "<<p.fibre<<", stone "<<p.stone
         <<", roof "<<(p.work==180?"built":"needed")<<", giving "<<(p.giving>.5?"generous":"reserved")
         <<", supplies "<<p.provisions<<", hands used "<<p.hands()<<", work "<<p.progress()<<"/180"
         <<", personality "<<introduction(personalProfile[i])<<".";
        describeRest();
        s<<" Allowed action:target pairs only:";
    }
    if(!replayBeforeFurnishings && p.furniture[Rack] && atFitting(p))
        s<<" Rack units by target 2 stone "<<p.rack.stone<<", 3 fibre "<<p.rack.fibre<<", 4 sticks "<<p.rack.sticks
         <<(p.historicalStores?". Store or withdraw one unit.":", 0 food. Store or withdraw one unit.");
    if(!p.historicalStores){
        if(p.hasBarrel()) s<<" Barrel space "<<p.barrelRoom()<<"/5 free.";
        auto describeRack=[&](int site){
            if(!mealAccess(i,site)) return;
            auto& owner=people[site];
            s<<" Rack #"<<numbers[site]<<" free "<<freeRack(owner)<<"/"<<rackCapacity
             <<(owner.mealAgreement?" shared":" private")<<".";
            for(auto& lot:owner.rack.exposure.view(owner.rack.lots)) s<<" "<<lot.units<<" "<<lot.name()<<" expires "<<lot.expiry<<" rot "<<lot.rot/100.<<"s mold "<<lot.mold/100.<<"s.";
        };
        if(!historicalGranaries) for(auto& [site,title]:titles){
            auto& host=people[site];
            if(!atFitting(p,host) || !host.furniture[Rack] ||
               (!siteRights(site,i) && !granaryUnits(i,site))) continue;
            s<<" Granary #"<<numbers[site]<<" free "<<freeRack(host)<<"/"<<rackCapacity
             <<", yours "<<granaryUnits(i,site)<<", deposit "<<(granaryAccess(i,site,UseSite)?"yes":"no")
             <<", retrieve own "<<(granaryAccess(i,site,Extract)?"yes":"no")<<".";
        }
        describeRack(i);
        int peer=mealPeer(i);
        if(peer>=0) describeRack(peer);
        if(lists("share-meals")) s<<" share-meals permits household use with site grants. close-meals revokes it.";
        if(lists("store-meal") || lists("take-meal")) s<<" Move one serving to or from the named household rack.";
    }
    if(fireside) s<<" Available choices:";
    if(gearMenuActive()) s<<" | Load "<<p.volume()<<"/"<<p.capacityLitres()
        <<" L. Overload slows travel and increases injury risk. Drop or pick up one unit by goods ID.";
    if(!replayBeforeMasonry && p.skills[Masonry] && p.work==180)
        s<<" | Dressed block "<<p.dressedStone<<", fitted masonry "<<p.project.masonry
         <<". Dress 2 stone with an axe, then fit 1 block and 1 stick to slow wear.";
    if(!historicalTreaties){
        if(p.knowsSeam(silverSeam()) || p.silver) s<<" | Silver "<<p.silver;
        if(atSilver(i)) s<<" / "<<(regionalYields?"tropical":"west")<<" vein left "<<silverLeft;
        if(auto terms=treatyText(i);!terms.empty()) s<<" | "<<terms;
        if(lists("offer-silver")) s<<" | offer-silver: one shift, mine two and hand one to the host at the seam.";
        if(lists("cross-silver")) s<<" | cross-silver: follow the permitted route to the mine, without extracting.";
        if(lists("offer-crossing")) s<<" | offer-crossing: passage alone.";
    }
    if(!replayBeforeBronze && (p.seams.any() || p.outerSeams.any() || p.metalworking || p.bronzeAxes))
        s<<" | Copper "<<p.copper<<", tin "<<p.tin<<", bronze "<<p.bronze<<", bronze axes "<<p.bronzeAxes
         <<(p.metalworking?". Trained / 9 copper + 1 tin + 1 stick -> 10 bronze. 5 bronze + 1 stick -> axe.":
            ". Try alloy after fire and stone axe with both ores.");
    if(!replayBeforeBarter){
        if(lists("feed-hare")) s<<" | feed-hare: spend one fresh fruit or root and one water for the named hare";
        if(lists("harvest-hare")) s<<" | harvest-hare: slaughter the named hare for meat, hide and bone";
        if(lists("season")) s<<" | season: use one yarrow for flavor in your next cooked meal instead of rest.";
        if(lists("barter-timber")) s<<" | barter-timber: pay 1 food for 1 carried stick";
        if(lists("report-use")) s<<" | report-use: tell a nearby holder what you saw";
        if(lists("challenge-use")) s<<" | challenge-use: demand one stick for local work, or tolerate-use to let this incident go";
        if(lists("make-amends")) s<<" | make-amends: give one carried stick to settle the dispute";
        if(lists("repay-stick")) s<<" | repay-stick: give 1 carried stick to settle your late delivery";
        if(lists("eat") && fishingSite(p)>=0)
            s<<" | eat: fish from the visible bank. Making a rod costs one stick and one fibre. Casting takes practice.";
        if(lists("hire-wood")) s<<" | hire-wood: pay 1 food on delivery of 1 freshly cut stick";
    }
    auto& request=inbox[i];
    if(request.sender>=0 && request.expires>=time && nearby(i,request.sender)){
        if(request.choice.action=="offer-crossing") s<<" Passage alone for one charter term. No extraction.";
        if(request.choice.action=="offer-silver") s<<" Mine two at the seam once, keep one and give the other to the holder in person.";
        if(priced(request.choice.action)) s<<(request.choice.action=="hire-wood"?
            " Cut and deliver one stick for one serving.":" Give one carried stick for one serving.");
        if(!replayBeforeDisputes && request.choice.action=="hire-wood")
            s<<" Delivery due in "<<request.expires+1-time<<"s. Missing it costs one carried stick and trust.";
        s<<" Incoming "<<localChoice(i,request.choice,numbers).action<<" from #"<<numbers[request.sender];
    }
    std::vector<bool> included(size());
    bool planning=std::any_of(feasible.begin(),feasible.end(),[](auto& c){return c.action.starts_with("party-");});
    if(planning && std::any_of(feasible.begin(),feasible.end(),[](auto& c){return c.action.starts_with("party-granary-");}))
        s<<" Workers can store one surplus serving at the named rack.";
    if(planning) s<<" | Choose one party job for the listed nearby IDs. Scout fans out from the given direction. For wood you gather and others scout. Workers decide locally. No speech required.";
    for(auto& c:feasible) s<<((talking() && listener<0)?" / ":" ")<<localChoice(i,c,numbers).token();
    for(auto& c:feasible){
        if(!socialChoice(c)) continue;
        int j=c.target-1;
        if(included[j]) continue;
        included[j]=true;
        auto& link=p.ties[j];
        s<<" | nearby #"<<numbers[j]<<" "<<knownAs(i,j).substr(0,24)
         <<(link.anger>.15?" wary":link.trust>0?" trusted":" unfamiliar");
    }
    return s.str();
}
bool commit(int i,const Choice& c,const std::string& snapshotText,std::string speech={},int vote=0,int feeling=0,std::string thought={},std::string cause={}){
    if(i<0||i>=size() || !boundary(i) || options(i)!=snapshotText) return false;
    auto choices=menu(i);
    if(std::find(choices.begin(),choices.end(),c)==choices.end()) return false;
    if(tactical()){
        chooseTactic(i,c.action);
        if(!thought.empty()) recordReflection(i,"Encounter",thought);
        return true;
    }
    auto& p=people[i];
    int k=c.target;
    auto& verb=c.action;
    if(canNotice(i)){
        noticed.add(i);
        if(verb=="approach") approaching.add(i);
        return true;
    }
    if(!speechIssue(i,c,speech).empty()) return false;
    if(verb=="delegate" || suggestion(verb)){
        if(vote<0 || vote>3*size() || (vote && !participant((vote-1)%size())) || (vote>2*size() && vote!=2*size()+i+1) || vote==size()+i+1 ||
           feeling < -size() || feeling>size() || std::abs(feeling)==i+1 || speech.size()>1440) return false;
        int other=std::abs(feeling)-1;
        int line=feeling?evidenceFor(i,other):0;
        if(!line || !participant(other) || cause.size()<8 || cause.size()>720 || workCode(cause)) feeling=0;
        int before=feeling?trustPoints(p.ties[other].trust):0;
        int parent=meetingReply(i)?int(transcript.size()):0;
        delegateWork(i,k,vote,feeling,speech,suggestion(verb));
        int delta=feeling?trustPoints(p.ties[other].trust)-before:0;
        recordReflection(i,duty(k),thought,feeling?other:-1,delta,feeling?cause:"",feeling?line:parent);
        return true;
    }
    if(verb.starts_with("party-")) return commitPlan(i,c);
    if(!talking() && purpose(verb)){openExchange(i,c,&speech);return true;}
    if(talking() && exchange){resolveExchange(i,c,&speech);return true;}
    if(talking() && verb=="listen"){standDown(i);return true;}
    if(talking() || verb=="ask" || verb=="ask-group"){
        if(speech.empty() || speech.size()>1440) return false;
        if(talking() && listener>=0 && repeatedPoint(i,spokenLandmarks(speech))){
            closeChat("Discussion ended / repeated point");
            return true;
        }
        if(talking() && addressed()!=i && redundant(i,speech,k)){standDown(i);return true;}
        if(verb=="trust" || verb=="hesitate" || verb=="dislike"){
            auto& tie=p.ties[transcript[k-1].actor];
            tie.trust=std::clamp(tie.trust+(verb=="trust"?.18:verb=="hesitate"?-.04:-.2),-.5,.5);
            if(verb=="dislike") tie.anger=std::min(.6,tie.anger+.12);
        }
        speak(i,c,speech);
        return true;
    }
    if(reconsider(i)){
        stimulusUntil[i]=0;
        warned[i]=time+30;
        if(verb=="stop"){
            release(i);
            p.task=p.tired>=std::max(p.thirst,p.hunger)?Rest:p.thirst>=p.hunger?Drink:Eat;
        }
        note(i,verb+" / low reserves");
        return true;
    }
    if(verb=="name-for-family" || verb=="name-for-copper"){
        if(!renameVillage(i,verb=="name-for-family"?p.surname():"Copperfield")) return false;
        logEvent(i,Strategy,"Named village / "+villageName(i));
        p.retry=time+1;
        return true;
    }
    // These are immediate custody changes. A timed idle job would block
    // the carrier from correcting a newly accepted overload at this boundary.
    if(gearMenuActive()){
        if(verb=="deposit-harvest" || verb=="retrieve-harvest") return moveHarvest(i,k-1,verb=="deposit-harvest");
        if(verb=="dispute-extraction") return disputeExtraction(i,k-1);
        if(verb.starts_with("revoke-extraction")) return revokeExtraction(offeredSite(i,verb),i,k-1);
        if(verb=="share-meals" || verb=="close-meals") return shareMeals(i,k-1,verb=="share-meals");
        if(verb=="store-meal" || verb=="take-meal") return moveMeal(i,k-1,verb=="store-meal");
        if(verb=="weave-basket") return startGearTrial(p,Gear::Basket);
        if(verb=="equip-basket") return equipGear(p.id,Gear::Basket);
        if(verb=="equip-pack") return equipGear(p.id,Gear::Pack);
        if(verb=="unequip") return equipGear(p.id,Gear::Pockets);
        if(verb=="drop") return dropStock(p.id,Good(k),1);
        if(verb=="pickup" || verb=="pickup-overload") return pickUpStock(p.id,Good(k),1,verb=="pickup-overload");
        if(verb=="accept-stock" || verb=="accept-overload") return collectStock(p.id,k,verb=="accept-overload");
        if(verb=="refuse-stock"){
            people[workerIndex(k)].offer.claimant=0;
            return true;
        }
    }
    if(verb=="feed-hare" || verb=="harvest-hare"){
        // The freshly validated menu names the stable animal, never a roster index.
        for(auto& b:beasts) if(b.id==k){
            tendHerd(b,verb=="harvest-hare");
            p.retry=time+1;
            return true;
        }
        return false;
    }
    if(verb=="first-aid"){
        if(mayOfferCare(i,k-1)) startCare(i,k-1);
        else giveAid(i,k-1);
    }
    else if(verb=="look"){facing[i]=k*.7853981633974483;observe(p);}
    else if(verb=="return-camp"){
        destination[i]=p.pos;
        destination[i].walk({},p.pos.distance({})-2.25);
        p.task=Walk;
    }
    else if(verb=="visit-wood"){destination[i]=trees[k].pos;p.task=Walk;}
    else if(verb=="mine-silver") return startSilver(i);
    else if(verb=="visit-silver" || verb=="cross-silver"){
        destination[i]=silverSite();
        p.task=Walk;
    }
    else if(verb=="visit"){destination[i]=resources[k];p.task=Walk;}
    else if(verb=="meet"){
        destination[i]=p.pos;
        destination[i].walk(people[k-1].pos,std::max(0.,p.pos.distance(people[k-1].pos)-1.4));
        p.task=Walk;
    }
    else if(verb=="walk"){destination[i]=waypoint(i,k);p.task=Walk;}
    else if(masonryJob(k) && verb==masonryAction(k)){if(!startMasonry(i,k)) return false;}
    else if(metalJob(k) && verb==metalAction(k)){if(!startMetal(i,k)) return false;}
    else if(verb=="settle-here"){if(!claim(i,survey(i,false,&p.pos))) return false;}
    else if(verb=="forgive"){
        if(!interact(i,k-1,Sorry)) return false;
    }
    else if(verb=="drink") p.task=Drink;
    else if(verb=="eat") p.task=Eat;
    else if(verb=="sleep") p.task=Sleep;
    else if(verb=="extend"){if(!startExtension(i)) return false;}
    else if(verb=="build") p.task=Build;
    else if(auto recipe=preservationChoice(verb)) return startPreservation(i,*recipe);
    else if(verb=="season") return gatherSeasoning(i);
    else if(verb=="cook"){if(!startMeal(p)) return false;}
    else if(verb=="store" || verb=="withdraw"){
        if(!moveStock(i,Good(k),verb=="store")) return false;
    }
    else if(verb=="rest") p.task=Rest;
    else if(verb=="gather"){
        if(!reserveDelivery(i,k)) return false;
        p.task=Gather;
    } else if(verb=="sticks" || verb=="stone" || verb=="reeds"){
        if(!study(i,verb=="sticks"?4:k,k)) return false;
    } else if(verb.starts_with("try-")){
        if(k==Pack && gearMenuActive()) return startGearTrial(p,Gear::Pack);
        startTrial(p,k);
    } else if(contactVerb(verb)){
        if(!discussVisitor(i,k-1,verb)) return false;
    } else if(useAction(verb)){
        if(!respondToUse(i,k-1,verb)) return false;
    } else if(verb.starts_with("make-")){
        if(!upgrade(i,k)) return false;
    } else if(verb=="accept" || (verb=="decline" && k>0)){
        auto offer=inbox[i];
        if(verb=="accept" && !executeOffer(k-1,i,offer.choice.action,true)) return false;
        if(verb=="decline"){
            if(people[k-1].offer.awaitingReply && people[k-1].offer.claimant==p.id)
                revokeStock(people[k-1].id);
            if(titleActionName(offer.choice.action)) declineTitle(k-1,i,offer.choice.action);
            logEvent(i,Refused,"declined "+offer.choice.action,k-1);
        }
        recipients[offer.sender].remove(i);
        inbox[i]={};
    } else if(verb=="recognize-claim"){
        if(!recognizeClaim(i,k-1)) return false;
    } else if(verb=="repay-stick"){
        if(!repayCut(i,k-1)) return false;
    } else if(verb=="leave"){
        if(!interact(i,p.bed,Depart)) return false;
        leaveBed(i);
        note(i,"left home");
    } else if(verb!="decline"){
        if(controlled[k-1]){
            if(priced(verb) && !holdPrice(p,people[k-1])) return false;
            if(verb=="offer-food" && !replayBeforeStock && !holdGift(p,people[k-1],time+20)) return false;
            if(inbox[k-1].sender>=0) recipients[inbox[k-1].sender].remove(k-1);
            recipients[i].add(k-1);
            inbox[k-1]={i,time+offerWindow,c};
            logEvent(i,Cooperation,"offered "+verb,k-1);
        } else if(!executeOffer(i,k-1,verb)) return false;
    }
    if(p.task==Think && p.job.type<0 && !awaitingAnswer(i)) p.job={79,-1,0,4};
    p.reason=awaitingAnswer(i)?"Waiting for a reply":verb;
    return true;
}
void decision(int i,std::string origin,std::string explanation){
    stimulusUntil[i]=0;
    intentUntil[i]=time+4;
    ++decisions;
    modelDecisions+=origin=="Local" || origin=="ChatGPT";
    sourceLabel[i]=origin;
    publicReason[i]=explanation;
    logEvent(i,Strategy,origin+" / "+explanation);
}
