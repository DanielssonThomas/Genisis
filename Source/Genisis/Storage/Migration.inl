    // Optional writer fixtures come from Tools/Integration/Legacy.ps1. The input
    // folder is read-only. All slot operations stay inside the storage sandbox.
    static bool migrationCheck(const FString& source){
        if(FPaths::GetCleanFilename(root())!=TEXT("StorageTest")) return false;
        TArray<FString> files;
        IFileManager::Get().FindFiles(files,*(source/TEXT("m*-*.txt")),true,false);
        files.Sort();
        if(files.Num()!=18) return false;
        Slots slots{root(),true};
        for(auto& file:files){
            std::string raw=read(source/file);
            Storm expected;
            if(!expected.restore(raw)) return false;
            if(!slots.publish(slots.next(),raw)) return false;
            Storm loaded;
            if(load(loaded,true)!=TEXT("Camp restored") || loaded.snapshot()!=expected.snapshot()) return false;
            // Exercise the CampFiles v1 envelope as used by the desktop saves.
            Record packed;
            packed.data<<"CampFiles 1 ";
            auto id=std::string(TCHAR_TO_UTF8(*FGuid::NewGuid().ToString(EGuidFormats::Digits)));
            int count=expected.size();
            packed(id,count);
            for(auto& actor:expected.people) traits(packed,actor);
            if(!slots.publish(slots.next(),packed.data.str()+raw) || load(loaded,true)!=TEXT("Camp restored") ||
               loaded.profileId!=id || loaded.snapshot()!=expected.snapshot()) return false;
            for(int tick=0;tick<80;++tick){expected.step();loaded.step();}
            if(loaded.snapshot()!=expected.snapshot() || save(loaded,true)!=TEXT("Camp saved")) return false;
            Storm after;
            if(load(after,true)!=TEXT("Camp restored") || after.profileId!=id || after.snapshot()!=expected.snapshot()) return false;
            auto before=after.snapshot();
            if(!slots.publish(slots.next(),raw+" EndOfCamp") || load(after,true)==TEXT("Camp restored") ||
               after.snapshot()!=before) return false;
            UE_LOG(LogTemp,Display,TEXT("Migration PASS %s t=%d population=%d"),*file,loaded.time,loaded.size());
        }
        return true;
    }
