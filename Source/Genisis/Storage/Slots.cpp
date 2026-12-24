#include "Slots.h"
#include "Misc/FileHelper.h"
#include "Misc/Compression.h"
#include "Misc/Paths.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformProcess.h"
#include "Windows/WindowsHWrapper.h"

namespace Clearing {
FString Slots::path(int index) const {
    return Base/(Automatic?TEXT("Auto"):TEXT("Manual"))/FString::FromInt(index);
}
int Slots::newest() const {
    TArray<uint8> head;
    auto pointer=FPaths::GetPath(path(0))/TEXT("current");
    if(IFileManager::Get().FileExists(*pointer) && FFileHelper::LoadFileToArray(head,*pointer) &&
       head.Num()==1 && head[0]<count()) return head[0];
    int index=-1;
    FDateTime newestTime=FDateTime::MinValue();
    for(int i=0;i<count();i++){
        auto file=path(i)/TEXT("world.camp");
        auto stamp=IFileManager::Get().GetTimeStamp(*file);
        if(stamp>newestTime){index=i;newestTime=stamp;}
    }
    return index;
}
// A freshly closed file can still have an open handle without delete sharing.
// Retry only transient Windows move errors. Never remove the previous target.
static bool publishPath(const FString& source,const FString& target,DWORD flags){
    for(int attempt=0;;attempt++){
        if(::MoveFileExW(*source,*target,flags|MOVEFILE_WRITE_THROUGH)){
            if(attempt) UE_LOG(LogTemp,Display,TEXT("Checkpoint move completed on attempt %d"),attempt+1);
            return true;
        }
        DWORD error=::GetLastError();
        bool busy=error==ERROR_SHARING_VIOLATION || error==ERROR_ACCESS_DENIED || error==ERROR_LOCK_VIOLATION;
        if(!busy || attempt==5){
            UE_LOG(LogTemp,Warning,TEXT("Checkpoint move failed (%u) for %s"),error,*target);
            return false;
        }
        if(!attempt) UE_LOG(LogTemp,Display,TEXT("Retrying checkpoint move (%u) for %s"),error,*target);
        FPlatformProcess::Sleep(.005f*(1<<attempt));
    }
}
bool Slots::promote(const FString& staging,const FString& directory){
    return publishPath(FPaths::ConvertRelativePathToFull(staging),FPaths::ConvertRelativePathToFull(directory),0);
}
bool Slots::replace(const FString& path,const TArray<uint8>& bytes){
    if(!IFileManager::Get().MakeDirectory(*FPaths::GetPath(path),true)) return false;
    auto absolute=FPaths::ConvertRelativePathToFull(path);
    auto temp=absolute+TEXT(".pending");
    if(!FFileHelper::SaveArrayToFile(bytes,*temp)) return false;
    // Keep the previous generation visible until the complete file is closed.
    return publishPath(temp,absolute,MOVEFILE_REPLACE_EXISTING);
}
static constexpr int limit=48*1024*1024;
static constexpr uint32 magic=0x314E4547;
bool Slots::publish(int index,const std::string& raw) const {
    if(raw.empty() || raw.size()>limit) return false;
    uint32 header[]={magic,uint32(raw.size()),FCrc::MemCrc32(raw.data(),int(raw.size()))};
    TArray<uint8> data;
    int32 size=FCompression::CompressMemoryBound(NAME_Zlib,int32(raw.size()));
    data.SetNumUninitialized(sizeof(header)+size);
    FMemory::Memcpy(data.GetData(),header,sizeof(header));
    if(!FCompression::CompressMemory(NAME_Zlib,data.GetData()+sizeof(header),size,raw.data(),int32(raw.size()))) return false;
    data.SetNum(size+sizeof(header));
    if(!replace(path(index)/TEXT("world.camp"),data)) return false;
    return replace(FPaths::GetPath(path(0))/TEXT("current"),TArray<uint8>{uint8(index)});
}
bool Slots::unpack(int index,std::string& raw) const {
    TArray<uint8> data;
    auto file=path(index)/TEXT("world.camp");
    uint32 header[3];
    if(IFileManager::Get().FileSize(*file)>limit+1024*1024 || !FFileHelper::LoadFileToArray(data,*file)
       || data.Num()<=int(sizeof(header))) return false;
    FMemory::Memcpy(header,data.GetData(),sizeof(header));
    if(header[0]!=magic || !header[1] || header[1]>limit) return false;
    raw.resize(header[1]);
    return FCompression::UncompressMemory(NAME_Zlib,raw.data(),int64(raw.size()),data.GetData()+sizeof(header),
        int64(data.Num()-sizeof(header))) && FCrc::MemCrc32(raw.data(),int(raw.size()))==header[2];
}
}
