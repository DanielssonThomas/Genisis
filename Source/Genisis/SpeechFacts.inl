// Validate claims before committing either speech or its side effects.
// Never edit an accepted sentence. Return a correction for the speaker instead.
static bool spokenAction(const Choice& c){
    auto& a=c.action;
    return a=="delegate" || suggestion(a) || purpose(a) || a=="offer-to-lead" ||
        a=="give-directions" || a=="unknown" || a=="accept-order" || a=="follow" ||
        a=="refuse" || a=="unable";
}
static std::string speechTokens(std::string text){
    for(char& ch:text){
        if(ch>='A' && ch<='Z') ch+=32;
        else if((ch<'a' || ch>'z') && (ch<'0'||ch>'9')) ch=' ';
    }
    std::istringstream input(text);
    std::string result=" ",token;
    while(input>>token) result+=token+" ";
    return result;
}
int bearing(Point from,Point to) const {
    return (int(std::round(atan2(to.y-from.y,to.x-from.x)*4/3.141592653589793))+8)%8;
}
static const char* compassPoint(int direction){
    constexpr const char* names[]={"east","southeast","south","southwest","west","northwest","north","northeast"};
    return names[direction];
}
std::string fallbackSpeech(int i,const Choice& c) const {
    if(c.action=="give-directions" && initiator>=0 && initiator<size()){
        int node=knownNode(i,subject);
        if(node>=0){
            auto origin=people[initiator].pos;
            auto point=nodePosition(subject,node);
            if(origin.distance(point)<2) return "It's right here.";
            return std::string("Head ")+compassPoint(bearing(origin,point))+".";
        }
    }
    std::string words="Sorry, give me a moment.";
    if((c.action=="delegate" || suggestion(c.action)) && !meetingReply(i) && redundant(i,words,0))
        return {};
    return words;
}
std::string speechIssue(int i,const Choice& c,const std::string& words) const {
    if(words.find('@')!=words.rfind('@') && !c.action.starts_with("together-group-"))
        return "Use at most one @Name for a direct request. Speak to the group without tags.";
    if(!spokenAction(c)) return {};
    bool meeting=c.action=="delegate" || suggestion(c.action);
    bool direct=meeting && meetingReply(i);
    if(direct && foldedSpeech(words).empty()) return "Answer the person who addressed you. You can decline, but do not stay silent.";
    if(words.empty()) return meeting || c.action=="refuse"?"":"Write a short spoken line for your choice.";
    if(words.size()>1440 || workCode(words) || spokenLandmarks(words)!=words || words.find('#')!=std::string::npos)
        return "Omit action codes, tags with numbers and internal labels.";
    if(c.action=="give-directions" && (initiator<0 || initiator>=size())) return "No active question.";
    auto text=speechTokens(words);
    auto has=[&](std::string term){return text.find(" "+term+" ")!=std::string::npos;};
    auto any=[&](std::initializer_list<const char*> termsHere){
        for(auto word:termsHere) if(has(word)) return true;
        return false;
    };
    if(any({"map","maps","compass","knife","knives","sword","gun","rifle","boat","lantern","flashlight",
            "castle","village","cave","tower","ruins","bridge","dock","road","tavern","well water",
            "waterfall","ocean","tide","tides","tunnel","mine shaft","signpost","treasure","axe","axes"}))
        return "That item or landmark isn't verified. Use only observed facts and your intentions.";
    auto& p=people[i];
    int receiver=purpose(c.action)?c.target-1:-1;
    if(receiver>=size()) return "That recipient isn't here.";
    int named=-1;
    for(int k=0;k<size();k++) if(member(k) && k!=i && (!localContacts() || sameCamp(i,k) || knownAs(i,k)!="stranger") && has(foldedSpeech(people[k].name))){
        if(ambiguousName(k)) return "Several residents share that name. Omit the name and use the selected recipient.";
        if(named<0) named=k;
    }
    for(size_t at=words.find('@');at!=std::string::npos;at=words.find('@',at+1)){
        auto first=words.find_first_not_of(" {",at+1);
        if(first==std::string::npos) return "Name a present participant.";
        auto tag=foldedSpeech(words.substr(first,words.find_first_of(" },.!?:;-",first)-first));
        int target=-1;
        for(int k=0;k<size();++k) if(member(k) && k!=i && (!localContacts() || sameCamp(i,k) || knownAs(i,k)!="stranger") && foldedSpeech(people[k].name)==tag) target=k;
        if(target>=0 && ambiguousName(target)) return "That name belongs to several residents. Omit the tag.";
        if(target<0 || !hears(i,target) || (talking() && !participant(target)) ||
           (receiver>=0 && receiver!=target && (!c.action.starts_with("together-group-") || guestFor(i,receiver)!=target)))
            return "Address the actual recipient by first name.";
        if(suggestion(c.action) && workPlan[target]==suggestion(c.action))
            return "They already committed to that job. Choose another request or just state your own plan.";
        named=target;
    }
    if(any({"beside me","next to me","closest to me","right by me","beside you","next to you"})){
        int j=named>=0?named:receiver;
        if(j<0 || !beside(i,j)) return "That person isn't verified beside you. Omit the position claim.";
    }
    if(receiver>=0 && any({"keep","continue","get","gather","cut","chop","collect","bring","fetch","go"})){
        if((doingWork(receiver,1) && any({"wood","timber","logs","trees"})) ||
           (doingWork(receiver,2) && has("water")) || (doingWork(receiver,3) && any({"food","berries"})) ||
           (doingWork(receiver,4) && has("scout"))) return "They are already doing that work.";
    }
    if(!any({"a hunch","a feeling","a plan","an idea","a question","a bad feeling"}) && any({"my pack","my backpack","my tool","my tools","your pack","your tools","your tool","has a","has an","carries a","carrying a","i have a","i have an","i ve got a"})){
        int owner=any({"my pack","my backpack","my tool","my tools","i have a","i have an","i ve got a"})?i:named>=0?named:receiver;
        if(owner<0 || owner>=size() || (owner!=i && !sees(p,people[owner].pos))) return "Don't assume someone else's possessions.";
        auto& q=people[owner];
        if(!((any({"pack","backpack"}) && q.pack) || (any({"tool","tools"}) && q.tool) ||
             (any({"log","logs"}) && q.load))) return "That possession isn't in the known inventory.";
    }
    if(any({"river","stream","creek","lake","pond","pool","spring","shore","reeds","berries"}) &&
       any({"near","by","behind","past","beside","along","at","follow","found","see","across","beyond","under","next to"})){
        if(any({"river","creek","stream","pool","shore"})) return "Use a verified destination instead of a guessed route.";
        if(any({"lake","pond","spring"}) && knownNode(i,2)<0) return "You don't know the water location.";
        if(has("berries") && knownNode(i,3)<0) return "You haven't located berries.";
        if(has("reeds") && !p.known[3] && !sees(p,resources[3])) return "You haven't seen reeds.";
    }
    int kind=0;
    if(c.action=="give-directions" || c.action=="offer-to-lead") kind=subject;
    if(purpose(c.action)==Invitation) for(int n=1;n<=3;n++) if(c.action.ends_with(topicName(n))) kind=n;
    int node=knownNode(i,kind);
    if(kind && node<0) return "You don't know a usable destination.";
    int direction=-1;
    for(int d=0;d<8;d++) if(has(compassPoint(d))){
        if(direction>=0) return "Give one verified bearing only.";
        direction=d;
    }
    if(direction>=0 || words.find_first_of("0123456789")!=std::string::npos || c.action=="give-directions"){
        if(node<0) return "Leave out unverified directions, distances and numbers.";
        auto origin=c.action=="give-directions"?people[initiator].pos:p.pos;
        auto point=nodePosition(kind,node);
        double range=origin.distance(point);
        if((direction>=0 && direction!=bearing(origin,point)) || (direction<0 && range>=2 && c.action=="give-directions"))
            return "Use the supplied compass bearing or choose a different response.";
        std::istringstream tokens(text);
        std::string word;
        while(tokens>>word) if(word[0]>='0' && word[0]<='9'){
            if(word!=std::to_string(int(range+.5)) && word!=std::to_string(int(range+.5))+"m")
                return "Use the verified distance in metres or omit it.";
        }
    }
    if(any({"i found","i know where","i see","there is","there s","i spotted","i can see"})){
        if(any({"water","spring","pond"}) && knownNode(i,2)<0) return "You haven't located water.";
        if(any({"wood","timber","logs"}) && knownNode(i,1)<0) return "No known usable wood.";
        if(any({"food","berries"}) && knownNode(i,3)<0) return "You haven't located food.";
    }
    if(meeting){
        if(direct && controlled[i] && !has(foldedSpeech(people[transcript.back().actor].name)) &&
           !any({"yes","no","sorry","sure","agreed","okay","i can","i cannot","i can t","i won t","i don t know","i m not sure","instead","you"}))
            return "Answer the request directly. Address the asker by first name and accept, decline or explain uncertainty.";
        auto claim=words.substr(0,words.find_first_of(".!?@"));
        auto tokens=speechTokens(claim);
        if(tokens.find(" i ll ")!=std::string::npos || tokens.find(" i m taking ")!=std::string::npos){
            int job=tokens.find(" wood ")!=std::string::npos || tokens.find(" timber ")!=std::string::npos?1:
                tokens.find(" water ")!=std::string::npos?2:tokens.find(" food ")!=std::string::npos ||
                tokens.find(" berries ")!=std::string::npos?3:tokens.find(" scout ")!=std::string::npos?4:0;
            if(job && job!=c.target) return "The commitment contradicts your selected job.";
        }
        if(!direct && redundant(i,words,0)) return "Someone already said this. Agree by name, add a new point or stay quiet.";
        if(!direct && !suggestion(c.action) && any({"wood","timber","water","food","berries","scout"}) &&
           !any({"near","after","before","while","because","together","join","too","instead","help","same"})){
            for(int j=0;j<size();++j) if(member(j) && i!=j && sameCamp(i,j) && workPlan[j]==c.target && named<0)
                return "Avoid repeating the same plan. Acknowledge "+people[j].name+" in your own words.";
        }
    }
    if((c.action=="accept-order" || c.action=="follow") && any({"i refuse","i won t","no thanks","not going","i decline"}))
        return "Your words conflict with acceptance. Choose refuse if you disagree.";
    return {};
}
