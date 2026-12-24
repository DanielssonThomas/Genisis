#pragma once
#include "Misc/CommandLine.h"
#include "Storm.h"
#include "Storage/Slots.h"
#include "Async/Async.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace Clearing {
class VillageFiles {
    static FString root(){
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
        return root()/FString::Printf(TEXT("Seed-%u/Settler-%03d"),s.seed,p.id);
    }
    static std::string soul(const Person& p){
        std::ostringstream out;
        out<<std::setprecision(17)<<"# "<<p.name<<"\n\n"
           <<"I want a safe home. I value "<<(p.colour>0?"bright fabrics":"quiet rooms")
           <<", remember broken promises and prefer "<<(p.giving>.5?"sharing":"keeping a reserve")<<".\n\n"
           <<"[offline]\ngiving "<<p.giving<<"\nforgive "<<p.forgive<<"\ncolour "<<p.colour
           <<"\nsocial "<<p.social<<"\nconsent "<<p.consent<<"\n[/offline]\n";
        return out.str();
    }
    static FString applySoul(Person& p,const std::string& raw){
        auto start=raw.find("[offline]");
        auto stop=raw.find("[/offline]");
        if(start==std::string::npos || stop==std::string::npos || stop<=start+9) return TEXT("missing offline section");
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
public:
    // The test slot never shares a directory with the player's camp.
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
        return restored.people[0].skills[Footings] && restored.people[1].skills[Footings] &&
             !restored.people[0].skills[Masonry] && !restored.people[1].skills[Timber] &&
             !restored.people[2].skills[Footings];
    }
    static FString save(Storm& s,bool automatic=false){
        Slots slots{root(),automatic};
        int index=slots.next();
        auto raw=s.snapshot();
        int last=slots.newest();
        std::string prior;
        if(last>=0 && slots.unpack(last,prior) && prior==raw) return TEXT("Camp saved");
        for(auto& p:s.people){
            auto profile=folder(s,p)/TEXT("SOUL.md");
            if(!IFileManager::Get().FileExists(*profile) && !write(profile,soul(p))) return TEXT("Cannot create SOUL");
            if(automatic) continue;
            auto path=slots.path(index)/FString::Printf(TEXT("Settler-%03d"),p.id);
            Record state,skills,links,memory;
            state.data<<"identity 1 ";
            Storm::individual(state,p);
            skills.data<<"techniques 1 ";
            skills(p.skills,p.clues,p.trials,p.failures,p.teacher);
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
               !write(path/TEXT("memory.txt"),memory.data.str())) return TEXT("Failed to write settler journal");
        }
        return slots.publish(index,raw)?TEXT("Camp saved"):TEXT("Checkpoint failed");
    }
    static FString load(Storm& s,bool automatic=false){
        Slots slots{root(),automatic};
        Storm candidate;
        int last=slots.newest();
        if(last<0){
            if(automatic || !candidate.restore(read(root()/TEXT("world.txt")))) return TEXT("Missing, incompatible or invalid save");
        } else {
            bool loaded=false;
            for(int offset=0;offset<slots.count();offset++){
                std::string raw;
                if(!slots.unpack((last+slots.count()-offset)%slots.count(),raw)) continue;
                if(!candidate.restore(raw)) return TEXT("Unsupported or invalid world / check version and memory settings");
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
            auto error=applySoul(p,raw);
            candidate.personalProfile[p.id-1]=raw.substr(0,std::min<size_t>(240,raw.find("[offline]")));
            if(!error.IsEmpty()) return FString::Printf(TEXT("Settler %d / invalid %s"),p.id,*error);
        }
        s=std::move(candidate);
        return TEXT("Camp restored");
    }
    static bool storageCheck(){
        if(!FParse::Param(FCommandLine::Get(),TEXT("StorageCheck"))) return false;
        Slots slots{root(),true};
        Storm s(731,false,30);
        auto before=s.snapshot();
        int rawSize=0;
        for(int tick=1;tick<=7200;tick++){
            s.step();
            if(tick%720) continue;
            if(save(s,true)!=TEXT("Camp saved")) return false;
            Storm check;
            auto result=load(check,true);
            if(result!=TEXT("Camp restored") || check.snapshot()!=s.snapshot()){
                UE_LOG(LogTemp,Error,TEXT("Day %d snapshot mismatch at %d: %s"),tick/720,check.time,*result);
                return false;
            }
            rawSize=int(check.snapshot().size());
            if(tick==6480) before=s.snapshot();
        }
        if(save(s)!=TEXT("Camp saved")) return false;
        int newest=slots.newest();
        auto file=slots.path(newest)/TEXT("world.camp");
        auto& fs=IFileManager::Get();
        auto stamp=fs.GetTimeStamp(*file);
        if(save(s,true)!=TEXT("Camp saved") || fs.GetTimeStamp(*file)!=stamp) return false;
        UE_LOG(LogTemp,Display,TEXT("Ten days raw=%d packed=%lld events=%d facts=%d"),rawSize,fs.FileSize(*file),
            int(s.events.size()),int(s.agreements.size()));
        // Inject an interrupted write and then a truncated committed checkpoint in the test slot only.
        TArray<uint8> invalid{0,1,2};
        if(!Slots::replace(file+TEXT(".pending"),invalid) || !Slots::replace(file,invalid)) return false;
        Storm older;
        if(load(older,true)!=TEXT("Camp restored") || older.snapshot()!=before) return false;
        if(!slots.publish(newest,s.snapshot())) return false;
        return load(older)!=TEXT("Camp restored")?false:older.snapshot()==s.snapshot();
    }
    static void preset(Storm& s,bool savePreset){
        if(savePreset){
            Record out;
            out.data<<"Roster 1 0 0 ";
            int count=s.size();
            out(s.seed,s.biome,s.equal,count,s.intensity);
            for(auto& p:s.people){
                Storm::profile(out,p);
                out(p.social,p.styleRoof,p.styleWall,p.styleTrim,p.styleFloor);
            }
            write(root()/TEXT("preset.txt"),out.data.str());
        } else {
            Record in(read(root()/TEXT("preset.txt")));
            int schema=0,compact=0,graph=0,count=0;
            std::string title;
            unsigned seed=0;
            Biome region=Forest;
            bool same=false;
            double power=1;
            in(title,schema,compact,graph,seed,region,same,count,power);
            if(!in.data||title!="Roster"||schema!=1||compact||graph||count<1||count>30||region>Marsh) return;
            Storm draft(seed,false,count,region,same);
            draft.intensity=power;
            for(int i=0;i<count;i++){
                auto& p=draft.people[i];
                Storm::profile(in,p);
                in(p.social,p.styleRoof,p.styleWall,p.styleTrim,p.styleFloor);
                if(!in.data||p.id!=i+1||p.style<0||p.style>=8) return;
            }
            s=std::move(draft);
        }
    }
    static FString definitions(Storm& s){
        auto config=FPaths::ProjectConfigDir()/TEXT("Shelters.txt");
        std::istringstream input(read(config));
        auto updated=s.kit;
        for(auto& d:updated){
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
