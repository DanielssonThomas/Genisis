#include "AudioDevice.h"
#include "Modules/ModuleManager.h"

// Read existing state only. The command line requests a backend but cannot
// establish which device the world received or what its sink actually did.
static const TCHAR* SoundBudgetBlocker(UWorld* World){
    if(FParse::Param(FCommandLine::Get(),TEXT("NoSound")))
        return TEXT("-NoSound disables the required mixer");
    if(!FParse::Param(FCommandLine::Get(),TEXT("DeterministicAudio")))
        return TEXT("missing -DeterministicAudio");
    if(!FModuleManager::Get().IsModuleLoaded(TEXT("NonRealtimeAudioRenderer")))
        return TEXT("NonRealtimeAudioRenderer is not loaded");
    if(!World) return TEXT("missing world");
    const FAudioDeviceHandle Device=World->GetAudioDevice();
    if(!Device.IsValid()) return TEXT("missing world audio device");
    if(!Device->IsNonRealtime()) return TEXT("realtime or fallback device");
    if(!(Device->GetSampleRate()>0)) return TEXT("invalid device sample rate");

    // UE 5.7 does not expose the private writer state or submitted frame
    // count here. Loaded modules and mix requests cannot prove isolation.
    return TEXT("active module identity, initialization, physical streams, writer state and submitted frames unverified");
}

static void RejectSoundBudget(UWorld* World){
    UE_LOG(LogTemp,Display,TEXT("SoundBudget BLOCKED: %s"),SoundBudgetBlocker(World));
    FPlatformMisc::RequestExit(false,TEXT("Genisis.SoundBudget"));
}
