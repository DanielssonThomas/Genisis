#pragma once
#include "../VillageFiles.h"

namespace Clearing {
// Metadata is a snapshot of the checkpoint the existing load path would try.
struct SaveInfo {
    FString date,status=TEXT("Missing"),land,conditions;
    unsigned seed=0;
    int time=0,count=0;
    bool valid=false,present=false;
    FDateTime modified=FDateTime::MinValue();

    SaveInfo(const FString& id,bool automatic){
        const auto root=FPaths::GetPath(VillageFiles::worldPath(TEXT("")));
        Slots slots{VillageFiles::worldPath(id),automatic};
        if(id.IsEmpty() || slots.newest()<0) slots={root,automatic};
        int newest=slots.newest();
        if(newest<0 && (automatic || !id.IsEmpty())) return;
        for(int i=0;i<slots.count();++i){
            int index=(newest+slots.count()-i)%slots.count();
            FString file=newest<0?root/TEXT("world.txt"):slots.path(index)/TEXT("world.camp");
            if(!IFileManager::Get().FileExists(*file)) continue;
            present=true;
            status=TEXT("Damaged or incompatible");
            std::string raw;
            if(newest<0){
                FString old;
                if(!FFileHelper::LoadFileToString(old,*file)) return;
                raw=TCHAR_TO_UTF8(*old);
            } else if(!slots.unpack(index,raw)) continue;
            Storm snapshot;
            std::vector<Person> baseline;
            if(!VillageFiles::unpackCamp(snapshot,raw,baseline)) return;
            if(!id.IsEmpty() && id!=UTF8_TO_TCHAR(snapshot.profileId.c_str())){
                present=false;
                status=TEXT("Missing");
                continue;
            }
            modified=IFileManager::Get().GetTimeStamp(*file);
            date=modified.ToString(TEXT("%Y-%m-%d  %H:%M UTC"));
            valid=true;
            seed=snapshot.seed;
            count=snapshot.population();
            time=snapshot.time;
            land=snapshot.biome==Forest?TEXT("Woodland"):snapshot.biome==Ridge?TEXT("Rocky upland"):TEXT("Wetland");
            conditions=snapshot.rain()?TEXT("Rain"):snapshot.windy()?TEXT("Wind"):snapshot.freeze()?TEXT("Cold"):TEXT("Clear");
            status=i?TEXT("Earlier checkpoint"):TEXT("");
            return;
        }
    }
};
}
