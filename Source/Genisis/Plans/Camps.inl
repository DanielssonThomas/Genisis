// Slots are append-only and correspond to permanent person IDs.
std::vector<int> homeCamp;
std::vector<CampCouncil> otherCouncils;
int meetingCamp=0;
int campCount() const {return 1+int(otherCouncils.size());}
int campOf(int i) const {return homeCamp.empty()?0:homeCamp[i];}
bool sameCamp(int i,int j) const {return campOf(i)==campOf(j);}
int campSize(int c) const {
    return homeCamp.empty()?size():int(std::count(homeCamp.begin(),homeCamp.end(),c));
}
CampCouncil& council(int c){return c?otherCouncils[c-1]:static_cast<CampCouncil&>(*this);}
const CampCouncil& council(int c) const {return c?otherCouncils[c-1]:static_cast<const CampCouncil&>(*this);}
CampCouncil& councilFor(int i){return council(campOf(i));}
const CampCouncil& councilFor(int i) const {return council(campOf(i));}

void partitionCamps(int requested){
    int count=std::clamp(requested,1,std::min(3,size()));
    otherCouncils.clear();
    homeCamp.clear();
    if(count==1) return;
    otherCouncils.resize(count-1);
    homeCamp.resize(size());
    std::mt19937 draw(seed);
    for(int i=0;i<size();++i){
        homeCamp[i]=i%count;
        std::swap(homeCamp[i],homeCamp[draw()%unsigned(i+1)]);
    }
}
void openMeeting(int c){
    meetingCamp=c;
    ++session;
    turn=extraReplies=0;
    turns=campSize(c);
    finishedSpeaking=0;
}
