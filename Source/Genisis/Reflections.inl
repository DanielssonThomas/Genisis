// Observer history. This is intentionally separate from model-facing memory.
struct Reflection {
    int at=0,other=-1,delta=0,line=0;
    std::string action,thought,cause;
};
std::vector<std::vector<Reflection>> reflections;
void recordReflection(int i,std::string action,std::string thought,int other=-1,int delta=0,
                      std::string cause={},int line=0){
    if(!fireside || (thought.empty() && !delta)) return;
    reflections[i].push_back({time,other,delta,line,action,thought,cause});
}
int evidenceFor(int i,int other) const {
    for(int n=int(transcript.size());n>0;--n){
        auto& line=transcript[n-1];
        if(line.session!=session) break;
        if(line.actor==other && (line.audience.contains(i)) && !line.words.empty()) return n;
    }
    return 0;
}
static int trustPoints(double value){return int(std::round(value*100));}
