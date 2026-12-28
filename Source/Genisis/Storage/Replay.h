#pragma once
#include "../Storm.h"
#include <fstream>

namespace Clearing {
// Optional append-only export. It has no provider dependencies and never runs
// during ordinary autosaves. A final checkpoint detects any uncaptured input.
struct Replay {
    std::ofstream out;
    static unsigned mask(const std::array<bool,30>& flags){
        unsigned bits=0;
        for(int i=0;i<30;i++) if(flags[i]) bits|=1u<<i;
        return bits;
    }
    static void apply(std::array<bool,30>& flags,unsigned bits){
        for(int i=0;i<30;i++) flags[i]=(bits>>i)&1;
    }
    void begin(const wchar_t* path,Storm& s){
        out.open(path,std::ios::binary);
        out<<std::setprecision(17)<<"ClearingReplay 6 "<<std::quoted(s.snapshot())<<'\n';
    }
    void input(Storm& s,char kind){
        out<<kind<<' '<<s.time<<' '<<s.start<<' '<<s.end<<' '<<int(s.weather)<<' '<<s.intensity
           <<' '<<s.phaseIndex<<' '<<mask(s.controlled)<<' ';
    }
    void validated(Storm& s,int i,const Storm::Choice& action,const std::string& reason,const std::string& speech={},bool online=false,int vote=0,int feeling=0,const std::string& thought={},const std::string& cause={}){
        if(!out.is_open()) return;
        input(s,'C');
        out<<i<<' '<<std::quoted(action.action)<<' '<<action.target<<' '<<std::quoted(reason)<<' '<<std::quoted(speech)<<' '<<online<<' '<<vote<<' '<<feeling<<' '<<std::quoted(thought)<<' '<<std::quoted(cause)<<'\n';
    }
    void usage(Storm& s,int actor,int tokens,bool online,double price){
        if(!out.is_open()) return;
        input(s,'T');
        out<<actor<<' '<<tokens<<' '<<online<<' '<<price<<'\n';
    }
    void householdRequest(Storm& s,int i,int j){
        if(!out.is_open()) return;
        input(s,'H');
        out<<i<<' '<<j<<'\n';
    }
    void step(Storm& s,const Storm::DeferredWitnesses& deferred={}){
        if(!out.is_open()) return;
        input(s,'S');
        out<<mask(s.waiting)<<' '<<mask(s.fallback)<<' '<<mask(deferred)<<'\n';
    }
    bool finish(Storm& s){
        if(!out.is_open()) return true;
        input(s,'E');
        out<<std::quoted(s.snapshot())<<'\n';
        out.close();
        return out.good();
    }
    static bool play(std::istream& in,Storm& s){
        int version=0;
        std::string text;
        if(!(in>>text>>version) || text!="ClearingReplay") return false;
        if(version==1){
            fprintf(stderr,"Replay 1 requires the original simulation. Use the a16b0e8 verifier for the review tapes.\n");
            return false;
        }
        int schema=0;
        if((version<2 || version>6) || !(in>>std::quoted(text)) ||
           !s.restore(text,&schema)) return false;
        // Historical tapes require every byte of their original projection.
        const bool previous=schema==19;
        struct ReplayGuard {
            Storm& world;
            ~ReplayGuard(){
                world.replayBeforePlans=world.replayBeforeBays=false;
                world.replayBeforeHouseholds=world.replayBeforeSections=false;
            }
        } guard{s};
        s.replayBeforePlans=previous;
        s.replayBeforeBays=schema<21;
        s.replayBeforeHouseholds=schema<22;
        s.replayBeforeSections=schema<23;
        int time,climate,phase;
        unsigned active,waiting,fallback;
        char kind;
        while(in>>kind>>time>>s.start>>s.end>>climate>>s.intensity>>phase>>active){
            if(time!=s.time || phase<s.phaseIndex || phase>5 || climate<0 || climate>Frost) return false;
            while(s.phaseIndex<phase) s.sense();
            s.weather=Climate(climate);
            apply(s.controlled,active);
            if(kind=='T'){
                int actor,tokens;bool online;double price;
                if(!(in>>actor>>tokens>>online>>price) || actor<0 || actor>=s.size() || tokens<0 || !std::isfinite(price)) return false;
                s.usage.add(time/720,actor,tokens,online,price);
            } else if(kind=='H'){
                int i,j;
                if(schema<22 || !(in>>i>>j) || !s.askHousehold(i,j)) return false;
            } else if(kind=='S'){
                if(!(in>>waiting>>fallback)) return false;
                apply(s.waiting,waiting);
                apply(s.fallback,fallback);
                unsigned witnesses=0;
                if(version>=6 && !(in>>witnesses)) return false;
                Storm::DeferredWitnesses deferred{};
                apply(deferred,witnesses);
                s.step(deferred);
            } else if(kind=='C'){
                Storm::Choice action;
                int actor;
                if(!(in>>actor>>std::quoted(action.action)>>action.target>>std::quoted(text)) ||
                   actor<0 || actor>=s.size()) return false;
                s.observe(s.people[actor]);
                std::string speech;
                bool online=false;
                if(version>=3 && !(in>>std::quoted(speech)>>online)) return false;
                int vote=0,feeling=0;
                if(version>=4 && !(in>>vote>>feeling)) return false;
                std::string thought,cause;
                if(version>=5 && !(in>>std::quoted(thought)>>std::quoted(cause))) return false;
                if(!s.commit(actor,action,s.options(actor),speech,vote,feeling,thought,cause)) return false;
                if(action.action!="delegate" && !Storm::suggestion(action.action))
                    s.recordReflection(actor,action.action,thought);
                s.decision(actor,online?"ChatGPT":"Local",text);
            } else if(kind=='E'){
                if(!(in>>std::quoted(text))) return false;
                if(previous && (!s.groupPlan.members.empty() || s.nextParty)) return false;
                if(s.replayBeforeBays && std::any_of(s.people.begin(),s.people.end(),
                   [](const Person& p){return p.project.extension.side!=0;})) return false;
                auto actual=s.snapshot(schema);
                if(actual==text) return true;
                auto offset=std::mismatch(actual.begin(),actual.end(),text.begin(),text.end()).first-actual.begin();
                fprintf(stderr,"Difference at %lld: %.100s vs %.100s\n",(long long)offset,actual.c_str()+offset,text.c_str()+offset);
                return false;
            }
            else return false;
        }
        return false;
    }
};
}
