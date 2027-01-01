#include "../Source/Genisis/Storm.h"
#include <iostream>
#include <iomanip>
#include <cstdint>
using namespace Clearing;
static uint64_t hashState(const std::string& data){
    uint64_t h=14695981039346656037ull;
    for(unsigned char c:data) h=(h^c)*1099511628211ull;
    return h;
}

static int wood(const Storm& s){
    int total=0;
    for(auto& tree:s.trees) total+=tree.stock;
    for(auto& p:s.people){
        // A fishing rod keeps its original stick in the owner's pack.
        total+=p.load+p.wood+p.sticks+p.rack.sticks+int(p.rod);
        // A fitting reserves its materials until installation. Cancellation
        // puts those same boards back in the pack.
        if(p.job.type>=100) total+=s.kit[p.job.type-100].wood;
    }
    return total;
}
static bool run(unsigned seed,int count,Biome region,double giving=-1){
    Storm sim(seed,false,count,region);
    if(giving>=0) for(auto& p:sim.people) p.giving=giving;
    Storm control=sim;
    int first=0,cold=0,sleep=0,under=0,kept=0,alone=0,taught=0,occupancy[30]{};
    int stalled[30]{},longest=0;
    int lastDrink[30]{},recover[30]{},finalEvent=0,stock=wood(sim);
    double satisfaction=0;
    auto fail=[&](const char* reason,int i){
        std::cerr<<"FAIL seed="<<seed<<" biome="<<region<<" n="<<count<<" t="<<sim.time<<" actor="<<i+1<<" "<<reason<<"\n";
        return false;
    };
    int accounted=stock;
    for(int tick=1;tick<=7200;tick++){
        struct State {
            Task task;
            Job job;
            Point pos;
            int work;
            bool unplanted;
            std::array<int,TechniqueCount> trials;
        };
        std::array<State,30> before;
        for(int i=0;i<count;i++){
            auto& p=sim.people[i];
            before[i]={p.task,p.job,p.pos,p.work,p.garden.crop==Crop::Empty,{}};
            std::copy_n(p.trials,TechniqueCount,before[i].trials.begin());
        }
        control.step();
        for(int k=0;k<5;k++) sim.sense();
        sim.step();
        int left=wood(sim);
        if(left>stock) return fail("wood created",-1);
        stock=left;
        int now=left;
        for(int i=0;i<count;i++){
            auto& current=sim.people[i];
            auto& prev=before[i];
            if(current.sticks<0 || current.stone<0 || current.fibre<0 || current.provisions<0 || current.wood<0)
                return fail("negative stock",i);
            for(int k=Rope;k<Footings;k++) accounted-=(current.trials[k]-prev.trials[k])*recipes[k].sticks;
            // One stick becomes a digging implement when a plot is started.
            if(prev.unplanted && current.garden.crop!=Crop::Empty && current.garden.tool){
                if(current.garden.labor!=1) return fail("garden tool without planting work",i);
                --accounted;
            }
            if(current.job.type!=prev.job.type){
                if(current.job.type==80) --accounted;
                if(prev.job.type>=100 && current.furniture[prev.job.type-100])
                    accounted-=sim.kit[prev.job.type-100].wood;
            }
            bool active=current.task==Gather || current.task==Lift || current.task==Carry ||
                current.task==Deliver || current.task==Study || current.task==Build || current.job.type>=0;
            if(!active || current.task!=prev.task || current.job.type!=prev.job.type ||
               current.work!=prev.work || current.job.remaining!=prev.job.remaining || current.pos.distance(prev.pos)>.01)
                stalled[i]=0;
            else if(++stalled[i]>360) return fail("six minutes without work or movement",i);
            longest=std::max(longest,stalled[i]);
        }
        if(accounted!=now) return fail("unexplained wood transfer",-1);
        if(!first && sim.roofs()) first=tick;
        if(sim.events.size()>960 || sim.trees.size()>2000 || sim.phaseIndex) return fail("bounds",-1);
        for(auto& a:sim.agreements){
            if(a.id<=finalEvent) continue;
            if(giving>=0 && a.id<95 && (a.to==0||a.from==0))
                std::cout<<"Event "<<a.id<<" t="<<tick<<" from "<<a.from+1<<" to "<<a.to+1<<" kind="<<a.kind<<"\n";
            finalEvent=a.id;
        }
        for(auto& a:sim.agreements) if(a.finished==tick && a.outcome==1 && (a.kind==Ask || a.kind==Lesson || a.kind==Design)) ++kept;
        std::fill_n(occupancy,30,0);
        for(int k=0;k<int(sim.trees.size());k++){
            auto& t=sim.trees[k];
            if(t.stock<0 || (t.owner>=0 && sim.people[t.owner].source!=k)) return fail("bad stock or lease",t.owner);
        }
        for(int i=0;i<count;i++){
            auto& p=sim.people[i];
            if(p.source>=0 && sim.trees[p.source].owner!=i) return fail("bad source",i);
            if(p.partner>=0 && sim.people[p.partner].partner!=i) return fail("broken pair",i);
            if(p.bed>=0 && sim.people[p.bed].guest!=i) return fail("unmatched bed",i);
            if(p.guest>=0 && sim.people[p.guest].bed!=i) return fail("unmatched guest",i);
            if(p.obligation && (!sim.fact(p.obligation) || sim.fact(p.obligation)->outcome)) return fail("lost obligation",i);
            if(p.collapse){if(++recover[i]>18) return fail("stuck collapsed",i);}
            else recover[i]=0;
            if(p.thirst==0) lastDrink[i]=tick;
            if(tick-lastDrink[i]>1440) return fail("no water for two days",i);
            for(int k=1;k<TechniqueCount;k++)
                if(p.skills[k] && p.teacher[k]>=0 && !sim.people[p.teacher[k]].skills[k]) return fail("teacher lacks skill",i);
            if(sim.covered(i)){
                int owner=sim.place(i);
                if(++occupancy[owner]>sim.kit[sim.people[owner].house].capacity) return fail("over capacity",i);
            }
            if(p.cold>.7) cold++;
            if(p.task==Sleep){sleep++;under+=sim.covered(i);}
            satisfaction+=p.mood;
        }
        if(tick%240==0){
            auto raw=sim.snapshot();
            if(raw!=control.snapshot()) return fail("determinism",-1);
            Storm loaded;
            if(!loaded.restore(raw) || loaded.snapshot()!=raw) return fail("reload",-1);
            sim=std::move(loaded);
        }
    }
    for(auto& p:sim.people){
        alone+=p.work==180 && p.guest<0 && p.bed<0;
        for(int k=1;k<TechniqueCount;k++) taught+=p.skills[k] && p.teacher[k]>=0;
    }
    std::cout<<"PASS seed="<<seed<<" biome="<<region<<" n="<<count<<" hash="<<std::hex<<hashState(sim.snapshot())
             <<std::dec<<" bytes="<<sim.snapshot().size()<<" roofs="<<sim.roofs()<<" first="<<first<<" coldHours="<<cold/3600.
             <<" coveredSleep="<<under/double(std::max(sleep,1))<<" kept="<<kept<<" solo="<<alone<<" taught="<<taught
             <<" stationary="<<longest<<" mood="<<satisfaction/(7200*count)<<" giving="<<giving<<"\n";
    return true;
}
int main(){
    int failed=0;
    for(int seed:{731,97,882}) for(int count:{1,8,30}) for(auto region:{Forest,Ridge,Marsh})
        failed+=!run(seed,count,region);
    for(double giving:{.1,.9}) failed+=!run(731,8,Forest,giving);
    return failed?1:0;
}
