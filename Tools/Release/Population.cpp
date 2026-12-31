#include "../../Source/Genisis/Storm.h"
#include <chrono>
#include <fstream>
#include <iostream>
#include <numeric>
#include <stdexcept>
using namespace Clearing;

namespace {
using Clock=std::chrono::steady_clock;
constexpr int interval=1600;

struct Activity {
    int talk=0,combat=0,weather=0,night=0,travel=0,gather=0,build=0,repairs=0;
    int peakSites=0,peakOccupied=0;

    void observe(const Storm& s,const Storm& before){
        talk+=s.talking();
        combat+=s.tactical();
        weather+=s.active();
        night+=daylight(s.time).day==0;
        int sites=0,occupied=0;
        for(int i=0;i<s.size();++i){
            auto& p=s.people[i];
            auto& old=before.people[i];
            if(p.pos.distance(old.pos)>.001) ++travel;
            if(p.load>old.load) ++gather;
            if(p.work>old.work) ++build;
            if(p.project.mending>old.project.mending ||
                (p.project.repaired && p.project.condition>old.project.condition)) ++repairs;
            sites+=p.project.claimed() && p.work<180;
            occupied+=s.shelter(i).capacity && s.covered(i) && p.bed<0;
            auto ledger=s.materials(i);
            if(ledger.loose<0 || ledger.used<0 || ledger.loose+ledger.used!=p.wood ||
               p.load<0 || p.sticks<0 || p.provisions<0 || !std::isfinite(p.pos.x) || !std::isfinite(p.pos.y))
                throw std::runtime_error("invalid resident or materials");
        }
        peakSites=std::max(peakSites,sites);
        peakOccupied=std::max(peakOccupied,occupied);
    }
};

struct Checkpoint {
    size_t bytes;
    double snapshotUs,restoreUs;
};

Checkpoint verify(Storm& s,Storm& copy){
    auto start=Clock::now();
    auto raw=s.snapshot();
    auto saved=Clock::now();
    if(!copy.restore(raw)) throw std::runtime_error("restore rejected");
    auto loaded=Clock::now();
    if(copy.snapshot()!=raw) throw std::runtime_error("round trip differs");
    using Microseconds=std::chrono::duration<double,std::micro>;
    return {raw.size(),Microseconds(saved-start).count(),Microseconds(loaded-saved).count()};
}

void run(std::ostream& out,int seed,int count,int calls){
    Storm s(seed,false,count);
    s.settle();
    Storm replay;
    int call=0;
    try {
        if(s.size()!=count || s.population()!=count) throw std::runtime_error("population mismatch");
        verify(s,replay);
        while(call<calls){
            int n=std::min(interval,calls-call);
            std::vector<double> cost;
            cost.reserve(n);
            Activity a;
            int start=s.time;
            for(int k=0;k<n;++k){
                auto begin=Clock::now();
                s.step();
                auto end=Clock::now();
                ++call;
                cost.push_back(std::chrono::duration<double,std::micro>(end-begin).count());
                if(s.size()!=count || s.population()!=count) throw std::runtime_error("resident lost");
                a.observe(s,replay);
                replay.step();
            }
            if(s.time<=start || s.size()!=count) throw std::runtime_error("population or clock stalled");
            if(s.snapshot()!=replay.snapshot()) throw std::runtime_error("forward replay differs");
            auto checkpoint=verify(s,replay);
            std::sort(cost.begin(),cost.end());
            auto percentile=[&](int p){return cost[(n*p+99)/100-1];};
            double seconds=std::accumulate(cost.begin(),cost.end(),0.)/1e6;
            int stalls=int(std::count_if(cost.begin(),cost.end(),[](double us){return us>=16667.;}));
            out<<"verified,"<<count<<','<<s.size()<<','<<seed<<','<<call<<','<<n<<','<<s.time<<','
               <<s.time-start<<','<<checkpoint.bytes<<','<<seconds<<','<<n/seconds<<','<<percentile(50)<<','
               <<percentile(95)<<','<<percentile(99)<<','<<cost.back()<<','<<stalls<<','
               <<a.talk<<','<<a.combat<<','<<a.weather<<','<<a.night<<','<<a.travel<<','<<a.gather<<','
               <<a.build<<','<<a.repairs<<','<<a.peakSites<<','<<a.peakOccupied<<','<<s.roofs()<<','
               <<s.beasts.size()<<','<<s.trees.size()<<','<<s.population()<<','
               <<checkpoint.snapshotUs<<','<<checkpoint.restoreUs<<std::endl;
        }
    } catch(const std::exception& e){
        std::cerr<<"seed="<<seed<<" population="<<count<<" call="<<call<<" time="<<s.time<<" "<<e.what()<<std::endl;
        throw;
    }
}

// The same roster, clock and rules advance both sides. Alternate the first
// runner to avoid consistently charging one side for a cold checkpoint.
void regional(std::ostream& out,int seed,int count,int camps,int calls){
    Storm world(seed,false,count,Forest,false,Storm::CampTerrain);
    world.settle(camps);
    Storm full;
    verify(world,full);
    if(world.campCount()!=camps || world.size()!=count) throw std::runtime_error("opening partition differs");
    for(int call=0;call<calls;){
        int n=std::min(interval,calls-call);
        std::vector<double> direct,scheduled;
        direct.reserve(n);
        scheduled.reserve(n);
        int start=world.time;
        auto measure=[](Storm& s,Storm::StandChecks mode,std::vector<double>& costs){
            auto begin=Clock::now();
            s.step({},mode);
            costs.push_back(std::chrono::duration<double,std::micro>(Clock::now()-begin).count());
        };
        for(int k=0;k<n;++k,++call){
            if(call%2) measure(full,Storm::StandChecks::Exhaustive,direct);
            measure(world,Storm::StandChecks::Scheduled,scheduled);
            if(!(call%2)) measure(full,Storm::StandChecks::Exhaustive,direct);
            if(world.time!=full.time || world.population()!=count || full.population()!=count){
                std::cerr<<"seed="<<seed<<" population="<<count<<" camps="<<camps<<" call="<<call+1
                         <<" scheduled t="<<world.time<<" members="<<world.population()
                         <<" full t="<<full.time<<" members="<<full.population()
                         <<" equal="<<(world.snapshot()==full.snapshot())<<std::endl;
                for(auto& p:full.people) if(p.departed)
                    std::cerr<<"slot "<<p.id<<" cause "<<p.deathCause<<" at "<<p.diedAt<<std::endl;
                throw std::runtime_error("roster or world clock failed");
            }
        }
        if(world.time<=start || world.snapshot()!=full.snapshot())
            throw std::runtime_error("stalled clock or regional divergence at "+std::to_string(call));
        size_t workspace=world.surveys.capacity()*sizeof(Storm::StandSurvey);
        for(auto& batch:world.surveys) workspace+=batch.trunks.capacity()*sizeof(Point);
        Storm restored;
        auto checkpoint=verify(world,restored);
        world=std::move(restored);
        auto write=[&](const char* policy,std::vector<double>& samples){
            std::sort(samples.begin(),samples.end());
            double elapsed=std::accumulate(samples.begin(),samples.end(),0.)/1e6;
            auto p95=samples[(n*95+99)/100-1];
            out<<count<<','<<camps<<','<<seed<<','<<call<<','<<n<<','<<world.time<<','<<world.time-start<<','
                <<policy<<','<<elapsed<<','<<p95<<','<<samples.back()<<','<<checkpoint.bytes<<','
                <<checkpoint.restoreUs<<','<<(policy==std::string("full")?0:workspace)<<",0,"
                <<(p95>2000 || samples.back()>=16667?"hold":"within")<<std::endl;
        };
        write("full",direct);
        write("scheduled",scheduled);
    }
}
}

int main(int argc,char** argv){
    try {
        bool regions=argc==4 && std::string(argv[3])=="regions";
        if(!regions && argc!=3) return 2;
        int calls=std::stoi(argv[1]);
        if(calls<512 || calls>1000000) return 2;
        std::ofstream out;
        out.exceptions(std::ios::badbit|std::ios::failbit);
        out.open(argv[2]);
        out.precision(12);
        if(regions){
            out<<"residents,camps,seed,calls,samples,world_s,delta_s,checks,step_s,p95_us,max_us,bytes,restore_us,survey_bytes,divergence,growth_gate\n";
            for(int count:{8,30}) for(int camps:{2,3}) for(int seed:{44,473}) regional(out,seed,count,camps,calls);
            return 0;
        }
        out<<"status,requested,accepted,seed,calls,samples,world_s,delta_s,bytes,step_s,steps_per_s,"
              "p50_us,p95_us,p99_us,max_us,ge16667_us,talk_calls,tactical_calls,weather_calls,night_calls,"
              "moves,load_gains,work_gains,repair_actions,peak_sites,peak_covered_owners,roofs,beasts,trees,residents,snapshot_us,restore_us\n";
        for(int request:{50,100,200,500}){
            Storm probe(44,false,request);
            out<<"unsupported,"<<request<<','<<probe.size()<<std::string(29,',')<<std::endl;
            if(probe.size()!=30) throw std::runtime_error("unexpected constructor limit");
        }
        for(int count:{8,30}) for(int seed:{44,473}) run(out,seed,count,calls);
        out.close();
    } catch(const std::exception& e){
        std::cerr<<e.what()<<std::endl;
        return 1;
    }
}
