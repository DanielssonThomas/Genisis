#include "AudioDevice.h"
#include "AudioDeviceManager.h"
#include "AudioMixer.h"
#include "AudioMixerDevice.h"
#include "Misc/EngineVersion.h"
#include "Modules/ModuleManager.h"

// Read existing state only. The command line requests a backend but cannot
// establish which device the world received or what its sink actually did.
static const TCHAR* SoundMixerGuard(UWorld* World,FAudioDeviceHandle& Bound){
    if(FParse::Param(FCommandLine::Get(),TEXT("NoSound")))
        return TEXT("-NoSound disables the required mixer");
    if(!FParse::Param(FCommandLine::Get(),TEXT("DeterministicAudio")))
        return TEXT("missing -DeterministicAudio");
    if(!IsInGameThread()) return TEXT("device inspection requires the game thread");
    if(!IsValid(World) || World->WorldType!=EWorldType::Game ||
       !GEngine || !GEngine->GameViewport || GEngine->GameViewport->GetWorld()!=World)
        return TEXT("missing standalone game viewport world");
    FAudioDeviceManager* Manager=GEngine->GetAudioDeviceManager();
    if(!Manager) return TEXT("missing audio device manager");
    const auto* Renderer=FModuleManager::GetModulePtr<IAudioDeviceModule>(TEXT("NonRealtimeAudioRenderer"));
    if(!Renderer) return TEXT("NonRealtimeAudioRenderer is not loaded");
    if(Manager->GetAudioDeviceModule()!=Renderer) return TEXT("unexpected default audio module");
    if(!Renderer->IsAudioMixerModule()) return TEXT("renderer is not a mixer module");

    // GetAudioDevice falls back to main when the explicit binding is absent.
    if(!World->AudioDeviceHandle.IsValid()) return TEXT("missing explicit world audio device");
    const FAudioDeviceHandle Device=World->GetAudioDevice();
    const FAudioDeviceHandle Main=Manager->GetMainAudioDeviceHandle();
    if(!Device.IsValid() || !Main.IsValid()) return TEXT("invalid world or main device");
    if(Device.GetAudioDevice()!=Main.GetAudioDevice() || Device.GetDeviceID()!=Main.GetDeviceID())
        return TEXT("world and main audio devices differ");
    const auto Devices=Manager->GetAudioDevices();
    if(Devices.Num()!=1 || Devices[0]!=Main.GetAudioDevice())
        return TEXT("additional or untracked audio device");

    // Stock UE 5.9.0 AudioDeviceManager.cpp: CreateMainAudioDevice requests
    // the default module without an override. IDs start at 1. Reject a later
    // main device. AudioMixerNonRealtime.cpp constructs FMixerDevice directly.
    const auto& Version=FEngineVersion::Current();
    if(Version.GetMajor()!=5 || Version.GetMinor()!=9 || Version.GetPatch()!=0 ||
       Version.GetChangelist()!=61469031)
        return TEXT("unaudited engine audio factory");
    if(Main.GetAudioDevice()!=GEngine->GetMainAudioDeviceRaw() ||
       Main.GetDeviceID()!=GEngine->GetMainAudioDeviceID())
        return TEXT("engine and manager main devices differ");
    if(Main.GetDeviceID()!=1) return TEXT("unknown startup device provenance");
    if(!Device->IsNonRealtime()) return TEXT("realtime or fallback device");
    const Audio::FMixerDevice* Mixer=FAudioDeviceManager::GetAudioMixerDeviceFromWorldContext(World);
    if(!Mixer || Mixer!=Device.GetAudioDevice()) return TEXT("missing or mismatched world mixer");

    // Both strong handles stay in scope for the entire borrowed platform read.
    const auto* Platform=Mixer->GetAudioMixerPlatform();
    if(!Platform) return TEXT("missing mixer platform");
    if(!Platform->GetPlatformApi().Equals(TEXT("NonRealtime"),ESearchCase::CaseSensitive))
        return TEXT("unexpected mixer platform");
    if(!Platform->IsInitialized()) return TEXT("uninitialized mixer platform");
    if(!Platform->IsNonRealtime()) return TEXT("realtime mixer platform");
    const auto Info=Platform->GetPlatformDeviceInfo();
    if(Info.SampleRate<=0 || Mixer->GetSampleRate()!=Info.SampleRate)
        return TEXT("invalid or mismatched mixer sample rate");
    if(Info.NumChannels<=0 || Mixer->GetNumDeviceChannels()!=Info.NumChannels)
        return TEXT("invalid or mismatched mixer channels");
    if(Mixer->GetNumOutputFrames()<=0) return TEXT("invalid configured mixer block size");

    Bound=Main;
    return TEXT("");
}

static const TCHAR* SoundBudgetBlocker(UWorld* World){
    FAudioDeviceHandle Bound;
    const TCHAR* Reason=SoundMixerGuard(World,Bound);
    if(*Reason) return Reason;
    // UE 5.9.0 does not expose the private writer state or submitted frame
    // count here. Loaded modules and mix requests cannot prove isolation.
    return TEXT("startup isolation, physical streams, writer state, mixed blocks and submitted frames unverified");
}

static void RejectSoundBudget(UWorld* World){
    UE_LOG(LogTemp,Display,TEXT("SoundBudget BLOCKED: %s"),SoundBudgetBlocker(World));
    FPlatformMisc::RequestExit(false,TEXT("Genisis.SoundBudget"));
}
