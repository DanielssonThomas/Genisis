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
        out<<std::setprecision(17)<<"ClearingReplay 2 "<<std::quoted(s.snapshot())<<'\n';
    }
    void input(Storm& s,char kind){
        out<<kind<<' '<<s.time<<' '<<s.start<<' '<<s.end<<' '<<int(s.weather)<<' '<<s.intensity
           <<' '<<s.phaseIndex<<' '<<mask(s.controlled)<<' ';
    }
    void validated(Storm& s,int i,const Storm::Choice& action,const std::string& reason){
        if(!out.is_open()) return;
        input(s,'C');
        out<<i<<' '<<std::quoted(action.action)<<' '<<action.target<<' '<<std::quoted(reason)<<'\n';
    }
    void step(Storm& s){
        if(!out.is_open()) return;
        input(s,'S');
        out<<mask(s.waiting)<<' '<<mask(s.fallback)<<'\n';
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
        if(version!=2 || !(in>>std::quoted(text)) || !s.restore(text)) return false;
        int time,climate,phase;
        unsigned active,waiting,fallback;
        char kind;
        while(in>>kind>>time>>s.start>>s.end>>climate>>s.intensity>>phase>>active){
            if(time!=s.time || phase<s.phaseIndex || phase>5 || climate<0 || climate>Frost) return false;
            while(s.phaseIndex<phase) s.sense();
            s.weather=Climate(climate);
            apply(s.controlled,active);
            if(kind=='S'){
                if(!(in>>waiting>>fallback)) return false;
                apply(s.waiting,waiting);
                apply(s.fallback,fallback);
                s.step();
            } else if(kind=='C'){
                Storm::Choice action;
                int actor;
                if(!(in>>actor>>std::quoted(action.action)>>action.target>>std::quoted(text)) ||
                   actor<0 || actor>=s.size()) return false;
                s.observe(s.people[actor]);
                if(!s.commit(actor,action,s.options(actor))) return false;
                s.decision(actor,"Local",text);
            } else if(kind=='E'){
                if(!(in>>std::quoted(text))) return false;
                auto actual=s.snapshot();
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
