#pragma once
#include "../Storm.h"
#include <fstream>

namespace Clearing {
// Optional append-only export. It has no provider dependencies and never runs
// during ordinary autosaves. A final checkpoint detects any uncaptured input.
struct Replay {
    std::ofstream out;
    // Versions 2â€“6 use one decimal word. Versions 7 and 8 write exactly one
    // word per 32 slots, as determined by the verified opening snapshot.
    static std::string mask(const DecisionFlags& flags){
        std::string field;
        for(int base=0;base<std::max(1,int(flags.bits.size()));base+=32){
            unsigned bits=0;
            for(int offset=0;offset<32;++offset) if(flags[base+offset]) bits|=1u<<offset;
            if(base) field+=' ';
            field+=std::to_string(bits);
        }
        return field;
    }
    static bool apply(std::istream& in,DecisionFlags& flags,int count){
        flags.resize(count);
        for(int base=0;base<count;base+=32){
            unsigned bits=0;
            if(!(in>>bits)) return false;
            for(int offset=0;offset<32 && base+offset<count;++offset)
                flags[base+offset]=((bits>>offset)&1)!=0;
        }
        return true;
    }
    void begin(const wchar_t* path,Storm& s){
        out.open(path,std::ios::binary);
        out<<std::setprecision(17)<<"ClearingReplay 8 "<<std::quoted(s.snapshot())<<'\n';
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
    // Admission is an input even when a transport is orphaned or fails.
    // A rules deferral carries no prompt or choice.
    void request(Storm& s,int actor,bool sent){
        if(!out.is_open()) return;
        input(s,'D');
        out<<actor<<' '<<sent<<'\n';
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
    void payment(Storm& s,const Storm::UnitRequest& q){
        if(!out.is_open()) return;
        input(s,'U');
        out<<q.action<<' '<<q.actor<<' '<<q.peer<<' '<<q.sequence<<'\n';
    }
    // Single-camp P has no payload. Multi-camp proposals identify the
    // nominee by permanent slot, as payments already do for both parties.
    void currencyProposal(Storm& s,int camp=0){
        if(!out.is_open()) return;
        input(s,'P');
        if(s.campCount()>1) out<<s.council(camp).currency.issuer-1;
        out<<'\n';
    }
    void civic(Storm& s,int actor,int motion,int rules,int officer=-1){
        if(!out.is_open()) return;
        input(s,'G');
        out<<actor<<' '<<motion<<' '<<rules<<' '<<officer<<'\n';
    }
    void step(Storm& s,const Storm::DeferredWitnesses& deferred={}){
        if(!out.is_open()) return;
        input(s,'S');
        auto complete=deferred;
        complete.resize(s.size());
        out<<mask(s.waiting)<<' '<<mask(s.fallback)<<' '<<mask(complete)<<'\n';
    }
    bool finish(Storm& s){
        if(!out.is_open()) return true;
        input(s,'E');
        out<<std::quoted(s.snapshot())<<'\n';
        out.close();
        return out.good();
    }
    static bool play(std::istream& in,Storm& s,bool internal=false,bool births=false){
        int version=0;
        std::string text;
        if(!(in>>text>>version) || text!="ClearingReplay") return false;
        if(version==1){
            fprintf(stderr,"Replay 1 requires the original simulation. Use the a16b0e8 verifier for the review tapes.\n");
            return false;
        }
        int schema=0;
        if((version<2 || version>8) || !(in>>std::quoted(text)) ||
           !s.loadRoster(text,&schema,internal?RosterReadLimit:PublicPopulation,true) || (version<7 && !s.publicRoster())) return false;
        s.controlledBirths=births;
        // Historical tapes require every byte of their original projection.
        const bool previous=schema==19;
        struct ReplayGuard {
            Storm& world;
            ~ReplayGuard(){
                world.controlledBirths=false;
                world.replayBeforeSupplyDetours=false;
                world.replayBeforeMasonry=world.replayBeforeSanitation=world.replayBeforeBronze=false;
                world.replayBeforeProfessions=world.replayBeforeMortality=false;
                world.replayBeforePlans=world.replayBeforeBays=false;
                world.replayBeforeHouseholds=world.replayBeforeSections=false;
                world.replayBeforePayments=false;
                world.replayBeforeEntrances=false;
                world.replayBeforeJourneys=world.replayBeforeCharters=world.replayBeforeDissent=false;
                world.replayInventory(Storm::CurrentSchema);
                world.finishWildlifeReplay();
                world.replayBeforeGear.active=false;
                world.replayBeforeStock=world.replayBeforeFurnishings=world.replayBeforeDuties=false;
                world.replayBeforeCare=world.replayBeforeNutrition=world.replayBeforeFire=false;
                world.replayBeforeNames=world.replayBeforeBarter=world.replayBeforeDisputes=false;
                world.historicalRestoration(false);
            }
        } guard{s};
        s.replayBeforeSupplyDetours=version<8;
        s.replayBeforeProfessions=schema<38;
        s.replayBeforeMasonry=schema<41;
        s.replayBeforeSanitation=schema<40;
        s.replayBeforeBronze=schema<39;
        s.replayBeforeMortality=schema<37;
        s.replayBeforePlans=previous;
        s.replayBeforeBays=schema<21;
        s.replayBeforeHouseholds=schema<22;
        s.replayBeforeSections=schema<23;
        s.replayBeforePayments=schema<45;
        s.replayBeforeEntrances=schema<Storm::EntranceSchema;
        s.replayBeforeJourneys=schema<Storm::JourneySchema;
        s.replayBeforeDissent=schema<Storm::DissentSchema;
        s.replayBeforeCharters=schema<Storm::CharterSchema;
        // Schema 47 first records gear choices and their physical consequences.
        s.replayInventory(schema);
        s.replayBeforeGear.active=schema<47;
        s.replayBeforeStock=schema<25;
        s.replayBeforeFurnishings=schema<26;
        s.replayBeforeDuties=schema<27;
        s.replayBeforeCare=schema<29;
        s.replayBeforeNutrition=schema<30;
        s.replayBeforeFire=schema<31;
        s.replayBeforeNames=schema<32;
        s.replayBeforeBarter=schema<33;
        s.replayBeforeDisputes=schema<34;
        s.historicalRestoration(schema<28);
        int time,climate,phase;
        char kind;
        while(in>>kind>>time>>s.start>>s.end>>climate>>s.intensity>>phase){
            if(time!=s.time || phase<s.phaseIndex || phase>5 || climate<0 || climate>Frost) return false;
            while(s.phaseIndex<phase) s.sense();
            s.weather=Climate(climate);
            if(!apply(in,s.controlled,s.size())) return false;
            if(kind=='D'){
                int actor,sent;
                if(schema<Storm::AllowanceSchema || !(in>>actor>>sent) || (sent!=0 && sent!=1) ||
                   !s.accountRequest(actor,sent!=0)) return false;
            } else if(kind=='T'){
                int actor,tokens;bool online;double price;
                if(!(in>>actor>>tokens>>online>>price) || !s.member(actor) || tokens<0 || !std::isfinite(price)) return false;
                s.usage.add(time/720,actor,tokens,online,price);
            } else if(kind=='U'){
                Storm::UnitRequest q{};
                int action;
                if(schema<45 || !(in>>action>>q.actor>>q.peer>>q.sequence) ||
                   action<Storm::DepositUnit || action>Storm::OfferUnit) return false;
                q.action=Storm::UnitAction(action);
                q.quotedAt=time;
                if(!s.settleUnit(q)) return false;
            } else if(kind=='G'){
                int actor,motion,rules,officer;
                if(schema<Storm::CharterSchema || !(in>>actor>>motion>>rules>>officer) ||
                   (schema<Storm::AssociationSchema && motion>Charter::HuntLimit) ||
                   (schema<Storm::DissentSchema && motion>Charter::SurveyVote) ||
                   (schema<Storm::SurveySchema && motion>Charter::Resolve) ||
                   !s.convene(actor,motion,rules,officer)) return false;
            } else if(kind=='P'){
                int camp=0;
                if(s.campCount()>1){
                    int actor;
                    std::string payload;
                    if(schema<46 || !std::getline(in,payload)) return false;
                    std::istringstream row(payload);
                    if(!(row>>actor) || actor<0 || actor>=s.size() || !(row>>std::ws).eof()) return false;
                    camp=s.campOf(actor);
                    if(actor!=s.nominateIssuer(camp)) return false;
                }
                if(schema<44 || s.council(camp).currency.adopted() || !s.currencyReady(camp) || s.nominateIssuer(camp)<0) return false;
                s.proposeCurrency(camp);
            } else if(kind=='H'){
                int i,j;
                if(schema<22 || !(in>>i>>j) || !s.askHousehold(i,j)) return false;
            } else if(kind=='S'){
                Storm::DeferredWitnesses deferred;
                if(!apply(in,s.waiting,s.size()) || !apply(in,s.fallback,s.size()) ||
                   (version>=6 && !apply(in,deferred,s.size()))) return false;
                s.step(deferred);
            } else if(kind=='C'){
                Storm::Choice action;
                int actor;
                if(!(in>>actor>>std::quoted(action.action)>>action.target>>std::quoted(text)) ||
                   !s.adult(actor)) return false;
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
