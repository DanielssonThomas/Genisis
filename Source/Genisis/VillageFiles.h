#pragma once
#include "Misc/CommandLine.h"
#include "Storm.h"
#include "Inventory/DisputeReview.h"
#include "Inventory/ProfessionReview.h"
#include "Civilization/HistoryReview.h"
#include "Civilization/CurrencyReview.h"
#include "Construction/MasonryReview.h"
#include "Households/BirthReview.h"
#include "Storage/Slots.h"
#include "Async/Async.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace Clearing {
class VillageFiles {
    static FString root(){
        if(FParse::Param(FCommandLine::Get(),TEXT("CampPartitionCheck"))){
            // A fresh namespace even on an accidental launch without the required flags.
            static const FString isolated=FPaths::ProjectSavedDir()/TEXT("Validation/CampPartition")/
                FGuid::NewGuid().ToString(EGuidFormats::Digits)/TEXT("Camp");
            return isolated;
        }
        if(FParse::Param(FCommandLine::Get(),TEXT("Lakeside")))
            return FPaths::ProjectSavedDir()/TEXT("Worlds/Lakeside/Camp");
        if(FParse::Param(FCommandLine::Get(),TEXT("UIReview")) || FParse::Param(FCommandLine::Get(),TEXT("DesktopCheck")))
            return FPaths::ProjectSavedDir()/TEXT("Worlds/UIReview/Camp");
        if(FParse::Param(FCommandLine::Get(),TEXT("WorldLibraryCheck")))
            return FPaths::ProjectSavedDir()/TEXT("Worlds/LibraryTest/Camp");
        int delay=0;
        if(FParse::Param(FCommandLine::Get(),TEXT("TickCheck")) && FParse::Value(FCommandLine::Get(),TEXT("CheckpointDelay="),delay) && delay>0)
            return FPaths::ProjectSavedDir()/TEXT("Worlds")/TEXT("OverlapTest");
        int RouteValue=0;
        return FPaths::Combine(FPaths::ProjectSavedDir(),TEXT("Worlds"),
            FParse::Param(FCommandLine::Get(),TEXT("StorageCheck"))?TEXT("StorageTest"):
            FParse::Param(FCommandLine::Get(),TEXT("RouteLocal")) || FParse::Value(FCommandLine::Get(),TEXT("Route="),RouteValue)?TEXT("Route"):
            FParse::Param(FCommandLine::Get(),TEXT("VillageCheck"))?TEXT("Regression"):TEXT("Camp"));
    }
    static bool write(FString path,const std::string& value){
        if(IFileManager::Get().FileExists(*path) && read(path)==value) return true;
        TArray<uint8> bytes;
        bytes.Append(reinterpret_cast<const uint8*>(value.data()),int32(value.size()));
        return Slots::replace(path,bytes);
    }
    static std::string read(FString path){
        FString result;
        FFileHelper::LoadFileToString(result,*path);
        return TCHAR_TO_UTF8(*result);
    }
    static FString folder(const Storm& s,const Person& p){
        // Old checkpoints use a seed folder until a validated import forks them.
        auto world=s.profileId.empty()?FString::Printf(TEXT("Seed-%u"),s.seed):
            FString(TEXT("World-"))+UTF8_TO_TCHAR(s.profileId.c_str());
        return root()/world/FString::Printf(TEXT("Settler-%03d"),p.id);
    }
    static std::string soul(const Person& p){
        std::ostringstream out;
        out<<std::setprecision(17)<<"# "<<p.fullName()<<"\n\n"
           <<"I value "<<(p.colour>0?"bright fabrics":"quiet rooms")
           <<", remember broken promises and prefer "<<(p.giving>.5?"sharing":"keeping a reserve")<<".\n\n"
           <<"[offline]\ngiving "<<p.giving<<"\nforgive "<<p.forgive<<"\ncolour "<<p.colour
           <<"\nsocial "<<p.social<<"\nconsent "<<p.consent<<"\n[/offline]\n";
        return out.str();
    }
    static FString applySoul(Person& p,const std::string& raw){
        auto start=raw.find("[offline]");
        auto stop=raw.find("[/offline]");
        if(start==std::string::npos || stop==std::string::npos || stop<=start+9 ||
           raw.find("[offline]",start+9)!=std::string::npos || raw.find("[/offline]",stop+10)!=std::string::npos)
            return TEXT("expected one offline section");
        std::istringstream input(raw.substr(start+9,stop-start-9));
        std::string key;
        std::bitset<5> seen;
        double values[5]{};
        const std::string keys[]={"giving","forgive","colour","social","consent"};
        while(input>>key){
            int index=0;
            while(index<5 && keys[index]!=key) ++index;
            if(index==5 || seen[index]) return TEXT("unknown or repeated SOUL key");
            double n;
            if(!(input>>n)||!std::isfinite(n)||n<(index==2?-1:0)||n>1||(index==4&&n!=0&&n!=1))
                return UTF8_TO_TCHAR(key.c_str());
            seen.set(index);
            values[index]=n;
        }
        if(!seen.all()) return TEXT("incomplete SOUL");
        // Keep only this resident's prose. The numeric section is for the rule policy.
        p.giving=values[0];p.forgive=values[1];p.colour=values[2];p.social=values[3];p.consent=values[4]!=0;
        return {};
    }
    static void traits(Record& r,Person& p){
        r(p.giving,p.forgive,p.colour,p.social,p.consent);
    }
    // A legacy SOUL can contain prose outside the prompt excerpt and numeric
    // section. Fork the entire UTF-8 file once, preserving its original copy.
    static bool migrateProfiles(Storm& candidate){
        if(!candidate.profileId.empty()) return true;
        std::vector<std::string> originals;
        for(auto& actor:candidate.people)
            originals.push_back(read(folder(candidate,actor)/TEXT("SOUL.md")));
        identify(candidate);
        for(auto& actor:candidate.people){
            auto& profile=originals[actor.id-1];
            if(!profile.empty() && !write(folder(candidate,actor)/TEXT("SOUL.md"),profile)) return false;
        }
        return true;
    }
public:
    static bool unpackCamp(Storm& s,const std::string& raw,std::vector<Person>& baseline){
        if(!raw.starts_with("CampFiles ")) return s.restore(raw);
        Record input(raw);
        std::string title,id;
        int version=0,count=0;
        input(title,version,id,count);
        if(!input.data || version!=1 || count<1 || count>Clearing::PublicPopulation || id.size()!=32 ||
           id.find_first_not_of("0123456789ABCDEFabcdef")!=std::string::npos) return false;
        baseline.resize(count);
        for(auto& p:baseline) traits(input,p);
        input.data>>std::ws;
        if(!input.data || !s.restore(raw.substr(size_t(input.data.tellg()))) || s.size()!=count) return false;
        s.profileId=id;
        return true;
    }
private:
    static FString exports(const Slots& slots,int index,const std::string& raw){
        return slots.path(index)/FString::Printf(TEXT("Exports-%08X-%d"),FCrc::MemCrc32(raw.data(),int(raw.size())),int(raw.size()));
    }
    static bool journal(Storm& s,const FString& directory){
        std::ostringstream roster;
        roster<<"Camp exports 1 / time "<<s.time<<" / residents "<<s.population()<<"\n";
        for(auto& p:s.people){
            auto resident=FString::Printf(TEXT("Settler-%03d"),p.id);
            auto path=directory/resident;
            roster<<TCHAR_TO_UTF8(*resident)<<" "<<p.fullName();
            if(p.deathCause) roster<<" / died at "<<p.diedAt<<" / "<<s.causeOfDeath(p.deathCause);
            roster<<"\n";
            Record state,skills,links,memory;
            state.data<<"identity "<<Storm::CurrentSchema<<' ';
            Storm::individual(state,p);
            skills.data<<"techniques 1 ";
            skills(p.skills,p.clues,p.trials,p.failures,p.teacher);
            skills(p.seams,p.metalTrials,p.metalworking);
            links.data<<"ties 1 ";
            for(int j=0;j<s.size();j++){
                auto& b=p.ties[j];
                links(s.people[j].id,b.trust,b.thanks,b.anger,b.evidence);
            }
            memory.data<<"recent 1 ";
            memory(p.status,p.goal,p.story,p.obligation);
            if(!write(path/TEXT("state.txt"),state.data.str()) ||
               !write(path/TEXT("knowledge.txt"),skills.data.str()) ||
               !write(path/TEXT("relationships.txt"),links.data.str()) ||
               !write(path/TEXT("memory.txt"),memory.data.str())) return false;
        }
        return write(directory/TEXT("roster.txt"),roster.str());
    }
public:
    static bool separateWorlds(){return FPaths::GetCleanFilename(root())==TEXT("Camp");}
    static FString worldPath(const FString& id){return root()/(TEXT("World-")+id);}
    static bool validId(const FString& id){
        FGuid guid;
        return id.Len()==32 && FGuid::ParseExact(id,EGuidFormats::Digits,guid);
    }
    static TArray<FString> worlds(){
        TArray<FString> folders,ids;
        auto& fs=IFileManager::Get();
        fs.FindFiles(folders,*(root()/TEXT("World-*")),false,true);
        for(auto& name:folders) if(validId(name.Mid(6))) ids.Add(name.Mid(6));
        for(bool automatic:{false,true}){
            Slots slots{root(),automatic};
            for(int i=0;i<slots.count();i++){
                if(!fs.FileExists(*(slots.path(i)/TEXT("world.camp")))) continue;
                std::string raw;
                if(!slots.unpack(i,raw)) continue;
                Record header(raw);
                std::string title,id;int version=0;
                header(title,version,id);
                if(title=="CampFiles" && validId(UTF8_TO_TCHAR(id.c_str()))) ids.AddUnique(UTF8_TO_TCHAR(id.c_str()));
            }
        }
        ids.Sort();
        return ids;
    }
    static bool eraseWorld(const FString& id){
        if(!validId(id) || !separateWorlds()) return false;
        auto& fs=IFileManager::Get();
        for(bool automatic:{false,true}){
            Slots slots{root(),automatic};
            for(int i=0;i<slots.count();i++){
                std::string raw;
                if(!slots.unpack(i,raw)) continue;
                Record header(raw);
                std::string title,key;int version=0;
                header(title,version,key);
                if(title!="CampFiles" || id!=UTF8_TO_TCHAR(key.c_str())) continue;
                if(slots.newest()==i) fs.Delete(*(FPaths::GetPath(slots.path(i))/TEXT("current")));
                if(!fs.DeleteDirectory(*slots.path(i),false,true)) return false;
            }
        }
        return !fs.DirectoryExists(*worldPath(id)) || fs.DeleteDirectory(*worldPath(id),false,true);
    }
    static void identify(Storm& s){
        if(s.profileId.empty()){
            auto id=FGuid::NewGuid().ToString(EGuidFormats::Digits);
            s.profileId=TCHAR_TO_UTF8(*id);
        }
    }
    // The test slot never shares a directory with the player's camp.
    static bool libraryCheck(){
        if(!FParse::Param(FCommandLine::Get(),TEXT("WorldLibraryCheck"))) return false;
        Storm a(731,false,4),b(731,false,4),restored;
        a.settle();b.settle();a.step();
        if(save(a)!=TEXT("Camp saved") || save(a,true)!=TEXT("Camp saved") || save(b)!=TEXT("Camp saved")) return false;
        FString x=UTF8_TO_TCHAR(a.profileId.c_str()),y=UTF8_TO_TCHAR(b.profileId.c_str());
        if(x==y || !worlds().Contains(x) || !worlds().Contains(y) ||
           load(restored,true,x)!=TEXT("Camp restored") || restored.snapshot()!=a.snapshot()) return false;
        if(!eraseWorld(x) || worlds().Contains(x) || eraseWorld(TEXT("../")) ||
           load(restored,false,y)!=TEXT("Camp restored") || restored.profileId!=b.profileId) return false;
        std::string source;
        if(!openSoul(b,0,source)) return false;
        auto custom=std::string(239,'a')+"\xc3\xa9\n"+source+"\nAfterword.\n";
        auto broken=custom;
        broken.replace(broken.find("consent "),9,"consent 2");
        if(saveSoul(b,0,source,broken).IsEmpty() || saveSoul(b,0,source,custom).Len() ||
           b.personalProfile[0]!=std::string(239,'a') || saveSoul(b,0,source,source).IsEmpty() ||
           !openSoul(b,0,source) || source!=custom || load(restored,false,y)!=TEXT("Camp restored") ||
           restored.personalProfile[0]!=b.personalProfile[0]) return false;
        return eraseWorld(y);
    }
    static bool charterCheckpoint(){
        auto probe=MakeUnique<Storm>(731,false,6);
        probe->settle();
        for(int tick=0;probe->talking() && tick<200;++tick) probe->step();
        for(auto& actor:probe->people){
            actor.social=actor.giving=actor.trust=1;
            actor.consent=true;
        }
        probe->civicDuty(0);
        for(int tick=0;tick<600 && (probe->time<60 || probe->talking());++tick) probe->step();
        probe->civicDuty(0);
        if(!probe->convene(0,Charter::Council,3) || !probe->convene(0,Charter::Appoint) ||
           !probe->convene(0,Charter::Work) || !probe->convene(0,Charter::Stock) ||
           !probe->convene(1,Charter::ContestWork) || save(*probe)!=TEXT("Camp saved")) return false;
        FString key=UTF8_TO_TCHAR(probe->profileId.c_str());
        auto resumed=MakeUnique<Storm>();
        bool ok=load(*resumed,false,key)==TEXT("Camp restored") && resumed->snapshot()==probe->snapshot() &&
            resumed->charter.unanimous && resumed->charter.pause &&
            !resumed->civicPower(0,Charter::Work) && resumed->civicPower(0,Charter::Stock);
        if(!eraseWorld(key) || !ok) return false;
        if(!resumed->convene(1,Charter::Resolve)) return false;
        resumed->profileId.clear();
        for(int i=0;i<resumed->size();++i){
            resumed->release(i);
            resumed->workPlan[i]=0;
            auto& actor=resumed->people[i];
            actor.task=Think;
            actor.social=actor.giving=actor.trust=1;
            actor.consent=true;
            actor.pos={};
            actor.hunger=actor.thirst=actor.tired=0;
        }
        resumed->nextParty=resumed->time;
        resumed->groupPlan={};
        auto& donor=resumed->people[3];
        donor.sticks=2;
        donor.packWood={};
        donor.packWood.add(Oak,2);
        resumed->people[1].poorHunts=2;
        if(!resumed->convene(1,Charter::GameReport) || !resumed->convene(0,Charter::HuntLimit,1) ||
           !resumed->limitActive(0) || !resumed->spareHare(1)) return false;
        auto dissent=MakeUnique<Storm>(*resumed);
        auto& hunter=dissent->people[4];
        hunter.hunger=.8;
        hunter.pos={25,0};
        hunter.lastHunt=-1;
        hunter.skills[Snaring]=true;
        hunter.sticks=hunter.fibre=1;
        dissent->controlled[4]=false;
        dissent->beasts={{hunter.pos,Storm::Hare}};
        dissent->beasts[0].activity="Resting";
        dissent->wildlifeStep();
        if(dissent->spareHare(4) || hunter.last.find("hungry")==std::string::npos ||
           dissent->beasts[0].keeper!=4 || hunter.fibre) return false;
        auto carer=MakeUnique<Storm>(*resumed);
        carer->people[5].collapse=4;
        carer->startCare(1,5);
        if(!carer->convene(0,Charter::SurveyVote,4) || carer->scheduled(1) ||
           carer->people[1].last.find("urgent care")==std::string::npos) return false;
        if(!resumed->pledgeMarker(3,0) || !resumed->approveSurvey(0,4) ||
           !resumed->trailSurvey.reserved || save(*resumed)!=TEXT("Camp saved")) return false;
        FString surveyKey=UTF8_TO_TCHAR(resumed->profileId.c_str());
        ok=load(*probe,false,surveyKey)==TEXT("Camp restored") && probe->snapshot()==resumed->snapshot();
        if(ok){
            for(int step=0;step<40 && !probe->trailSurvey.used;++step){
                resumed->step();
                probe->step();
            }
            ok=probe->trailSurvey.used==1 && resumed->snapshot()==probe->snapshot() && !probe->modelDecisions;
        }
        if(ok){
            probe->people[5].pos={20,0};
            auto distant=probe->people[5].ties[0].trust;
            probe->people[1].pos=probe->people[2].pos={};
            probe->people[2].ties[0].trust=0;
            ok=probe->convene(1,Charter::Recall,0,0) && probe->charter.dispute==Charter::Appoint &&
                !probe->civicPower(0,Charter::Work) && probe->people[2].ties[0].trust==0;
            for(auto& actor:probe->people) actor.trust=0;
            ok=ok && probe->convene(1,Charter::Resolve) && !probe->charter.seated(0) &&
                probe->people[2].ties[0].trust<0 && probe->people[5].ties[0].trust==distant &&
                !probe->groupPlan.civic && !probe->modelDecisions;
        }
        return eraseWorld(surveyKey) && ok;
    }
    static bool personalNameCheckpoint(){
        Storm rules;
        if(!Households::careOpening(rules) || !rules.household(0)) return false;
        int home=rules.household(0)->id;
        auto before=rules.people[0].fullName();
        NameOffer shared{"Alder","Alder"};
        if(!rules.proposeName(home,1,shared) || !rules.proposeName(home,3,shared)) return false;
        rules.changeName(0);
        if(save(rules)!=TEXT("Camp saved")) return false;
        Storm copy;
        if(load(copy)!=TEXT("Camp restored") || copy.snapshot()!=rules.snapshot() ||
           copy.previousName(1)!=before) return false;
        auto& owner=copy.people[0];
        owner.female=!owner.female;
        owner.assignVoice(owner.voiceId);
        owner.style^=1;
        copy.changeName(0);
        if(save(copy)!=TEXT("Camp saved") || load(rules)!=TEXT("Camp restored") ||
           rules.snapshot()!=copy.snapshot() || rules.previousName(1)!=before) return false;
        UE_LOG(LogTemp,Display,TEXT("Personal names gate: PASS given name and sex edits / two disk reloads"));
        return true;
    }
    static bool namesCheckpoint(){
        Storm rules;
        if(!Households::careOpening(rules) || !rules.household(0)) return false;
        int home=rules.household(0)->id;
        auto before=rules.people[0].fullName();
        constexpr int childId=RosterReadLimit+1;
        if(!rules.startChildName(home,childId,1,3) ||
           !rules.proposeName(home,1,{"Ari","Sky"},childId) ||
           !rules.proposeName(home,3,{"Kit","Oak"},childId) ||
           save(rules)!=TEXT("Camp saved")) return false;
        Storm copy;
        if(load(copy)!=TEXT("Camp restored") || copy.snapshot()!=rules.snapshot()) return false;
        for(int tick=0;tick<8;++tick) copy.step();
        const auto& talk=copy.nameTalk(home);
        if(talk.turns<2 || talk.turns>4 || copy.modelDecisions ||
           copy.nameTalk(home,childId).label()!="Pending" ||
           !copy.proposeName(home,1,{"Kit","Oak"},childId) || save(copy)!=TEXT("Camp saved")) return false;
        if(load(rules)!=TEXT("Camp restored") || rules.snapshot()!=copy.snapshot() ||
           rules.nameTalk(home,childId).label()!="Kit Oak" || rules.size()!=4 ||
           (rules.people[0].fullName()!=before && rules.previousName(1)!=before)) return false;
        UE_LOG(LogTemp,Display,TEXT("Names gate: PASS offline household #%d / %d turns / pending and agreed child record / two disk reloads"),home,talk.turns);
        return true;
    }
    static bool careCheckpoint(){
        Storm rules;
        if(!Households::careOpening(rules)) return false;
        rules.injureParticipant(0);
        rules.step();
        if(rules.people[0].careSeconds!=1 || save(rules)!=TEXT("Camp saved")) return false;
        Storm copy;
        if(load(copy)!=TEXT("Camp restored") || copy.snapshot()!=rules.snapshot()) return false;
        for(int tick=0;tick<13;++tick){
            copy.step();
            rules.step();
            if(copy.snapshot()!=rules.snapshot()) return false;
        }
        if(copy.people[0].collapse || copy.people[0].injury!=8) return false;
        UE_LOG(LogTemp,Display,TEXT("Care gate: PASS offline household / disk reload after one second / recovered with injury 8"));
        return true;
    }
    template<class Home> static bool householdCheckpoint(){
        constexpr int a=Home::host,b=Home::guest;
        auto rules=Home::opening();
        if constexpr(Home::schema==Storm::CurrentSchema){
            for(int tick=0;tick<Home::formationSteps;++tick) rules.step();
        }else for(int tick=0;tick<2700 && rules.time<Home::formed;tick++) rules.step();
        auto* home=rules.household(a);
        auto failed=[](const TCHAR* check,int time){
            UE_LOG(LogTemp,Error,TEXT("Household gate: FAIL offline seed %d time %d / %s"),Home::seed,time,check);
            return false;
        };
        if(rules.time!=Home::formed) return failed(TEXT("formation time"),rules.time);
        if(!home) return failed(TEXT("formation missing"),rules.time);
        if(home!=rules.household(b)) return failed(TEXT("formation partner"),rules.time);
        const int homeId=home->id;
        if constexpr(Home::schema==Storm::CurrentSchema){
            if(homeId!=Home::agreement || home->care!=Home::gift || rules.population()!=8 || rules.modelDecisions)
                return failed(TEXT("offline care history"),rules.time);
        }
        if constexpr(Home::schema==Storm::CurrentSchema){
            for(int tick=0;tick<Home::deliverySteps;++tick) rules.step();
        }else for(int tick=0;tick<300 && rules.time<Home::delivered;tick++) rules.step();
        if(rules.time!=Home::delivered) return failed(TEXT("delivery time"),rules.time);
        home=rules.household(a);
        if(!home) return failed(TEXT("delivery household missing"),rules.time);
        if(home->id!=homeId || home!=rules.household(b)) return failed(TEXT("delivery partner"),rules.time);
        if(home->deliveriesMade!=1) return failed(TEXT("delivery count"),rules.time);
        auto* gift=rules.fact(home->care);
        if(!gift) return failed(TEXT("care fact missing"),rules.time);
        if(!Storm::sharedCare(*gift,a,b)) return failed(TEXT("shared care"),rules.time);
        if(save(rules)!=TEXT("Camp saved")) return failed(TEXT("disk save"),rules.time);
        Storm copy;
        if(load(copy)!=TEXT("Camp restored")) return failed(TEXT("disk restore"),copy.time);
        if(copy.snapshot()!=rules.snapshot()) return failed(TEXT("restore snapshot"),copy.time);
        // A normal load adopts the current rules. Only a historical check
        // continues its recorded rule set after verifying the disk image.
        if(copy.historicalDoors) return failed(TEXT("playback leaked into save"),copy.time);
        if constexpr(Home::schema<Storm::CurrentSchema) copy.replayInventory(Home::schema);
        auto* restored=copy.household(a);
        if(!restored) return failed(TEXT("restored household missing"),copy.time);
        if(restored!=copy.household(b)) return failed(TEXT("restored partner"),copy.time);
        if(restored->id!=home->id) return failed(TEXT("restored household id"),copy.time);
        if(restored->care!=gift->id) return failed(TEXT("restored care id"),copy.time);
        int giftId=gift->id;
        if constexpr(Home::schema==Storm::CurrentSchema){
            if(copy.place(a)==copy.place(b) || copy.place(a)<0 || copy.place(b)<0)
                return failed(TEXT("separate places"),copy.time);
        }
        constexpr int residenceSteps=[](){
            if constexpr(Home::schema==Storm::CurrentSchema) return Home::residenceSteps;
            return 1200;
        }();
        for(int tick=0;tick<residenceSteps;++tick){
            if constexpr(Home::schema!=Storm::CurrentSchema){
                if(copy.time>=Home::shared) break;
            }else if(tick==residenceSteps-1 &&
                     (copy.place(a)!=Home::previousHost || copy.place(b)!=Home::previousGuest))
                return failed(TEXT("previous separate beds"),copy.time);
            copy.step();
            rules.step();
        }
        restored=copy.household(a);
        if(!restored) return failed(TEXT("continued household missing"),copy.time);
        if(restored->id!=homeId || restored!=copy.household(b) || restored->care!=giftId)
            return failed(TEXT("continued household identity"),copy.time);
        if(restored->deliveriesMade!=1) return failed(TEXT("continued delivery count"),copy.time);
        if(copy.snapshot()!=rules.snapshot()) return failed(TEXT("continued snapshot"),copy.time);
        if(copy.time!=Home::shared) return failed(TEXT("residence time"),copy.time);
        if(copy.place(a)!=a) return failed(TEXT("first residence"),copy.time);
        if(copy.place(b)!=a) return failed(TEXT("second residence"),copy.time);
        UE_LOG(LogTemp,Display,TEXT("Household gate: PASS offline seed %d time %d / %s and %s / household #%d / gift #%d / disk reload / one delivery / shared roof"),
               Home::seed,copy.time,UTF8_TO_TCHAR(copy.people[a].name.c_str()),UTF8_TO_TCHAR(copy.people[b].name.c_str()),
               restored->id,giftId);
        return true;
    }
    static bool supplyCheckpoint(){
        Storm rules(731,false,1,Marsh);
        auto& farmer=rules.people[0];
        farmer.pos=farmer.site;
        farmer.work=180;
        farmer.wood=6;
        farmer.house=Hut;
        farmer.skills.set(Bucket);
        farmer.skills.set(Barrel);
        farmer.barrel=true;
        farmer.skills.set(Farming);
        farmer.known.set();
        rules.turns=0;
        for(int tick=0;tick<1600;++tick) rules.step();
        if(save(rules)!=TEXT("Camp saved")) return false;
        Storm copy;
        if(load(copy)!=TEXT("Camp restored") || copy.snapshot()!=rules.snapshot()) return false;
        for(int tick=1600;tick<2880;++tick){
            copy.step();
            rules.step();
        }
        auto& supply=copy.people[0].supplies;
        if(copy.snapshot()!=rules.snapshot() || supply.surplusDays<2) return false;
        UE_LOG(LogTemp,Display,TEXT("Supply gate: PASS offline seed 731 / disk reload at 1600 / %d surplus days / %d supply seconds"),
               supply.surplusDays,supply.work);
        return true;
    }
    static bool disputeCheckpoint(){
        Storm world,copy;
        if(!missedCut(world) || save(world)!=TEXT("Camp saved") ||
           load(copy)!=TEXT("Camp restored") || copy.snapshot()!=world.snapshot() ||
           !copy.openCut(0,1) || copy.canTrade(0,1,"barter-timber") ||
           !copy.commit(1,{"repay-stick",1},copy.options(1)) ||
           save(copy)!=TEXT("Camp saved") || load(world)!=TEXT("Camp restored") ||
           world.snapshot()!=copy.snapshot() || world.repayCut(1,0) ||
           world.people[0].sticks!=1 || world.people[1].sticks!=1) return false;
        UE_LOG(LogTemp,Display,TEXT("Dispute gate: PASS seed 97 / unpaid and repaid disk reload / one transfer"));
        return true;
    }
    static bool masonryCheckpoint(){
        Storm world,copy;
        if(!Construction::masonryOpening(world) || !Construction::masonryFitting(world) ||
           save(world)!=TEXT("Camp saved") || load(copy)!=TEXT("Camp restored") ||
           world.snapshot()!=copy.snapshot() || !Construction::masonryComplete(copy) ||
           save(copy)!=TEXT("Camp saved") || load(world)!=TEXT("Camp restored") ||
           world.snapshot()!=copy.snapshot()) return false;
        UE_LOG(LogTemp,Display,TEXT("Masonry gate: PASS seed 166 / half-fitted and installed reload / 2 stone + 1 stick"));
        return true;
    }
    static bool bronzeCheckpoint(){
        Storm world,copy;
        if(!beforeBronze(world) || save(world)!=TEXT("Camp saved") ||
           load(copy)!=TEXT("Camp restored") || copy.snapshot()!=world.snapshot()) return false;
        int worker=afterBronze(copy);
        if(worker<0 || copy.modelDecisions || save(copy)!=TEXT("Camp saved") ||
           load(world)!=TEXT("Camp restored") || world.snapshot()!=copy.snapshot()) return false;
        UE_LOG(LogTemp,Display,TEXT("Bronze gate: PASS seed 97 / mid-smelt and tool reload / %d fresh batches / worker #%d / %d bronze cuts"),
            world.freshBatches,worker+1,world.people[worker].bronzeCourses);
        return true;
    }
    static bool currencyCheckpoint(){
        Storm world,loaded;
        if(!currencyRefusal(world) || save(world)!=TEXT("Camp saved") ||
           load(loaded)!=TEXT("Camp restored") || loaded.snapshot()!=world.snapshot()) return false;
        if(!currencyAgreement(loaded) || !currencyAgreement(world) || loaded.snapshot()!=world.snapshot() ||
           save(world)!=TEXT("Camp saved") || load(loaded)!=TEXT("Camp restored") ||
           loaded.snapshot()!=world.snapshot()) return false;
        if(!paymentMarket(world)) return false;
        int issuer=world.currency.issuer-1;
        int seller=issuer==0?1:0;
        int outsider=(issuer+1)%world.size();
        if(!world.settleUnit(world.unitRequest(Storm::DepositUnit,issuer,issuer)) ||
           !world.settleUnit(world.unitRequest(Storm::OfferUnit,issuer,outsider)) ||
           world.balance(issuer)!=1 || world.currency.declines!=1) return false;
        auto sale=world.unitRequest(Storm::OfferUnit,issuer,seller);
        if(!world.settleUnit(sale) || save(world)!=TEXT("Camp saved") || load(loaded)!=TEXT("Camp restored") ||
           loaded.snapshot()!=world.snapshot() || loaded.settleUnit(sale) || loaded.balance(seller)!=1 ||
           loaded.balance(issuer) || loaded.currency.sales!=1 || loaded.modelDecisions) return false;
        UE_LOG(LogTemp,Display,TEXT("Payment gate: PASS / 1 bronze deposited / 1 refusal / paid #%d once / agreement #%d / disk restored"),
            seller+1,loaded.receipts.back().agreement);
        UE_LOG(LogTemp,Display,TEXT("Currency gate: PASS seed 97 / rejected, bartered, adopted, restored / %s / issuer #%d"),
            UTF8_TO_TCHAR(loaded.currency.name.c_str()),loaded.currency.issuer);
        return true;
    }
    static bool historyCheckpoint(){
        Storm world,loaded;
        if(!historyLoss(world) || save(world)!=TEXT("Camp saved") ||
           load(loaded)!=TEXT("Camp restored") || loaded.snapshot()!=world.snapshot()) return false;
        if(!historyRecovery(loaded) || !historyRecovery(world) || loaded.snapshot()!=world.snapshot()) return false;
        const FString path=root()/TEXT("Bronze97.txt");
        Storm recorded;
        if(!write(path,world.snapshot()) || !recorded.restore(read(path)) ||
           recorded.snapshot()!=world.snapshot() || recorded.history.discoveries.empty()) return false;
        UE_LOG(LogTemp,Display,TEXT("History gate: PASS seed 97 / controlled intake / Bronze %d / supply loss %d / recovery %d / %s"),
            world.history.bronzeAt,world.history.setbacks.front().lostAt,world.time,*path);
        return true;
    }
    static bool allowanceCheckpoint(){
        Storm world(731,false,9,Forest,false,Storm::CampTerrain);
        world.settle(3);
        world.allowance.limit=3;
        if(!world.accountRequest(3,true) || !world.accountRequest(7,true) || save(world)!=TEXT("Camp saved")) return false;
        Storm copy;
        if(load(copy)!=TEXT("Camp restored") || copy.snapshot()!=world.snapshot() ||
           copy.allowance.spent(copy.time)!=2 || copy.allowance.last!=7 ||
           !copy.accountRequest(0,true) || copy.accountRequest(1,true) || !copy.accountRequest(1,false) ||
           save(copy)!=TEXT("Camp saved") || load(world)!=TEXT("Camp restored") ||
           world.snapshot()!=copy.snapshot() || !world.allowance.exhausted(world.time)) return false;
        UE_LOG(LogTemp,Display,TEXT("Daily storage PASS camps=3 remaining=1 then 0 / disk reloads=2"));
        return true;
    }
    static bool professionCheckpoint(){
        auto world=professionClearing();
        for(int tick=0;tick<6;++tick) world.step();
        if(world.people[1].job.type!=Storm::MakeAxe || save(world)!=TEXT("Camp saved")) return false;
        Storm copy;
        if(load(copy)!=TEXT("Camp restored") || copy.snapshot()!=world.snapshot()) return false;
        for(int tick=6;tick<recipes[StoneAxe].seconds;++tick) copy.step();
        if(!copy.people[0].tool || copy.people[0].skills[StoneAxe] || copy.people[1].provisions!=1 ||
           save(copy)!=TEXT("Camp saved") || load(world)!=TEXT("Camp restored") ||
           world.snapshot()!=copy.snapshot()) return false;
        UE_LOG(LogTemp,Display,TEXT("Profession gate: PASS seed 97 / axe order and delivery reloaded"));
        return true;
    }
    static bool barterCheckpoint(){
        auto world=Clearing::barterClearing();
        if(!world.commit(0,{"hire-wood",2},world.options(0)) ||
           !world.commit(1,{"accept",1},world.options(1)) ||
           save(world)!=TEXT("Camp saved")) return false;
        Storm copy;
        if(load(copy)!=TEXT("Camp restored") || copy.snapshot()!=world.snapshot()) return false;
        copy.controlled[0]=copy.controlled[1]=true;
        copy.step();
        if(copy.people[0].sticks!=1 || copy.people[0].packWood.count[Clearing::Oak]!=1 ||
           copy.people[1].provisions!=1 || copy.collectStock(2,1) || copy.trees[0].stock!=5 ||
           save(copy)!=TEXT("Camp saved") || load(world)!=TEXT("Camp restored") ||
           world.snapshot()!=copy.snapshot()) return false;
        world.controlled[0]=world.controlled[1]=true;
        world.step();
        if(world.people[0].sticks!=1 || world.people[1].provisions!=1 || world.trees[0].stock!=5) return false;
        UE_LOG(LogTemp,Display,TEXT("Barter gate: PASS seed 97 / accepted job and delivery reloaded / one serving for one oak stick"));
        return true;
    }
    static bool packCheckpoint(){
        Storm world(731,false,3,Forest);
        for(int i=0;i<world.size();++i){
            auto& p=world.people[i];
            p.pos={};
            p.consent=true;
            world.controlled[i]=true;
            world.observe(p);
        }
        world.people[0].gatherFood(world.time);
        if(!world.commit(0,{"offer-food",2},world.options(0)) ||
           world.people[0].provisions || world.people[0].offer.claimant!=2 ||
           save(world)!=TEXT("Camp saved")) return false;
        Storm copy;
        if(load(copy)!=TEXT("Camp restored") || copy.snapshot()!=world.snapshot()) return false;
        auto held=copy.snapshot();
        if(copy.collectStock(3,1) || copy.snapshot()!=held ||
           !copy.commit(1,{"accept",1},copy.options(1)) || copy.collectStock(2,1) ||
           save(copy)!=TEXT("Camp saved") || load(world)!=TEXT("Camp restored") ||
           world.snapshot()!=copy.snapshot()) return false;
        int owner=world.ownedStock(1,Storm::Good::Food),recipient=world.ownedStock(2,Storm::Good::Food);
        if(owner || recipient!=1 || world.people[1].foodExpiry!=world.people[0].foodExpiry) return false;
        world.people[1].eatStored(world.time);
        if(world.ownedStock(2,Storm::Good::Food)) return false;
        UE_LOG(LogTemp,Display,TEXT("Inventory gate: PASS rules seed 731 food owner #1 %d recipient #2 %d / #3 refused / consumed 1 / two disk reloads"),owner,recipient);
        return true;
    }
    static bool expansionCheckpoint(){
        Storm world;
        if(!Households::careOpening(world)) return false;
        world.controlled.fill(true);
        world.people[3].pos={29,15};
        const auto menu=world.options(0);
        if(menu.find("extend")==std::string::npos) return false;
        world.people[2].consent=false;
        const auto declined=world.snapshot();
        if(world.commit(0,{"extend"},menu) || world.commit(0,{"extend"},world.options(0)) ||
           world.snapshot()!=declined) return false;
        world.people[2].consent=true;
        if(!world.commit(0,{"extend"},world.options(0))) return false;
        world.controlled.fill(false);
        const auto& bay=world.people[0].project.extension;
        for(int tick=0;tick<1300 && !bay.work;++tick) world.step();
        if(!bay.work || bay.work>=180 || world.place(1)!=0 || world.spareBed(0) ||
           save(world)!=TEXT("Camp saved")) return false;
        Storm resumed;
        if(load(resumed)!=TEXT("Camp restored") || resumed.snapshot()!=world.snapshot()) return false;
        for(int tick=0;tick<1300 && bay.work<180;++tick){
            world.step();
            resumed.step();
        }
        if(bay.work!=180 || bay.wood!=6 || world.shelter(0).capacity!=3 ||
           world.place(1)!=0 || resumed.modelDecisions || resumed.snapshot()!=world.snapshot()) return false;
        UE_LOG(LogTemp,Display,TEXT("Expansion gate: PASS seed 166 / refusal / disk resume / six logs / three beds"));
        return true;
    }
    static bool restorationCheckpoint(){
        Storm world;
        if(!Construction::fullHousehold(world)) return false;
        auto& owner=world.people[0];
        auto& a=owner.project;
        auto& bay=a.extension;
        bay.work=180;
        bay.wood=6;
        owner.task=Think;
        world.controlled.fill(true);
        world.people[2].pos=owner.pos;
        if(!world.executeOffer(0,2,"invite")) return false;
        world.controlled.fill(false);
        world.people[2].task=Sleep;
        world.people[2].pos=a.entry(a.bay(owner.site));
        bay.supports.condition=.2;
        const int bill=a.plan().patch;
        const int kit=a.fitted;
        owner.sticks=2*bill;
        owner.packWood.add(Oak,owner.sticks);
        if(world.place(2)>=0 || world.place(0)!=0) return false;
        for(int tick=0;tick<120 && !bay.shored;++tick) world.step();
        if(!bay.shored || world.place(2)>=0 || world.covered(2) || world.people[2].task==Sleep ||
           owner.sticks!=bill || a.fitted!=kit+bill || save(world)!=TEXT("Camp saved")) return false;
        Storm loaded;
        if(load(loaded)!=TEXT("Camp restored") || loaded.snapshot()!=world.snapshot()) return false;
        for(int tick=0;tick<120 && loaded.place(2)<0;++tick) loaded.step();
        auto& worker=loaded.people[0];
        if(worker.sticks || worker.project.fitted!=kit+2*bill || worker.patching() ||
           loaded.place(2)!=0 || loaded.shelter(0).capacity!=3) return false;
        UE_LOG(LogTemp,Display,TEXT("Restoration gate: PASS offline seed 166 / bay evacuated / temporary cover / disk reload / %d sticks / three beds"),2*bill);
        return true;
    }
    static bool fireCheckpoint(){
        Storm world;
        if(!Construction::fullHousehold(world)) return false;
        world.controlled.fill(true);
        world.start=world.time+180;
        world.beasts.clear();
        for(auto& q:world.people) q.task=Think;
        auto& host=world.people[0];
        host.pos=host.site;
        host.project.extension.work=180;
        host.project.extension.wood=6;
        host.project.walls.condition=.55;
        host.project.walls.moisture=0;
        host.furniture[Hearth]=host.furniture[Rack]=true;
        host.rack.sticks=1;
        host.rack.packWood.add(Oak,1);
        host.skills.set(Meal);
        host.sticks=host.provisions=1;
        host.foodExpiry=world.time+120;
        host.packWood.add(Oak,1);
        if(!world.startMeal(host)) return false;
        world.step();
        if(!host.project.fire.active() || host.rack.sticks || save(world)!=TEXT("Camp saved")) return false;
        Storm loaded;
        if(load(loaded)!=TEXT("Camp restored") || loaded.snapshot()!=world.snapshot()) return false;
        loaded.controlled=world.controlled;
        for(int tick=0;tick<35;++tick){
            world.step();
            loaded.step();
        }
        if(world.snapshot()!=loaded.snapshot() || host.project.fire.active() ||
           host.project.extension.walls.condition>=Construction::Project::evacuation ||
           host.pos.distance(host.site)<Storm::houseRadius+.2) return false;
        UE_LOG(LogTemp,Display,TEXT("Fire gate: PASS seed 166 / paid meal / active disk reload / escape / sleeping bay damaged"));
        return true;
    }
    static bool entranceCheckpoint(){
        Storm world(97,false,2);
        world.settle();
        world.turns=0;
        world.beasts.clear();
        auto& p=world.people[0];
        p.task=Think;
        p.thirst=p.hunger=p.wet=p.tired=p.cold=0;
        p.skills.set(Branches);
        p.skills.set(Rope);
        p.skills.set(Timber);
        p.site={8,8};
        p.project.design=Construction::Lodge;
        p.pos=p.project.entry(p.site);
        p.sticks=world.kit[Hut].wood;
        p.packWood.add(Oak,p.sticks);
        p.fibre=world.kit[Hut].fibre;
        if(!world.stageKit(p)) return false;
        p.work=180;p.wood=6;p.house=Hut;
        p.sticks=2;
        p.packWood.add(Willow,2);
        p.fibre=1;
        world.rebuild();
        auto& peer=world.people[1];
        p.consent=peer.consent=true;
        world.promise(0,1,Gift);
        world.agreements.back().outcome=1;
        world.agreements.back().finished=world.time;
        world.controlled.fill(true);
        if(!world.formHousehold(0,1)) return false;
        world.controlled.fill(false);
        auto open=[](const Person& builder){
            return !builder.furniture[PivotDoor] && !builder.furniture[WovenFlap] &&
                builder.job.type<0 && builder.sticks==2 && builder.packWood.count[Willow]==2 &&
                builder.fibre==1 && builder.jobWood.valid(0) && builder.project.fitted==3 &&
                builder.project.cord==2 && !builder.project.fittings.count[Willow];
        };
        auto proposal=world.options(0);
        peer.consent=false;
        if(world.commit(0,{"make-door",PivotDoor},proposal) || !open(p)) return false;
        peer.consent=true;
        if(!world.commit(0,{"make-door",PivotDoor},world.options(0))) return false;
        for(int tick=0;tick<19;++tick) world.advanceJob(0);
        if(p.job.type!=100+PivotDoor || p.job.remaining!=1 || p.jobWood.count[Willow]!=2 ||
           p.sticks || p.fibre || p.packWood.count[Willow] || p.project.fitted!=3 ||
           p.project.cord!=2 || save(world)!=TEXT("Camp saved")) return false;

        // A co-resident may revoke consent on disk after the last checkpoint.
        Storm restored;
        auto file=folder(world,peer)/TEXT("SOUL.md");
        auto original=read(file);
        auto declined=peer;
        declined.consent=false;
        if(original!=soul(peer) || !write(file,soul(declined))) return false;
        auto result=load(restored);
        if(!write(file,original) || result!=TEXT("Camp restored") || !restored.household(0) ||
           restored.people[1].consent || restored.people[0].job.remaining!=1) return false;
        restored.advanceJob(0);
        if(!open(restored.people[0])) return false;
        restored.cancelJob(0);
        if(!open(restored.people[0])) return false;

        if(load(restored)!=TEXT("Camp restored") || restored.snapshot()!=world.snapshot()) return false;
        world.advanceJob(0);
        restored.advanceJob(0);
        auto& owner=restored.people[0];
        if(restored.snapshot()!=world.snapshot() || !owner.furniture[PivotDoor] || owner.furniture[WovenFlap] ||
           owner.job.type>=0 || owner.sticks || owner.fibre || !owner.jobWood.valid(0) ||
           owner.project.fitted!=5 || owner.project.fittings.count[Willow]!=2 || owner.project.cord!=3 ||
           save(restored)!=TEXT("Camp saved") || load(restored)!=TEXT("Camp restored") ||
           restored.snapshot()!=world.snapshot()) return false;
        // Continue through the fitted entrance. A disk save halfway through
        // opening must preserve the operator and the remaining travel time.
        world.controlled.fill(true);
        p.task=Think;
        p.tired=.65;
        if(!world.commit(0,{"sleep",1},world.options(0))) return false;
        world.step();
        world.step();
        const auto half=world.doorway(0);
        if(half.actor!=0 || half.phase!=Storm::Doorway::Opening || half.level!=1 ||
           world.insideDoor(0) || save(world)!=TEXT("Camp saved") ||
           load(restored)!=TEXT("Camp restored") || restored.snapshot()!=world.snapshot()) return false;
        restored.controlled=world.controlled;
        for(int tick=1;tick<Storm::Doorway::total;++tick){
            world.step();
            restored.step();
            if(restored.snapshot()!=world.snapshot()) return false;
        }
        if(!restored.insideDoor(0) || restored.doorway(0).phase!=Storm::Doorway::Idle ||
           restored.people[0].tired>=.65 || restored.modelDecisions) return false;
        UE_LOG(LogTemp,Display,TEXT("Entrance gate: PASS seed 97 / 19 of 20 seconds on disk / withdrawal refunded 2 willow and 1 fibre / 1 door reloaded with 5 boards and 3 ties / mid-opening disk resume"));
        return true;
    }
    static bool sanitationCheckpoint(){
        Storm world(731,false,1);
        auto& p=world.people[0];
        p.work=180;
        p.wood=6;
        p.house=Hut;
        p.task=Think;
        p.pos=p.site;
        p.skills.set(Masonry);
        p.skills.set(Timber);
        auto& bill=world.kit[Privy];
        p.sticks=bill.wood;
        p.packWood.add(Oak,p.sticks);
        p.stone=bill.stone;
        p.fibre=1;
        if(!world.upgrade(0,Privy)) return false;
        int ticks=p.job.remaining;
        for(int tick=0;tick<ticks;++tick) world.advanceJob(0);
        if(!p.furniture[Privy] || save(world)!=TEXT("Camp saved")) return false;
        Storm restored;
        if(load(restored)!=TEXT("Camp restored") || restored.snapshot()!=world.snapshot()) return false;
        restored.time=719;
        restored.turns=0;
        restored.people[0].intake.eat(Inventory::FoodGroup::Roots);
        restored.step();
        if(restored.people[0].fibre || restored.usePrivy(0)) return false;
        UE_LOG(LogTemp,Display,TEXT("Sanitation gate: PASS seed 731 / paid privy / disk reload / daily use exhausted cover"));
        return true;
    }
    static bool kitchenCheckpoint(){
        using Inventory::FoodGroup;
        Storm kitchen(731,false,1,Forest);
        auto& p=kitchen.people[0];
        p.work=180;
        p.wood=6;
        p.house=Hut;
        p.pos=p.site;
        p.task=Think;
        p.hunger=.7;
        p.thirst=p.tired=.1;
        p.skills.set(Meal);
        p.furniture.set(Hearth);
        p.metalworking=true;
        p.bronze=10;
        ++p.smelts;
        ++kitchen.freshBatches;
        kitchen.history.batches.push_back({kitchen.time,0});
        kitchen.deposits[0].units-=9;
        --kitchen.deposits[1].units;
        p.sticks=1;
        p.packWood.add(Oak,1);
        p.receiveStock(Inventory::serving(FoodGroup::Roots,110,1,PlantSpecies::Turnip,0));
        p.receiveStock(Inventory::serving(FoodGroup::Pulses,180,1,PlantSpecies::Pea,0));
        if(!kitchen.pursue(0) || !p.simmering || kitchen.modelDecisions) return false;
        kitchen.advanceJob(0);
        if(save(kitchen)!=TEXT("Camp saved")) return false;
        Storm resumed;
        if(load(resumed)!=TEXT("Camp restored") || resumed.snapshot()!=kitchen.snapshot()) return false;
        p.furniture.reset(Hearth);
        kitchen.advanceJob(0);
        if(p.simmering || p.provisions!=2 || p.bronze!=10 || p.sticks!=1) return false;
        for(int tick=0;tick<8;++tick) resumed.advanceJob(0);
        auto& cook=resumed.people[0];
        if(!cook.bronzePot || cook.bronze!=9 || cook.sticks || cook.provisions!=1 ||
           cook.lots.front().group!=FoodGroup::Stew || cook.lots.front().expiry!=110 ||
           cook.intake.kcal!=136 || cook.intake.protein()!=7.5 || cook.intake.varied() ||
           save(resumed)!=TEXT("Camp saved")) return false;
        Storm stored;
        if(load(stored)!=TEXT("Camp restored") || stored.snapshot()!=resumed.snapshot()) return false;
        auto& diner=stored.people[0];
        diner.eatStored(stored.time);
        if(diner.supplies.eaten!=2 || diner.intake.kcal!=272 || diner.intake.protein()!=15 ||
           diner.provisions || !diner.bronzePot || !diner.intake.varied()) return false;
        UE_LOG(LogTemp,Display,TEXT("Kitchen gate: PASS seed 731 / hearth removed / offline stew / disk reload / 272 kcal 15 g protein / one bronze pot"));
        return true;
    }
    static bool furnishingCheckpoint(){
        Storm world(731,false,1,Forest);
        auto& p=world.people[0];
        p.work=180;p.wood=6;p.house=Hut;
        p.pos=p.site;
        p.hunger=p.thirst=.2;
        p.tired=.8;
        p.task=Sleep;
        Storm plain=world;
        p.furniture[Roll]=true;
        plain.step();
        world.step();
        if(!(p.tired<plain.people[0].tired && plain.people[0].tired<.8)) return false;
        p.task=Think;
        p.skills.set(Meal);
        p.furniture[Hearth]=true;
        p.sticks=p.provisions=2;
        if(!world.startMeal(p)) return false;
        p.furniture[Hearth]=false;
        double hunger=p.hunger;
        world.advanceJob(0);
        if(p.job.type>=0 || p.hunger!=hunger || world.canCook(p)) return false;
        p.furniture[Rack]=true;
        if(!world.moveStock(0,Storm::Good::Stick,true) || p.sticks || save(world)!=TEXT("Camp saved")) return false;
        Storm loaded;
        if(load(loaded)!=TEXT("Camp restored") || loaded.snapshot()!=world.snapshot() ||
           !loaded.moveStock(0,Storm::Good::Stick,false) || loaded.moveStock(0,Storm::Good::Stick,false) ||
           loaded.people[0].sticks!=1) return false;
        UE_LOG(LogTemp,Display,TEXT("Furnishing gate: PASS seed 731 fatigue %.5f plain %.5f roll / interrupted meal / one rack withdrawal after disk reload"),
               plain.people[0].tired,p.tired);
        return true;
    }
    static bool mortalityCheckpoint(){
        Storm world;
        if(!Households::careOpening(world)) return false;
        world.controlled.fill(true);
        world.people[2].consent=false;
        world.people[0].thirst=1.2;
        for(int tick=0;tick<36;++tick) world.step();
        if(world.people[0].rescue!=1 || save(world)!=TEXT("Camp saved")) return false;
        Storm copy;
        if(load(copy)!=TEXT("Camp restored") || copy.snapshot()!=world.snapshot()) return false;
        copy.controlled.fill(true);
        copy.step();
        world.step();
        if(copy.member(0) || !copy.grieving(2) || copy.people[2].mourns!=1 ||
           copy.modelDecisions || copy.snapshot()!=world.snapshot() || save(copy)!=TEXT("Camp saved") ||
           load(world)!=TEXT("Camp restored") || world.snapshot()!=copy.snapshot()) return false;
        if(!Households::careOpening(world)) return false;
        world.controlled.fill(true);
        auto& patient=world.people[0];
        patient.hunger=1.2;
        patient.sticks=3;
        patient.fibre=2;
        world.people[2].consent=false;
        for(int tick=0;tick<36;++tick) world.step();
        world.people[2].consent=true;
        if(patient.rescue!=1 || patient.canStoreFood() || save(world)!=TEXT("Camp saved") ||
           load(copy)!=TEXT("Camp restored") || copy.snapshot()!=world.snapshot()) return false;
        copy.controlled.fill(true);
        if(!copy.mayOfferCare(2,0)) return false;
        copy.startCare(2,0);
        copy.step();
        if(!copy.member(0) || copy.people[0].hunger || copy.people[0].supplies.eaten!=1 ||
           copy.people[2].provisions || copy.modelDecisions) return false;
        UE_LOG(LogTemp,Display,TEXT("Mortality gate: PASS final-second meal with a full pack after disk reload"));
        Storm last(731,false,1);
        last.settle();
        last.turns=0;
        last.beasts.clear();
        last.people[0].hunger=1.2;
        for(int tick=0;tick<37;++tick) last.step();
        if(last.population() || save(last)!=TEXT("Camp saved") || load(copy)!=TEXT("Camp restored") ||
           copy.population() || copy.snapshot()!=last.snapshot() || copy.boundary(0)) return false;
        UE_LOG(LogTemp,Display,TEXT("Mortality gate: PASS offline rescue reload / witness grief / last death preserved on disk"));
        return true;
    }
    static bool gestationCheckpoint(){
        Storm world;
        if(!Households::familyOpening(world) || !world.tryFamily(0,2,true,true,0,0)) return false;
        int due=world.time+3*Storm::gestationStageSeconds;
        world.time=due-1;
        world.people[2].consent=false;
        world.people[0].project.condition=.1;
        world.reviewFamilies();
        if(world.familyStage(0)!=3 || world.reservations()!=1 || save(world)!=TEXT("Camp saved")) return false;
        Storm copy;
        if(load(copy)!=TEXT("Camp restored") || copy.snapshot()!=world.snapshot()) return false;
        copy.step();
        world.step();
        if(!copy.people[0].gestation.pending || copy.time!=due || copy.size()!=4 ||
           copy.reservations()!=1 || copy.modelDecisions || copy.snapshot()!=world.snapshot() ||
           save(copy)!=TEXT("Camp saved") || load(world)!=TEXT("Camp restored")) return false;
        world.step();
        copy.step();
        if(copy.snapshot()!=world.snapshot() || copy.reservations()!=1 || !copy.people[0].gestation.pending) return false;
        UE_LOG(LogTemp,Display,TEXT("Gestation gate: PASS due %d / offline disk reload / pending once / one reservation / 4 residents"),due);
        return true;
    }
    static bool birthCheckpoint(){
        Storm world;
        if(!Households::familyOpening(world) || !world.tryFamily(0,2,true,true,0,0)) return false;
        int due=world.time+3*Storm::gestationStageSeconds;
        world.time=due-1;
        world.reviewFamilies();
        if(save(world)!=TEXT("Camp saved")) return false;
        Storm copy;
        if(load(copy)!=TEXT("Camp restored") || copy.snapshot()!=world.snapshot() || copy.controlledBirths) return false;
        world.controlledBirths=copy.controlledBirths=true;
        world.step();
        copy.step();
        if(world.time!=due || world.size()!=5 || world.reservations() || !world.support(4).caregiver ||
           world.snapshot()!=copy.snapshot() || save(copy)!=TEXT("Camp saved") ||
           load(world)!=TEXT("Camp restored") || world.controlledBirths || world.snapshot()!=copy.snapshot()) return false;
        world.step();
        copy.step();
        if(world.snapshot()!=copy.snapshot() || world.modelDecisions || world.people[4].lastCare!=due) return false;
        if(!Households::siblingOpening(world) || save(world)!=TEXT("Camp saved") ||
           load(copy)!=TEXT("Camp restored") || copy.snapshot()!=world.snapshot()) return false;
        UE_LOG(LogTemp,Display,TEXT("Birth gate: PASS due %d / disk before and after / siblings / care / no reservation"),due);
        return true;
    }
    static bool cohortCheckpoint(){
        Storm world(731,false,4);
        world.settle();
        world.turns=0;
        world.beasts.clear();
        world.time=360;
        for(auto& actor:world.people) actor.consent=false;
        int child=world.admitDependent(0,1);
        if(child!=4 || save(world)!=TEXT("Camp saved")) return false;
        Storm loaded;
        if(load(loaded)!=TEXT("Camp restored") || loaded.snapshot()!=world.snapshot() ||
           !loaded.support(child).needsCare || !loaded.support(child).needsHome) return false;
        loaded.people[2].consent=true;
        loaded.people[2].hunger=loaded.people[2].thirst=loaded.people[2].tired=0;
        loaded.people[2].pos=loaded.people[child].pos;
        loaded.controlled.fill(true);
        loaded.step();
        if(loaded.support(child).caregiver!=3 || loaded.people[child].parents[0]!=1 ||
           loaded.people[child].parents[1]!=2 || loaded.ageSeconds(child)!=1) return false;
        UE_LOG(LogTemp,Display,TEXT("Cohort gate: PASS noon admission / unresolved support / disk reload / volunteer"));
        return true;
    }
    static bool exercise(){
        if(!FParse::Param(FCommandLine::Get(),TEXT("VillageCheck"))) return false;
        Storm original(882,false,3,Forest);
        auto& a=original.people[0];
        auto& b=original.people[1];
        a.skills.set(Timber);b.skills.set(Masonry);a.stone=b.stone=1;
        b.social=1;
        if(!original.design(0,1)) return false;
        original.step();
        if(save(original)!=TEXT("Camp saved")) return false;
        Storm restored;
        if(load(restored)!=TEXT("Camp restored") || restored.people[0].story!=a.story ||
           restored.people[1].job.remaining!=b.job.remaining || restored.people[1].id!=b.id) return false;
        FString file=folder(original,b)/TEXT("SOUL.md");
        auto before=read(file);
        if(!write(file,before+"\nMy own words.\n") || save(original)!=TEXT("Camp saved") ||
           read(file).find("My own words")==std::string::npos) return false;
        std::string bad=before;
        auto at=bad.find("social ");
        if(at==std::string::npos) return false;
        bad.replace(at,bad.find('\n',at)-at,"social 4");
        if(!write(file,bad)) return false;
        FString error=load(restored);
        bool repaired=write(file,before);
        if(!repaired || !error.Contains(TEXT("social"))) return false;
        for(int t=0;t<40;t++) restored.step();
        auto checked=[](bool passed,const TCHAR* stage){
            if(!passed) UE_LOG(LogTemp,Error,TEXT("Village gate: FAIL at %s"),stage);
            return passed;
        };
        return checked(masonryCheckpoint(),TEXT("masonryCheckpoint")) &&
               checked(bronzeCheckpoint(),TEXT("bronzeCheckpoint")) &&
               checked(historyCheckpoint(),TEXT("historyCheckpoint")) &&
               checked(currencyCheckpoint(),TEXT("currencyCheckpoint")) &&
               checked(restored.people[0].skills[Footings],TEXT("restored.people[0].skills[Footings]")) &&
               checked(restored.people[1].skills[Footings],TEXT("restored.people[1].skills[Footings]")) &&
               checked(!restored.people[0].skills[Masonry],TEXT("!restored.people[0].skills[Masonry]")) &&
               checked(!restored.people[1].skills[Timber],TEXT("!restored.people[1].skills[Timber]")) &&
               checked(!restored.people[2].skills[Footings],TEXT("!restored.people[2].skills[Footings]")) &&
               checked(householdCheckpoint<Households::OfflineHome>(),TEXT("householdCheckpoint")) &&
               checked(householdCheckpoint<Households::NewHome>(),TEXT("newHouseholdCheckpoint")) &&
               checked(householdCheckpoint<Households::LiveMigration>(),TEXT("liveMigratedHouseholdCheckpoint")) &&
               checked(householdCheckpoint<Households::LiveFoundation>(),TEXT("liveFreshHouseholdCheckpoint")) &&
               checked(namesCheckpoint(),TEXT("namesCheckpoint")) &&
               checked(personalNameCheckpoint(),TEXT("personalNameCheckpoint")) &&
               checked(careCheckpoint(),TEXT("careCheckpoint")) &&
               checked(supplyCheckpoint(),TEXT("supplyCheckpoint")) &&
               checked(packCheckpoint(),TEXT("packCheckpoint")) &&
               checked(barterCheckpoint(),TEXT("barterCheckpoint")) &&
               checked(professionCheckpoint(),TEXT("professionCheckpoint")) &&
               checked(disputeCheckpoint(),TEXT("disputeCheckpoint")) &&
               checked(kitchenCheckpoint(),TEXT("kitchenCheckpoint")) &&
               checked(furnishingCheckpoint(),TEXT("furnishingCheckpoint")) &&
               checked(entranceCheckpoint(),TEXT("entranceCheckpoint")) &&
               checked(sanitationCheckpoint(),TEXT("sanitationCheckpoint")) &&
               checked(expansionCheckpoint(),TEXT("expansionCheckpoint")) &&
               checked(restorationCheckpoint(),TEXT("restorationCheckpoint")) &&
               checked(fireCheckpoint(),TEXT("fireCheckpoint")) &&
               checked(cohortCheckpoint(),TEXT("cohortCheckpoint")) &&
               checked(gestationCheckpoint(),TEXT("gestationCheckpoint")) &&
               checked(birthCheckpoint(),TEXT("birthCheckpoint")) &&
               checked(mortalityCheckpoint(),TEXT("mortalityCheckpoint"));
    }
    static FString save(Storm& s,bool automatic=false){
        identify(s);
        FString key=UTF8_TO_TCHAR(s.profileId.c_str());
        if(!validId(key)) return TEXT("Invalid world ID");
        Slots slots{separateWorlds()?worldPath(key):root(),automatic};
        int index=slots.next();
        // Bind SOUL baselines to the packed generation. File edits made after
        // this boundary override only the changed fields on the next restore.
        Record envelope;
        envelope.data<<"CampFiles 1 ";
        int count=s.size();
        envelope(s.profileId,count);
        for(auto& p:s.people){
            auto profile=folder(s,p)/TEXT("SOUL.md");
            auto voice=std::string("Kokoro-v1 ")+std::to_string(p.voiceId);
            if(!write(folder(s,p)/TEXT("voice.txt"),voice)) return TEXT("Cannot save voice profile");
            if(!IFileManager::Get().FileExists(*profile) && !write(profile,soul(p))) return TEXT("Cannot create SOUL");
            Person baseline=p;
            auto error=applySoul(baseline,read(profile));
            if(!error.IsEmpty()) return FString::Printf(TEXT("Settler %d / invalid %s"),p.id,*error);
            traits(envelope,baseline);
        }
        auto raw=envelope.data.str()+s.snapshot();
        int last=slots.newest();
        std::string prior;
        if(last>=0 && slots.unpack(last,prior) && prior==raw) return TEXT("Camp saved");
        if(!automatic){
            // Write the complete roster in a fresh directory first. Readers resolve
            // the export key from the packed world selected by the current pointer.
            auto& fs=IFileManager::Get();
            auto directory=exports(slots,index,raw);
            auto staging=directory+TEXT(".pending-")+FGuid::NewGuid().ToString();
            if(!journal(s,staging)){
                fs.DeleteDirectory(*staging,false,true);
                return TEXT("Journal failed / previous camp retained");
            }
            std::string replaced;
            bool hadGeneration=slots.unpack(index,replaced);
            auto old=hadGeneration?exports(slots,index,replaced):FString();
            if(fs.DirectoryExists(*directory)){
                if(old!=directory || replaced!=raw){
                    fs.DeleteDirectory(*staging,false,true);
                    return TEXT("Export conflict / files retained");
                }
                fs.DeleteDirectory(*staging,false,true);
            } else if(!Slots::promote(staging,directory)){
                fs.DeleteDirectory(*staging,false,true);
                return TEXT("Cannot publish journal");
            }
            if(!slots.publish(index,raw)){
                std::string actual;
                if(!slots.unpack(index,actual) || actual!=raw) fs.DeleteDirectory(*directory,false,true);
                return TEXT("Checkpoint failed / previous camp retained");
            }
            if(!old.IsEmpty() && old!=directory) fs.DeleteDirectory(*old,false,true);
            return TEXT("Camp saved");
        }
        return slots.publish(index,raw)?TEXT("Camp saved"):TEXT("Checkpoint failed");
    }
    static FString load(Storm& s,bool automatic=false,FString key={},bool earlier=false,bool fromSetup=false){
        Slots slots{root(),automatic};
        if(separateWorlds() && !earlier){
            // Opening a setup profile assigns it an ID before it has any checkpoints.
            if(key.IsEmpty() && !fromSetup) key=UTF8_TO_TCHAR(s.profileId.c_str());
            if(!key.IsEmpty() && !validId(key)) return TEXT("Invalid world ID");
            if(key.IsEmpty()){
                FDateTime newest=FDateTime::MinValue();
                for(auto& id:worlds()){
                    Slots test{worldPath(id),automatic};
                    auto stamp=IFileManager::Get().GetTimeStamp(*(FPaths::GetPath(test.path(0))/TEXT("current")));
                    if(stamp>newest){key=id;newest=stamp;}
                }
            }
            if(!key.IsEmpty()){
                Slots test{worldPath(key),automatic};
                if(test.newest()>=0) slots=test;
            }
        }
        Storm candidate;
        std::vector<Person> baseline;
        int last=slots.newest();
        if(last<0){
            if(!key.IsEmpty() || automatic || !candidate.restore(read(root()/TEXT("world.txt")))) return TEXT("Missing, incompatible or invalid save");
        } else {
            bool loaded=false;
            for(int offset=0;offset<slots.count();offset++){
                std::string raw;
                if(!slots.unpack((last+slots.count()-offset)%slots.count(),raw)) continue;
                if(!unpackCamp(candidate,raw,baseline)) return TEXT("Unsupported or invalid world / check version and memory settings");
                if(!key.IsEmpty() && key!=UTF8_TO_TCHAR(candidate.profileId.c_str())) continue;
                if(offset) UE_LOG(LogTemp,Warning,TEXT("Recovered earlier checkpoint after damaged generation"));
                loaded=true;
                break;
            }
            if(!loaded) return TEXT("No intact generation / files retained");
        }
        for(auto& p:candidate.people){
            auto path=folder(candidate,p)/TEXT("SOUL.md");
            if(!IFileManager::Get().FileExists(*path)) continue;
            auto raw=read(path);
            auto edited=p;
            auto error=applySoul(edited,raw);
            if(baseline.empty()) p=std::move(edited);
            else {
                auto& saved=baseline[p.id-1];
                if(saved.giving!=edited.giving) p.giving=edited.giving;
                if(saved.forgive!=edited.forgive) p.forgive=edited.forgive;
                if(saved.colour!=edited.colour) p.colour=edited.colour;
                if(saved.social!=edited.social) p.social=edited.social;
                if(saved.consent!=edited.consent) p.consent=edited.consent;
            }
            candidate.personalProfile[p.id-1]=Storm::introduction(raw);
            if(!error.IsEmpty()) return FString::Printf(TEXT("Settler %d / invalid %s"),p.id,*error);
        }
        if(!migrateProfiles(candidate)) return TEXT("Cannot migrate profiles / previous camp retained");
        // The temporary loader has its own generation. Advance the running
        // world's identity only after every validation and migration succeeded.
        if(s.encounterGeneration==~0ULL) return TEXT("Encounter identity exhausted");
        candidate.encounterGeneration=s.encounterGeneration+1;
        s=std::move(candidate);
        return TEXT("Camp restored");
    }
#include "Storage/Migration.inl"
    // Exercise the same packed slots as normal manual saves. The charged
    // input and each private deposit must survive a disk reload.
    static bool foodStoreCheck(){
        Storm kitchen(473,false,1);
        kitchen.settle();
        kitchen.turns=0;
        kitchen.time=1;
        auto& cook=kitchen.people[0];
        cook.pos={};
        cook.skills.set(Masonry);
        cook.discover(Fire);
        cook.discover(Meal);
        cook.sticks=1;
        cook.packWood.add(Oak,1);
        cook.receiveStock(Inventory::serving(Inventory::FoodGroup::Fruit,110,2,PlantSpecies::Blackberry,1));
        cook.hunger=cook.thirst=cook.tired=.05;
        kitchen.step();
        if(!Storm::preservationJob(cook.job.type) || kitchen.modelDecisions ||
           cook.sticks || cook.provisions!=1 || save(kitchen)!=TEXT("Camp saved")) return false;
        Storm restored;
        if(load(restored)!=TEXT("Camp restored") || restored.snapshot()!=kitchen.snapshot()) return false;
        for(int tick=0;tick<12 && restored.people[0].job.type>=0;++tick){
            restored.step();
            kitchen.step();
        }
        auto& result=restored.people[0];
        if(restored.snapshot()!=kitchen.snapshot() || result.sticks || result.provisions!=2 ||
           result.lots.size()!=2 || result.lots.back().preparation!=Preparation::Smoked) return false;
        UE_LOG(LogTemp,Display,TEXT("Food storage: resumed smoking, one fuel paid, fresh and smoked deadlines %d / %d"),
            result.lots.front().expiry,result.lots.back().expiry);

        Storm store(731,false,3);
        auto& host=store.people[0];
        auto& grower=store.people[1];
        host.work=180;
        host.wood=6;
        host.house=Hut;
        host.furniture.set(Rack);
        host.pos=grower.pos=host.site;
        host.task=grower.task=Think;
        grower.receiveStock(Inventory::serving(Inventory::FoodGroup::Roots,400,1,PlantSpecies::Turnip,0));
        if(!store.grantSite(0,0,{1},Storm::UseSite|Storm::Extract) ||
           !store.commit(1,{"deposit-harvest",1},store.options(1)) || grower.provisions ||
           save(store)!=TEXT("Camp saved")) return false;
        if(load(restored)!=TEXT("Camp restored") || restored.snapshot()!=store.snapshot()) return false;
        auto pending=restored.options(1);
        if(!restored.commit(0,{"revoke-extraction",2},restored.options(0)) ||
           restored.commit(1,{"retrieve-harvest",1},pending) || restored.people[1].provisions ||
           !restored.commit(1,{"dispute-extraction",1},restored.options(1)) ||
           restored.granaryUnits(1,0)!=1 || restored.granaryUnits(2,0)) return false;
        UE_LOG(LogTemp,Display,TEXT("Food storage: private stock retained after reload and revocation"));
        return true;
    }
    static bool storageCheck(){
        if(!FParse::Param(FCommandLine::Get(),TEXT("StorageCheck"))) return false;
        FString historical;
        if(FParse::Value(FCommandLine::Get(),TEXT("LegacyProof="),historical) && !migrationCheck(historical)) return false;
        if(!foodStoreCheck() || !allowanceCheckpoint()) return false;
        auto checkpoint=[](Storm& world,bool automatic=false){
            auto result=save(world,automatic);
            if(result==TEXT("Camp saved")) return true;
            UE_LOG(LogTemp,Error,TEXT("Checkpoint for %d settlers at %ds failed: %s"),world.size(),world.time,*result);
            return false;
        };
        Slots slots{root(),true};
        Storm s(731,false,30);
        auto before=s.snapshot();
        int rawSize=0;
        for(int tick=1;tick<=7200;tick++){
            s.step();
            if(tick%720) continue;
            if(!checkpoint(s,true)) return false;
            Storm check;
            auto result=load(check,true);
            if(result!=TEXT("Camp restored") || check.snapshot()!=s.snapshot()){
                UE_LOG(LogTemp,Error,TEXT("Day %d snapshot mismatch at %d: %s"),tick/720,check.time,*result);
                return false;
            }
            rawSize=int(check.snapshot().size());
            if(tick==6480) before=s.snapshot();
        }
        if(!checkpoint(s)) return false;
        int newest=slots.newest();
        auto file=slots.path(newest)/TEXT("world.camp");
        auto& fs=IFileManager::Get();
        auto stamp=fs.GetTimeStamp(*file);
        if(!checkpoint(s,true) || fs.GetTimeStamp(*file)!=stamp) return false;
        UE_LOG(LogTemp,Display,TEXT("Ten days raw=%d packed=%lld events=%d facts=%d"),rawSize,fs.FileSize(*file),
            int(s.events.size()),int(s.agreements.size()));
        // Inject an interrupted write and then a truncated committed checkpoint in the test slot only.
        TArray<uint8> invalid{0,1,2};
        if(!Slots::replace(file+TEXT(".pending"),invalid) || !Slots::replace(file,invalid)) return false;
        Storm older;
        if(load(older,true)!=TEXT("Camp restored") || older.snapshot()!=before) return false;
        if(!checkpoint(s,true)) return false;
        if(load(older)!=TEXT("Camp restored") || older.snapshot()!=s.snapshot()) return false;
        // Legacy imports preserve complete prose, including text after the numeric block.
        Storm legacyCamp(8017,false,1);
        auto& resident=legacyCamp.people[0];
        auto legacyFile=folder(legacyCamp,resident)/TEXT("SOUL.md");
        auto prose=std::string(320,'X')+"\n"+soul(resident)+"\nCustom notes.\n";
        if(!write(legacyFile,prose) || !migrateProfiles(legacyCamp) ||
           read(folder(legacyCamp,resident)/TEXT("SOUL.md"))!=prose || read(legacyFile)!=prose){
            UE_LOG(LogTemp,Error,TEXT("Storage profile migration lost custom prose"));
            return false;
        }
        // Reuse a manual slot with fewer people, including another camp at the same seed.
        Slots manual{root(),false};
        Storm small(731,false,8),single(731,false,1);
        small.weather=Gale;
        small.intensity=.35;
        if(!preset(small,true) || !preset(older,false) || older.weather!=Gale || older.intensity!=.35) return false;
        if(!checkpoint(small)) return false;
        if(small.profileId==s.profileId) return false;
        auto& actor=single.people[0];
        if(!checkpoint(single)) return false;
        auto profile=folder(single,actor)/TEXT("SOUL.md");
        actor.giving=.25;
        if(!checkpoint(single) || load(older)!=TEXT("Camp restored") || older.people[0].giving!=.25) return false;
        // Same seed and ID can yield identical defaults in both rosters.
        // Change an actual numeric field in the external file.
        auto edited=actor;
        edited.giving=small.people[0].giving<.5?.875:.125;
        if(!write(profile,soul(edited)) || load(older)!=TEXT("Camp restored") ||
           older.people[0].giving!=edited.giving){
            UE_LOG(LogTemp,Error,TEXT("Storage profile gate: expected %.3f, got %.3f"),edited.giving,older.people[0].giving);
            return false;
        }
        std::string packed;
        auto selected=manual.newest();
        if(!manual.unpack(selected,packed)) return false;
        auto directory=exports(manual,selected,packed);
        if(read(directory/TEXT("roster.txt")).find("residents 1")==std::string::npos ||
           fs.DirectoryExists(*(directory/TEXT("Settler-002")))){
            UE_LOG(LogTemp,Error,TEXT("Storage roster failed: %s"),*directory);
            return false;
        }
        // A blocked write after a complete export must leave the visible manifest intact.
        auto blocked=manual.path(manual.next())/TEXT("world.camp.pending");
        if(!fs.MakeDirectory(*blocked,true)){UE_LOG(LogTemp,Error,TEXT("Cannot install write interruption at %s"),*blocked);return false;}
        small.step();
        auto blockedResult=save(small);
        fs.DeleteDirectory(*blocked,false,false);
        auto restoredResult=load(older);
        UE_LOG(LogTemp,Display,TEXT("Storage fault result=%s selected=%d after=%d restore=%s roster=%d"),
            *blockedResult,selected,manual.newest(),*restoredResult,older.size());
        return blockedResult!=TEXT("Camp saved") && manual.newest()==selected &&
            restoredResult==TEXT("Camp restored") && older.size()==1 && older.profileId==single.profileId;

    }
    static bool preset(Storm& s,bool savePreset){
        if(savePreset){
            Record out;
            out.data<<"Roster 2 0 0 ";
            int count=s.size();
            out(s.seed,s.biome,s.equal,count,s.intensity,s.weather,s.start,s.end);
            for(auto& p:s.people){
                Storm::profile(out,p);
                out(p.social,p.styleRoof,p.styleWall,p.styleTrim,p.styleFloor);
            }
            return write(root()/TEXT("preset.txt"),out.data.str());
        } else {
            Record in(read(root()/TEXT("preset.txt")));
            int schema=0,compact=0,graph=0,count=0;
            std::string title;
            unsigned seed=0;
            Biome region=Forest;
            bool same=false;
            double power=1;
            in(title,schema,compact,graph,seed,region,same,count,power);
            if(!in.data||title!="Roster"||(schema<1||schema>2)||compact||graph||count<1||count>Clearing::PublicPopulation||region<Forest||region>Marsh||power<0||power>1||!std::isfinite(power)) return false;
            Storm draft(seed,false,count,region,same,Storm::ContinentalTerrain);
            draft.intensity=power;
            if(schema>=2){
                in(draft.weather,draft.start,draft.end);
                if(!in.data || draft.weather<Fair || draft.weather>Frost || draft.start<0 || draft.end<draft.start) return false;
            }
            for(int i=0;i<count;i++){
                auto& p=draft.people[i];
                Storm::profile(in,p);
                in(p.social,p.styleRoof,p.styleWall,p.styleTrim,p.styleFloor);
                if(!in.data||p.id!=i+1||p.style<0||p.style>=8) return false;
            }
            for(auto& actor:draft.people){actor.limitStartingStats();actor.assignVoice(actor.voiceId);}
            draft.uniqueNames();
            s=std::move(draft);
            return true;
        }
    }
    static std::string generatedSoul(const Person& person){return soul(person);}
    static FString syncSoul(Storm& s,int i,const std::string& previous){
        if(s.profileId.empty()) return {};
        auto file=folder(s,s.people[i])/TEXT("SOUL.md");
        if(!IFileManager::Get().FileExists(*file)) return {};
        auto raw=read(file);
        auto next=soul(s.people[i]);
        if(next==previous) return {};
        if(raw!=previous){
            auto original=previous.find("[offline]");
            auto block=raw.find("[offline]");
            if(block==std::string::npos || raw.substr(block)!=previous.substr(original))
                return TEXT("Custom SOUL.md / update offline fields in file");
            next=raw.substr(0,block)+next.substr(next.find("[offline]"));
        }
        return write(file,next)?FString():FString(TEXT("Cannot update SOUL.md"));
    }
    // Keep an exact revision for conflict checks, including BOM and line endings.
    static bool openSoul(Storm& s,int i,std::string& raw){
        identify(s);
        auto file=folder(s,s.people[i])/TEXT("SOUL.md");
        if(!IFileManager::Get().FileExists(*file) && !write(file,soul(s.people[i]))) return false;
        TArray<uint8> bytes;
        if(!FFileHelper::LoadFileToArray(bytes,*file) || !bytes.Num() || bytes.Contains(0)) return false;
        raw.assign(reinterpret_cast<const char*>(bytes.GetData()),bytes.Num());
        FString decoded=UTF8_TO_TCHAR(raw.c_str());
        return raw==TCHAR_TO_UTF8(*decoded);
    }
    static FString saveSoul(Storm& s,int i,const std::string& expected,const std::string& raw){
        auto edited=s.people[i];
        auto error=applySoul(edited,raw);
        if(!error.IsEmpty()) return TEXT("Invalid SOUL.md / ")+error;
        auto file=folder(s,edited)/TEXT("SOUL.md");
        std::string current;
        if(!IFileManager::Get().FileExists(*file) || !openSoul(s,i,current) || current!=expected)
            return TEXT("File changed on disk. Copy your draft before reloading.");
        if(raw!=current && !write(file,raw)) return TEXT("Cannot write SOUL.md");
        s.people[i]=std::move(edited);
        s.personalProfile[i]=Storm::introduction(raw);
        return {};
    }
    static FString setupSoul(Storm& s,int i,bool){
        std::string raw;
        if(!openSoul(s,i,raw)) return TEXT("Cannot read UTF-8 SOUL.md");
        auto error=applySoul(s.people[i],raw);
        if(!error.IsEmpty()) return TEXT("Invalid SOUL.md / ")+error;
        s.personalProfile[i]=Storm::introduction(raw);
        return {};
    }
    static FString definitions(Storm& s){
        auto config=FPaths::ProjectConfigDir()/TEXT("Shelters.txt");
        std::istringstream input(read(config));
        auto updated=s.kit;
        // Entrance recipes are fixed. The editable catalogue ends at the privy.
        for(int item=Lean;item<=Privy;++item){
            auto& d=updated[item];
            // A complete pre-40 kit ends at the screen. Partial new rows
            // still go through the ordinary definition validation below.
            if(item==Privy){
                input>>std::ws;
                if(input.eof()){
                    d=defaults()[Privy];
                    break;
                }
            }
            std::string id;
            if(!(input>>id>>d.wood>>d.stone>>d.fibre>>d.capacity>>d.footprint>>d.protection>>d.comfort>>d.tag)
               || id!=d.id||d.capacity<0||d.wood<0||d.fibre<0||d.stone<0||d.footprint<=0||
               d.protection<0||d.protection>1||d.comfort<0||d.comfort>1)
                return TEXT("Check Shelters.txt near ")+FString(UTF8_TO_TCHAR(d.id.c_str()));
        }
        s.kit=updated;
        return {};
    }
};
}
