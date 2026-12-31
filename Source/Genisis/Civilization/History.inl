// Included by Storm. Keep the evidence after event rotation or a worker's death.
struct History {
    struct Finding { int at,worker,technique; };
    struct Batch { int at,worker; };
    struct Setback { int lostAt,capability,restoredAt=-1; };
    enum { Supplies, Smelting, Axes, Capabilities };
    enum { Logs=-1, Sticks=-2, Reeds=-3, Brace=-4, Block=-5 };
    struct Work {
        int at=-1,worker=-1,job=0,result=0;
    };
    int stoneAt=-1,bronzeAt=-1;
    Work stone,bronze;
    // In a partitioned world the global milestone alone cannot attest local work.
    std::vector<Work> localBronze;
    std::vector<Finding> discoveries;
    std::vector<Batch> batches;
    std::vector<Setback> setbacks;
    std::bitset<TechniqueCount+1> known;
    int stoneSeconds(int now) const {return bronzeAt<0?now:bronzeAt;}
    int bronzeSeconds(int now) const {return bronzeAt<0?0:now-bronzeAt;}
    // Derived on restore so ongoing losses take constant time to update.
    std::array<int,Capabilities> open;
    History(){open.fill(-1);}
    bool suspended(int capability) const {return open[capability]>=0;}
    void availability(int capability,bool active,int now){
        auto& current=open[capability];
        if(active && current>=0){
            setbacks[current].restoredAt=now;
            current=-1;
        }else if(!active && current<0){
            current=int(setbacks.size());
            setbacks.push_back({now,capability});
        }
    }
} history;

void rememberFinding(int i,int technique){
    if(history.known[technique]) return;
    history.known.set(technique);
    history.discoveries.push_back({time,i,technique});
}

// Historical recognition is permanent. A living smith with remaining ore
// and a surviving tool are separate from the most recent supply review.
void reviewAge(){
    if(history.bronzeAt<0 && (history.batches.size()<2 || history.bronze.at<0 ||
        coverage.streak<4 || springWaste)) return;
    bool maker=false,axe=false;
    int copper=unmined(Good::Copper),tin=unmined(Good::Tin);
    for(auto& p:people) if(!p.departed){
        maker|=p.metalworking;
        axe|=p.carriedStock(Good::BronzeAxe)>0;
        copper+=p.carriedStock(Good::Copper);
        tin+=p.carriedStock(Good::Tin);
    }
    bool production=maker && copper>=9 && tin>=1;
    if(history.bronzeAt<0) history.bronzeAt=time;
    history.availability(History::Supplies,coverage.streak>=4 && !springWaste,time);
    history.availability(History::Smelting,production,time);
    history.availability(History::Axes,axe,time);
}

void stoneJob(int i,int job,int result){
    if(history.stoneAt>=0 || !people[i].skills[StoneAxe]) return;
    history.stoneAt=time;
    history.stone={time,i,job,result};
}
const History::Work& bronzeWork(int camp) const {
    return campCount()==1?history.bronze:history.localBronze[camp];
}
void bronzeJob(int i,int job){
    if(campCount()>1){
        auto& work=history.localBronze[campOf(i)];
        if(work.at<0) work={time,i,job,1};
    }
    if(history.bronze.at<0) history.bronze={time,i,job,1};
    reviewAge();
}
