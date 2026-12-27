// An observer of ordinary rules play. No task, weather or stock is assigned here.
#include "../../Source/Genisis/Motion/Intent.h"
#include <cassert>
#include <fstream>
#include <iostream>
using namespace Clearing;
namespace C=Clearing::Construction;

struct Progress {
    int project=-1,phase=-1,work=0,wood=0,load=0;
    Task task=Think;
    bool covered=false,recovered=false,resumed=false,anchored=false;
    bool harvested=false,delivered=false,interrupted=false,wasBuilding=false,done=false;
    double tired=0;
};
int main(int argc,char** argv){
    const int seed=argc>1?std::stoi(argv[1]):473;
    const int count=argc>2?std::stoi(argv[2]):8;
    const int steps=argc>3?std::stoi(argv[3]):4800;
    if(count<1 || count>30 || steps<1) return 2;
    Storm s(seed,false,count);
    s.settle();
    std::vector<Progress> prev(count);
    const auto name="Intermediate/Lifecycle-"+std::to_string(seed)+"-"+std::to_string(count);
    std::ofstream out(name+".csv");
    assert(out);
    out<<"call,second,id,task,source,carried,delivered,loose,installed,work,design,phase,active,tool,siteX,siteY,stability,drainage,moisture,flood,condition,weather,tired,cold,wet,cover,protected,recovery,roofs,discussion,encounter,reason\n";
    int sites=0,overlap=0,partners=0,anchors=0,chat=0,encounters=0,weather=0,delivered=0,reloads=0;
    std::set<int> courses;
    Storm copy;
    for(int tick=0;tick<steps;++tick){
        if(tick%257==0){
            auto raw=s.snapshot();
            if(!copy.restore(raw) || copy.snapshot()!=raw){
                std::cerr<<"Lifecycle checkpoint failed seed "<<seed<<" tick "<<tick<<" time "<<s.time<<'\n';
                return 3;
            }
            ++reloads;
        }
        s.step();copy.step();
        if(tick%257==256 || tick+1==steps) assert(s.snapshot()==copy.snapshot());
        int active=0;
        for(int i=0;i<count;++i){
            auto& p=s.people[i];
            auto& v=prev[i];
            bool claimed=p.project.claimed();
            auto anchor=s.constructionAnchor(i);
            if(claimed && p.work<180) ++active;
            if(claimed && v.project<0) ++sites;
            int stage=claimed?C::stage(p.work):-1;
            auto ledger=s.materials(i);
            assert(ledger.loose>=0 && ledger.used>=0 && ledger.used+ledger.loose==p.wood);
            if(anchor.active){
                assert(claimed && (p.task==Build || p.job.type>=100) && anchor.phase==stage && anchor.progress>=0 && anchor.progress<=1);
                assert(Motion::work(s,i)!=Motion::Action::Idle);
                if(stage<C::Occupied) courses.insert(stage);
                ++anchors;v.anchored=true;
            }
            if(p.load){
                assert(Motion::work(s,i)==Motion::Action::Haul || s.tactical());
                v.harvested=true;
                if(p.partner>=0) ++partners;
            }
            if(v.load && !p.load && p.wood>v.wood){
                assert(p.wood==v.wood+v.load);
                delivered+=v.load;v.delivered=true;
            }
            if(v.task==Build && p.task!=Build && p.work<180 && claimed && s.ready(p)) v.interrupted=true;
            bool under=s.covered(i);
            if(s.shelter(i).capacity && p.work==180) v.done=true;
            if(v.done && under && p.task==Sleep && p.tired<v.tired) v.recovered=true;
            if(v.recovered && p.task!=Sleep && p.task!=Rest && p.task!=Think) v.resumed=true;
            if(tick==0 || p.task!=v.task || p.wood!=v.wood || p.load!=v.load ||
               under!=v.covered || anchor.active!=v.wasBuilding || stage!=v.phase ||
               (p.task==Build && p.work!=v.work && p.work%10==0)){
                auto g=s.assessGround(p.site);
                auto e=s.exposureAt(i);
                out<<tick<<','<<s.time<<','<<p.id<<','<<int(p.task)<<','<<p.source<<','<<p.load<<','<<p.wood<<','
                    <<ledger.loose<<','<<ledger.used<<','<<p.work<<','<<p.project.design<<','<<stage<<','<<anchor.active
                    <<','<<int(anchor.tool)<<','<<p.site.x<<','<<p.site.y<<','<<g.stability<<','<<g.drainage<<','
                    <<g.moisture<<','<<g.flood<<','<<p.project.condition<<','<<(s.active()?s.weather:Fair)<<','
                    <<p.tired<<','<<p.cold<<','<<p.wet<<','<<e.cover<<','<<under<<','<<e.recovery<<','<<s.roofs()
                    <<','<<s.talking()<<','<<s.tactical()<<','<<std::quoted(p.reason)<<'\n';
            }
            v.project=p.project.design;v.phase=stage;v.work=p.work;v.wood=p.wood;v.load=p.load;
            v.task=p.task;v.covered=under;v.wasBuilding=anchor.active;v.tired=p.tired;
        }
        if(active>1) ++overlap;
        if(active && s.talking()) ++chat;
        if(s.tactical()) ++encounters;
        if(active && s.active()) ++weather;
    }
    int complete=0,paused=0,rested=0;
    for(int i=0;i<count;++i){
        auto& v=prev[i];
        if(v.harvested && v.delivered && v.anchored && v.done && v.recovered && v.resumed){
            std::cout<<"Natural cycle resident "<<i+1<<" "<<s.people[i].name<<'\n';++complete;
        }
        paused+=v.interrupted;rested+=v.recovered;
    }
    std::cout<<"Natural seed="<<seed<<" population="<<count<<" calls="<<steps<<" seconds="<<s.time
             <<" roofs="<<s.roofs()<<" claims="<<sites<<" overlap="<<overlap<<" anchors="<<anchors
             <<" phases="<<courses.size()<<" delivered="<<delivered<<" joint="<<partners<<" chat="<<chat
             <<" encounters="<<encounters<<" badWeather="<<weather<<" interrupted="<<paused<<" slept="<<rested
             <<" complete="<<complete<<" checkpointPairs="<<reloads<<'\n';
    if(argc==1) assert(complete && sites>1 && overlap && anchors && delivered && weather && courses.size()>=8);
    return 0;
}
