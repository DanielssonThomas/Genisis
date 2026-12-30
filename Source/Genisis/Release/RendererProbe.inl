#include "Audio.h"
#include "AudioThread.h"
#include "Components/AudioComponent.h"
#include "HAL/IConsoleManager.h"
#include "ISubmixBufferListener.h"
#include "Sound/SoundWaveProcedural.h"
#include "UObject/StrongObjectPtr.h"
#include <atomic>

static bool RendererRequested(){
    return FParse::Param(FCommandLine::Get(),TEXT("SoundRendererCheck"));
}

// The Default game module loads before UEngine::Init. Refuse late attachment.
// Do not look up devices inside the manager's device-map critical section.
namespace RendererWitness {
struct Startup {
    std::atomic<int> created{0};
    std::atomic<bool> changed{false};
    FDelegateHandle creation,destruction;

    Startup(){
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT && PLATFORM_WINDOWS
        if(!FCommandLine::IsInitialized() || !RendererRequested() ||
           !FParse::Param(FCommandLine::Get(),TEXT("DeterministicAudio"))) return;
        creation=FAudioDeviceManagerDelegates::OnAudioDeviceCreated.AddLambda([this](Audio::FDeviceId id){
            if(id!=1 || ++created!=1 || !FModuleManager::Get().IsModuleLoaded(TEXT("NonRealtimeAudioRenderer")))
                changed=true;
        });
        destruction=FAudioDeviceManagerDelegates::OnAudioDeviceDestroyed.AddLambda([this](Audio::FDeviceId){
            changed=true;
        });
#endif
    }

    ~Startup(){
        if(creation.IsValid()) FAudioDeviceManagerDelegates::OnAudioDeviceCreated.Remove(creation);
        if(destruction.IsValid()) FAudioDeviceManagerDelegates::OnAudioDeviceDestroyed.Remove(destruction);
    }
};
static Startup startup;

// At BeginPlay the launcher has already checked the stock install, virgin
// profile and exact raw command. Reject aliases, duplicates and extra tokens.
static bool isolated(){
    TSet<FString> expected;
    for(auto item:Clearing::SoundRoute::requiredSwitches){
        if(item=="NoSound") expected.Add(TEXT("-DeterministicAudio"));
        else if(item=="SoundRouteCheck") expected.Add(TEXT("-SoundRendererCheck"));
        else expected.Add(FString(TEXT("-"))+UTF8_TO_TCHAR(item.data()));
    }
    const TCHAR* args=FCommandLine::Get();
    FString token,profile,log;
    while(FParse::Token(args,token,false)){
        if(token.RemoveFromStart(TEXT("-UserDir="),ESearchCase::CaseSensitive) && profile.IsEmpty()){
            if(token.IsEmpty()) return false;
            profile=token;
        } else if(token.RemoveFromStart(TEXT("-abslog="),ESearchCase::CaseSensitive) && log.IsEmpty()){
            if(token.IsEmpty()) return false;
            log=token;
        } else if(expected.Remove(token)!=1) return false;
    }
    if(!expected.IsEmpty()) return false;
    FPaths::NormalizeFilename(profile);
    FPaths::NormalizeFilename(log);
    const FString folder=FPaths::GetPath(profile);
    const FString leaf=FPaths::GetCleanFilename(folder);
    FGuid run;
    if(!leaf.StartsWith(TEXT("section_183_")) ||
       !FGuid::ParseExact(leaf.RightChop(12),EGuidFormats::Digits,run) || !run.IsValid()) return false;
    FString bound=FPaths::ProjectUserDir();
    FPaths::NormalizeDirectoryName(bound);
    const FString root=FPaths::ConvertRelativePathToFull(FPaths::ProjectDir()/TEXT("Saved/SoundBudget"));
    return FPaths::GetPath(folder)==root && profile==folder/TEXT("sound-renderer-profile") &&
        log==folder/TEXT("sound-renderer.log") && FPaths::IsSamePath(profile,bound);
}

struct Level {
    double sum=0,peak=0;
    bool read(const float* data,int count){
        if(!data || count<=0) return false;
        for(int i=0;i<count;++i){
            const double value=data[i];
            if(!FMath::IsFinite(value)) return false;
            sum+=value*value;
            peak=FMath::Max(peak,FMath::Abs(value));
        }
        return FMath::IsFinite(sum);
    }
};

struct Block {
    int64 before=0,main=0,after=0;
    double clock=0;
    Level output,source;
    int event=0,id=INDEX_NONE;
};

// One render producer joins its source tasks before rendering main. The game
// thread reads only the immutable prefix published by post-render.
struct Capture final : ISubmixBufferListener {
    const USoundSubmix* bus=nullptr;
    int rate=0,channels=0,frames=0;
    TArray<Block> blocks;
    std::atomic<int> published{0};
    std::atomic<Block*> open{nullptr};
    std::atomic<bool> invalid{false};
    std::atomic<bool> armed{false};

    void before(const FAudioDeviceRenderInfo& info){
        const int index=published.load();
        if(invalid || startup.changed || info.NumFrames!=frames || !blocks.IsValidIndex(index) || open.load()){
            invalid=true;
            return;
        }
        blocks[index].before=int64(FPlatformTime::Seconds()*1.e9);
        open=&blocks[index];
    }
    bool IsRenderingAudio() const override { return true; }
    void OnNewSubmixBuffer(const USoundSubmix* owner,float* data,int32 count,int32 width,
                           const int32 frequency,double clock) override {
        if(!armed) return;
        auto* block=open.load();
        if(!block || block->main || owner!=bus || width!=channels || frequency!=rate ||
           count!=frames*channels || !FMath::IsFinite(clock) || !block->output.read(data,count)){
            invalid=true;
            return;
        }
        block->clock=clock;
        block->main=int64(FPlatformTime::Seconds()*1.e9);
    }
    void after(const FAudioDeviceRenderInfo& info){
        auto* block=open.exchange(nullptr);
        if(!block || info.NumFrames!=frames || !block->main){
            invalid=true;
            return;
        }
        block->after=int64(FPlatformTime::Seconds()*1.e9);
        ++published;
    }
};

struct Source final : ISourceBufferListener {
    TSharedRef<Capture,ESPMode::ThreadSafe> capture;
    const int event;
    std::atomic<int> sourceId{INDEX_NONE};
    std::atomic<int64> released{0};
    explicit Source(TSharedRef<Capture,ESPMode::ThreadSafe> tap,int number):capture(tap),event(number){}

    void OnNewBuffer(const FOnNewBufferParams& data) override {
        auto* block=capture->open.load();
        int expected=INDEX_NONE;
        sourceId.compare_exchange_strong(expected,data.SourceId);
        if(!block || startup.changed || block->event || released || data.SourceId<0 || data.SourceId!=sourceId ||
           data.NumChannels!=1 || data.SampleRate!=capture->rate || data.NumSamples!=capture->frames ||
           !block->source.read(data.AudioData,data.NumSamples)){
            capture->invalid=true;
            return;
        }
        block->event=event;
        block->id=data.SourceId;
    }
    void OnSourceReleased(const int32 id) override {
        if(id<0 || sourceId!=id || released.exchange(int64(FPlatformTime::Seconds()*1.e9))) capture->invalid=true;
    }
};
}

static bool RendererLaunch(UWorld* world){
    using namespace RendererWitness;
    const auto* pump=IConsoleManager::Get().FindConsoleVariable(TEXT("au.nrt.RenderEveryTick"));
    if(!pump || pump->GetInt()!=1) return false;
    return startup.created==1 && !startup.changed && IsValid(world) && world->WorldType==EWorldType::Game &&
        GEngine && GEngine->UseSound() &&
        FApp::IsUnattended() && FApp::CanEverRender() && isolated();
}

// Only the game thread owns components and the strong device handle. Mixer
// callbacks retain shared numeric storage only, never mode or world references.
struct FRendererProbe {
    FAudioDeviceHandle device;
    TSharedRef<RendererWitness::Capture,ESPMode::ThreadSafe> tap=MakeShared<RendererWitness::Capture,ESPMode::ThreadSafe>();
    FDelegateHandle pre,post;
    TStrongObjectPtr<UAudioComponent> component;
    TSharedPtr<RendererWitness::Source,ESPMode::ThreadSafe> listener;
    int checked=0,admitted=0,drained=0,joined=0;
    int64 started=0,limit=0;
    double origin=0;
    bool stopping=false;

    bool valid(AStormMode& owner) const {
        FAudioDeviceHandle current;
        if(!owner.SoundCheck || owner.Finished || owner.Voices || owner.Speaker.IsValid() ||
           !owner.VoiceJob.IsEmpty() || !owner.Minds.ForcedOffline || !owner.Minds.Locked ||
           owner.Minds.Calls || owner.Minds.Arrivals || owner.Minds.Completed || owner.Minds.Failed ||
           owner.Minds.Blocked || owner.Sim.modelDecisions || !RendererLaunch(owner.GetWorld()) ||
           *SoundMixerGuard(owner.GetWorld(),current) || current.GetAudioDevice()!=device.GetAudioDevice() ||
           current.GetDeviceID()!=device.GetDeviceID() || tap->invalid) return false;
        const auto* mixer=static_cast<const Audio::FMixerDevice*>(device.GetAudioDevice());
        return tap->bus==&device->GetMainSubmixObject() && mixer->GetSampleRate()==tap->rate &&
            mixer->GetNumDeviceChannels()==tap->channels && mixer->GetNumOutputFrames()==tap->frames;
    }

    bool inspect(){
        const int count=tap->published.load();
        while(checked<count){
            const auto& block=tap->blocks[checked];
            if(!checked) origin=block.clock;
            const double error=(block.clock-origin)*tap->rate-double(checked)*tap->frames;
            if(FMath::Abs(error)>.5 || block.before>block.main || block.main>block.after ||
               (checked && tap->blocks[checked-1].after>block.before)) return false;
            if(block.event){
                if(!listener || block.event!=admitted || block.id!=listener->sourceId) return false;
                if(block.source.sum>0 && block.output.sum>0) ++joined;
            }
            ++checked;
        }
        return !tap->invalid;
    }

    bool start(AStormMode& owner,int64 ns){
        // One 125 ms mono pseudorandom burst per measured view, peak 1/64.
        // No assets, files, spatialization, looping or overlapping admissions.
        auto* wave=NewObject<USoundWaveProcedural>(&owner);
        wave->NumChannels=1;
        wave->SetSampleRate(tap->rate);
        wave->Duration=.125f;
        wave->bLooping=false;
        TArray<int16> input;
        input.SetNumUninitialized(tap->rate/8);
        FRandomStream random(731+admitted);
        for(auto& sample:input) sample=int16(random.RandRange(-512,512));
        wave->QueueAudio(reinterpret_cast<const uint8*>(input.GetData()),input.Num()*sizeof(int16));

        component.Reset(NewObject<UAudioComponent>(&owner));
        auto* voice=component.Get();
        voice->SetAutoActivate(false);
        voice->bAutoDestroy=false;
        voice->bAllowSpatialization=false;
        // Stock preview gain still observes device mute in the mixer.
        voice->bIsPreviewSound=true;
        voice->AudioDeviceID=device.GetDeviceID();
        voice->SetSound(wave);
        listener=MakeShared<RendererWitness::Source,ESPMode::ThreadSafe>(tap,admitted+1);
        voice->SetSourceBufferListener(listener,false);
        voice->RegisterComponent();
        if(!voice->IsRegistered() || voice->GetAudioDevice()!=device.GetAudioDevice() || !valid(owner)) return false;
        ++admitted;
        started=ns;
        stopping=false;
        joined=0;
        UE_LOG(LogTemp,Display,TEXT("RendererCheck admit event=%d component=%llu ns=%lld samples=%d"),
            admitted,voice->GetAudioComponentID(),ns,input.Num());
        UE_LOG(LogTemp,Display,TEXT("RendererCheck gain event=%d muted=%d primary=%g preview=%d"),
            admitted,int(device->IsAudioDeviceMuted()),device->GetPrimaryVolume(),int(voice->bIsPreviewSound));
        voice->Play();
        // Queue exhaustion produces silence indefinitely. Keep the one-second
        // fallback and retain every callback after the scheduled stop.
        voice->StopDelayed(wave->Duration);
        return true;
    }

    bool observe(AStormMode& owner,Clearing::SoundView leg,int64 ns){
        if(!valid(owner) || !inspect() || ns>limit) return false;
        if(listener){
            if(!IsValid(component.Get()) || component->GetAudioDevice()!=device.GetAudioDevice() ||
               ns-started>5000000000LL) return false;
            if(!stopping && ns-started>=1000000000LL){
                component->Stop();
                stopping=true;
            }
            if(listener->released){
                if(!inspect()) return false;
                if(!joined){
                    UE_LOG(LogTemp,Display,TEXT("RendererCheck missing join event=%d source=%d muted=%d primary=%g"),
                        admitted,listener->sourceId.load(),int(device->IsAudioDeviceMuted()),device->GetPrimaryVolume());
                    return false;
                }
                UE_LOG(LogTemp,Display,TEXT("RendererCheck release event=%d source=%d joined=%d ns=%lld"),
                    admitted,listener->sourceId.load(),joined,listener->released.load());
                component->DestroyComponent();
                component.Reset();
                listener.Reset();
                ++drained;
            }
        }
        if(leg==Clearing::SoundView::Done)
            return drained==4 && !listener && checked>0 && !tap->blocks[checked-1].event;
        if(int(leg)>admitted){
            if(listener || drained!=admitted || int(leg)!=admitted+1 || !checked) return false;
            return start(owner,ns);
        }
        return true;
    }

    void close(){
        if(component.IsValid()){
            component->Stop();
            component->DestroyComponent();
            component.Reset();
        }
        if(device.IsValid()){
            device->UnregisterSubmixBufferListener(tap,device->GetMainSubmixObject());
            // The stock non-realtime pump executes inside the audio update.
            // Detach between updates, never from a delegate holding its lock.
            FAudioThread::RunCommandOnAudioThread([this](){
                tap->armed=false;
                auto* raw=device.GetAudioDevice();
                if(!raw->RemovePreRenderDelegate(pre)) tap->invalid=true;
                if(!raw->RemovePostRenderDelegate(post)) tap->invalid=true;
            });
            FAudioCommandFence fence;
            fence.BeginFence();
            fence.Wait();
        }
        if(!inspect() || tap->open.load() || listener || RendererWitness::startup.changed ||
           drained!=4 || admitted!=4 || !checked || tap->blocks[checked-1].event)
            tap->invalid=true;
        for(int i=0;i<checked;++i){
            const auto& b=tap->blocks[i];
            UE_LOG(LogTemp,Display,TEXT("RendererCheck internal device=%u block=%d before_ns=%lld main_ns=%lld after_ns=%lld clock=%.12f frames=%d channels=%d rate=%d main_energy=%.17g main_peak=%.17g event=%d source=%d source_frames=%d source_energy=%.17g source_peak=%.17g"),
                device.GetDeviceID(),i,b.before,b.main,b.after,b.clock,tap->frames,tap->channels,tap->rate,
                b.output.sum,b.output.peak,b.event,b.id,b.event?tap->frames:0,b.source.sum,b.source.peak);
        }
        UE_LOG(LogTemp,Display,TEXT("RendererCheck drain invalid=%d blocks=%d admitted=%d released=%d submitted_frames=UNKNOWN writer=UNKNOWN"),
            int(tap->invalid.load()),checked,admitted,drained);
    }
};

static bool BeginRenderer(AStormMode& owner){
    auto probe=MakeShared<FRendererProbe>();
    if(!RendererLaunch(owner.GetWorld()) || *SoundMixerGuard(owner.GetWorld(),probe->device)) return false;
    auto& device=probe->device;
    auto* mixer=static_cast<Audio::FMixerDevice*>(device.GetAudioDevice());
    auto tap=probe->tap;
    tap->rate=mixer->GetSampleRate();
    tap->channels=mixer->GetNumDeviceChannels();
    tap->frames=mixer->GetNumOutputFrames();
    if(tap->rate!=48000 || tap->channels!=2 || tap->frames!=1024) return false;
    tap->bus=&device->GetMainSubmixObject();
    if(!probe->valid(owner)) return false;
    tap->blocks.SetNum(16384);
    probe->limit=int64((FPlatformTime::Seconds()+330.)*1.e9);
    device->RegisterSubmixBufferListener(tap,device->GetMainSubmixObject());
    // Arm after the asynchronous registration. The probe lives through the
    // fence and a single audio command installs both brackets between updates.
    FAudioThread::RunCommandOnAudioThread([probe,tap](){
        auto* raw=probe->device.GetAudioDevice();
        probe->pre=raw->AddPreRenderDelegate(FOnAudioDevicePreRender::FDelegate::CreateSP(tap,&RendererWitness::Capture::before));
        probe->post=raw->AddPostRenderDelegate(FOnAudioDevicePostRender::FDelegate::CreateSP(tap,&RendererWitness::Capture::after));
        tap->armed=true;
    });
    FAudioCommandFence ready;
    ready.BeginFence();
    ready.Wait();
    owner.RendererProbe=probe;
    UE_LOG(LogTemp,Display,TEXT("RendererCheck attached device=%u renderer=NonRealtime observer_bytes=%lld"),
        device.GetDeviceID(),int64(tap->blocks.GetAllocatedSize()));
    return true;
}

static bool ObserveRenderer(AStormMode& owner,Clearing::SoundView leg,int64 ns){
    return owner.RendererProbe && owner.RendererProbe->observe(owner,leg,ns);
}

static void StopRenderer(AStormMode& owner){
    if(owner.RendererProbe){
        owner.RendererProbe->close();
        owner.RendererProbe.Reset();
    }
}
