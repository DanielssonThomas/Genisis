// Fresh editor-game observation only. The survey never participates in layout or collision.
#if WITH_EDITOR
#include "../StormView.h"
#include "../../../Tools/Construction/Doorway.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "../Grove.h"
#include "../Motion/Intent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PoseableMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/SkinnedAsset.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "HAL/FileManager.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "InputKeyEventArgs.h"
#include "Misc/FileHelper.h"
#include "Rendering/SkeletalMeshRenderData.h"
#include "Rendering/SkeletalMeshLODRenderData.h"
#include "StaticMeshResources.h"
#include "TimerManager.h"
#include "GameFramework/HUD.h"
#include "UnrealClient.h"

namespace DwellingSurvey {
using namespace Clearing;

static FString coordinates(FVector point){
    return FString::Printf(TEXT("%.4f,%.4f,%.4f"),point.X,point.Y,point.Z);
}

static bool write(const FString& file,const FString& data,bool append=false){
    return FFileHelper::SaveStringToFile(data,*file,FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM,
        &IFileManager::Get(),append?FILEWRITE_Append:0);
}

// Derive the frame from Grove and the public room address. X points inward,
// Y follows Project::local's right vector, Z is relative to the nominal deck.
struct Site {
    FHomeRoom room;
    FTransform deck;
    FVector origin;
    Site(AGrove& grove,const Storm& s,bool extra):room{0,extra}{
        const auto& host=s.people[0];
        origin=grove.Ground(room.center(s));
        deck=FTransform(FRotator(0,room.yaw(host),0),origin+FVector(0,0,room.deck(host)));
    }
    FVector local(FVector point) const {return deck.InverseTransformPosition(point);}
};

static void triangles(FString& output,const FString& label,const FStaticMeshLODResources& lod,
                      const FTransform& pose,const Site& site){
    const auto& points=lod.VertexBuffers.PositionVertexBuffer;
    auto indices=lod.IndexBuffer.GetArrayView();
    for(int j=0;j+2<indices.Num();j+=3){
        output+=label;
        for(int k=0;k<3;++k){
            FVector p(points.VertexPosition(indices[j+k]));
            output+=TEXT(",")+coordinates(site.local(pose.TransformPosition(p)));
        }
        output+=TEXT("\n");
    }
}

// Interior and rack meshes are transient. Match the component tag and the
// measured local origin of the exterior rack. Held batches are untagged too.
static FString captureInstances(AGrove& grove,const Site& site,bool portable){
    FString output;
    TInlineComponentArray<UInstancedStaticMeshComponent*> batches(&grove);
    for(auto* mesh:batches){
        if(!mesh->IsRegistered() || !mesh->IsVisible() || !mesh->GetInstanceCount()) continue;
        UStaticMesh* asset=mesh->GetStaticMesh();
        if(!asset || !asset->GetRenderData() || !asset->GetRenderData()->LODResources.Num()) continue;
        const auto& lod=asset->GetRenderData()->LODResources[0];
        const bool shell=asset->GetPathName().StartsWith(TEXT("/Game/Art/Architecture/"));
        const bool furnishings=mesh->ComponentHasTag(TEXT("RoomInterior"));
        const auto box=asset->GetBoundingBox();
        FString label;
        if(!portable && shell) label=asset->GetName();
        else if(!portable && furnishings) label=TEXT("inside");
        else if(!shell && asset->GetOuter()==mesh){
            // See Grove::Shelter, Grove::Create. Reject unfamiliar shapes.
            const auto shelf=Interiors::Layout::rack;
            if(!portable && (box.GetCenter().Equals(FVector(155,0,56),1.) ||
                box.GetCenter().Equals(FVector(shelf.x,shelf.y,56),1.))) label=TEXT("rack");
            if(portable && box.GetSize().Y>=200 && box.GetSize().Y<=204 &&
               box.GetSize().X<35 && box.GetSize().Z<35) label=TEXT("pole");
            if(portable && FMath::IsNearlyEqual(box.Min.Z,-13.,.01) &&
               box.Max.Z>=31 && box.Max.Z<33 && box.GetSize().X<30) label=TEXT("axe");
        }
        if(label.IsEmpty()) continue;
        for(int i=0;i<mesh->GetInstanceCount();i++){
            FTransform pose;
            if(!mesh->GetInstanceTransform(i,pose,true)) continue;
            const auto offset=site.local(pose.GetLocation());
            if(!portable && offset.Size2D()>5) continue;
            if(portable && (offset.Size2D()>550 || FMath::Abs(offset.Z)>300)) continue;
            triangles(output,label,lod,pose,site);
        }
    }
    return output;
}

// Include real stock even when its centre lies beyond the building. A stock
// mesh can share an asset with decorative branches or a carried load.
static bool timberBounds(AGrove& grove,const Site& site,const FString& path){
    TInlineComponentArray<UInstancedStaticMeshComponent*> batches(&grove);
    for(auto* mesh:batches){
        if(!mesh->ComponentHasTag(TEXT("SurveyTimber"))) continue;
        UStaticMesh* asset=mesh->GetStaticMesh();
        if(!mesh->IsRegistered() || !mesh->IsVisible() || !mesh->GetInstanceCount() ||
           !asset || !asset->GetRenderData() || !asset->GetRenderData()->LODResources.Num()) return false;
        const auto& points=asset->GetRenderData()->LODResources[0].VertexBuffers.PositionVertexBuffer;
        FString data;
        for(int i=0;i<mesh->GetInstanceCount();++i){
            FTransform pose;
            if(!mesh->GetInstanceTransform(i,pose,true)) return false;
            if(site.local(pose.GetLocation()).Size2D()>550) continue;
            FBox box(ForceInit);
            for(uint32 j=0;j<points.GetNumVertices();++j)
                box+=site.local(pose.TransformPosition(FVector(points.VertexPosition(j))));
            data+=coordinates(box.Min)+TEXT(",")+coordinates(box.Max)+TEXT("\n");
        }
        return write(path/TEXT("timber.csv"),data);
    }
    return false;
}

// Compute the current game's skinned LOD0 positions from the sampled clip,
// including outfit and body scaling. Do not request collision or force a new pose.
static bool captureBodies(FString& output,AGrove& grove,const Site& site,const Storm& s,int frame,const FString& path){
    TInlineComponentArray<UPoseableMeshComponent*> actors(&grove);
    int seen[2]={};
    for(auto* body:actors){
        if(!body->IsVisible() || !body->IsRegistered()) continue;
        auto* asset=body->GetSkinnedAsset();
        if(!asset) continue;
        FString name=asset->GetName();
        if(name.EndsWith(TEXT("Cord"))) continue;
        if(!name.StartsWith(TEXT("Mara")) && !name.StartsWith(TEXT("Finn")) &&
           !name.StartsWith(TEXT("Linn")) && !name.StartsWith(TEXT("Birch"))) continue;
        // Two differently sexed adults, one of each source rig in this fixture.
        bool female=name.StartsWith(TEXT("Mara")) || name.StartsWith(TEXT("Linn"));
        int i=s.people[0].female==female?0:1;
        if(s.people[i].female!=female || ++seen[i]!=1) return false;
        auto* data=body->GetSkeletalMeshRenderData();
        if(!data || !data->LODRenderData.Num()) return false;
        auto* weights=body->GetSkinWeightBuffer(0);
        if(!weights) return false;
        TArray<FMatrix44f> matrices;
        TArray<FVector3f> vertices;
        body->GetCurrentRefToLocalMatrices(matrices,0);
        USkinnedMeshComponent::ComputeSkinnedPositions(body,vertices,matrices,data->LODRenderData[0],*weights);
        if(vertices.IsEmpty()) return false;
        auto pose=body->GetComponentTransform();
        FBox box(ForceInit);
        for(auto& point:vertices){
            FVector cm=site.local(pose.TransformPosition(FVector(point)));
            box+=cm;
            point=FVector3f(cm);
        }
        // Keep six independent vertex/index pairs for exact surface witnesses.
        if(frame==84 || frame==165 || frame==208 || frame==251 || frame==309 || frame==337){
            auto stem=path/FString::Printf(TEXT("skin-%d-%d"),frame,i);
            TArray<uint32> indices;
            data->LODRenderData[0].MultiSizeIndexContainer.GetIndexBuffer(indices);
            if(indices.IsEmpty()) return false;
            TArrayView64<const uint8> points(reinterpret_cast<const uint8*>(vertices.GetData()),
                vertices.Num()*int32(sizeof(FVector3f)));
            TArrayView64<const uint8> corners(reinterpret_cast<const uint8*>(indices.GetData()),
                indices.Num()*int32(sizeof(uint32)));
            if(!FFileHelper::SaveArrayToFile(points,*(stem+TEXT(".xyz"))) ||
               !FFileHelper::SaveArrayToFile(corners,*(stem+TEXT(".tri")))) return false;
        }
        const auto& p=s.people[i];
        auto address=FHomeRoom::sleeping(s,i);
        auto root=site.local(grove.Character(i)-FVector(0,0,85));
        output+=FString::Printf(TEXT("%d,%d,%d,%d,%s,%d,%d,%d,%d,%d,%s,%s,%s,%s\n"),
            frame,s.time,i,p.id,*name,int(p.task),int(Motion::work(s,i)),int(p.load),address.Owner,
            int(address.Bay),*coordinates(site.local(grove.Ground(p.pos))),*coordinates(root),
            *coordinates(box.Min),*coordinates(box.Max));
    }
    return seen[0]==1 && seen[1]==1;
}

struct Session {
    static constexpr float approachFov=53.f;
    FString directory;
    int frame=0;
    int design=0;
    bool extra=false;
    bool overhead=false;
    bool reverse=false;
    bool spacious=false;
    bool checkedSites=false;
    bool entrants=false;
    int lastOperator=0;
    FTransform approach;
    FString path;
    TWeakObjectPtr<ACameraActor> exterior;
    TWeakObjectPtr<AActor> normalView;

    bool setup(AStormMode& mode){
        mode.Setup=false;
        mode.Rate=0;
        mode.Voices=false;
        mode.Seconds=0;
        auto& s=mode.Sim;
        s=Storm(checkedSites?47:731,false,2);
        s.settle();
        s.turns=s.hold=0;
        s.explored.set();
        auto& host=s.people[0];
        host.site={0,-4};
        host.work=180;
        host.wood=6;
        host.project.design=design;
        host.project.spacious=spacious;
        host.project.orientation=design;
        if(checkedSites){
            // These are fixed test plots on the firm seed 47. Reject changes
            // in suitability rather than searching for a replacement at runtime.
            constexpr Point plots[]={{-2,4},{1,-4},{2,-4},{2,-4}};
            auto& lot=host.project;
            lot.prepare=true;
            host.site=plots[design];
            auto clear=[&](Point at,bool isBay){
                return s.assessGround(at).supports(lot.prepare) && s.fits(0,at,lot,isBay) &&
                    s.accessClear(lot.local(at,4.6),.82) && s.accessClear(lot.local(at,5),.82);
            };
            if(!clear(host.site,false)) return false;
            if(design>=Construction::Lodge){
                double gap=Construction::Extension::offset;
                if(!clear(lot.local(host.site,0,gap),true) ||
                   !s.accessClear(lot.local(host.site,3.8,gap*.5),.78)) return false;
            }else if(!s.accessClear(lot.local(host.site,4.6,2.5),.78)) return false;
            UE_LOG(LogTemp,Display,TEXT("Room site accepted design=%d x=%.1f y=%.1f"),design,host.site.x,host.site.y);
        }
        host.house=host.project.plan().room;
        host.furniture[Roll]=host.furniture[Hearth]=host.furniture[Rack]=true;
        if(spacious) for(auto item:{Screen,Post,Mat,Pot,Hanging}) host.furniture[item]=true;
        auto& bay=host.project.extension;
        if(design>=Construction::Lodge){
            bay.side=1;
            bay.spacious=spacious;
            bay.work=180;
            bay.wood=6;
            bay.guest=1;
            s.people[1].bed=0;
        }
        for(int i:{0,1}){
            auto& resident=s.people[i];
            resident.female=i==1;
            resident.outfit=Outfit::Summer;
            resident.task=i && !bay.side?Clearing::Rest:Clearing::Sleep;
            resident.pos=host.project.local(host.sleepSite(i),4.6,i && !bay.side?2.5:0.);
            // Give the walkers enough reserve to finish their offline routes.
            // Fireside::reconsider interrupts a walk at the low-reserve threshold.
            resident.tired=.50;
            resident.thirst=resident.hunger=.05;
        }
        ++mode.Restores;
        const FString family(UTF8_TO_TCHAR(host.project.plan().id));
        path=directory/(family+(extra?TEXT("-bay"):TEXT("-main")));
        IFileManager::Get().MakeDirectory(*path,true);
        return true;
    }

    bool sample(AStormMode& mode,AGrove& grove){
        auto& s=mode.Sim;
        const auto& host=s.people[0];
        const Site site(grove,s,extra);
        const int actor=int(extra);
        auto centre=site.room.center(s);
        if(frame==10){
            auto entrance=host.project.entry(centre);
            FString anchors=FString::Printf(TEXT("%u,0,%d,%d,%d,%.4f,%.4f,%.4f,%.4f,%s,%s\n"),s.seed,
                actor,host.project.orientation,site.room.places(s),centre.x,centre.y,site.room.deck(host),
                site.room.bedSide(s,0),*coordinates(site.local(grove.Ground(entrance))),
                *coordinates(site.local(grove.Ground(s.fittingSite(host)))));
            for(int slot=0;slot<site.room.places(s);++slot)
                anchors+=FString::Printf(TEXT("%.4f\n"),site.room.bedSide(s,slot));
            if(!write(path/TEXT("anchors.csv"),anchors) ||
               !write(path/TEXT("shell.csv"),captureInstances(grove,site,false))) return false;
            if(spacious){
                if(!timberBounds(grove,site,path)) return false;
                FString routes;
                auto layout=site.room.layout();
                layout.paths([&](const char* name,Interiors::Point2 stop){
                    const auto route=layout.path(stop);
                    for(auto box:{route.aisle,route.turn})
                        routes+=FString::Printf(TEXT("%s,%.4f,%.4f,%.4f,%.4f\n"),UTF8_TO_TCHAR(name),
                            box.center.x,box.center.y,box.halfX,box.halfY);
                });
                if(!write(path/TEXT("routes.csv"),routes)) return false;
            }
        }
        if(frame==165 && !write(path/TEXT("inside.csv"),captureInstances(grove,site,false))) return false;
        const bool capture=(frame>=12 && frame<=228 && frame%4==0) ||
            frame==150 || frame==165 || frame==179 || frame==186 ||
            (frame>=230 && frame<=293 && frame%3==2) || frame==309 || frame==337;
        if(!capture) return true;
        FString bodies;
        if(!captureBodies(bodies,grove,site,s,frame,path) || !write(path/TEXT("poses.csv"),bodies,true)) return false;
        if(frame==309 || frame==337){
            if(!write(path/(frame==309?TEXT("load.csv"):TEXT("tool.csv")),captureInstances(grove,site,true)))
                return false;
        }
        return true;
    }

    #include "EntranceStudy.inl"
    bool advance(UWorld& world,AStormMode& mode){
        if(design>=Construction::Designs) return true;
        if(entrants){
            auto* controller=world.GetFirstPlayerController();
            return controller && world.GetGameViewport() && entranceStudy(world,mode,*controller);
        }
        if(!frame){
            if(!mode.Minds.ForcedOffline) return false;
            if(!setup(mode)) return false;
            ++frame;
            return true;
        }
        auto& s=mode.Sim;
        auto& host=s.people[0];
        const auto center=host.sleepSite(int(extra));
        auto* player=world.GetFirstPlayerController();
        if(!player || !player->GetHUD() || !world.GetGameViewport()) return false;
        auto press=[&](int at,FKey key){
            if(frame!=at && frame!=at+1) return;
            auto* viewport=world.GetGameViewport()->Viewport;
            bool down=frame==at;
            player->InputKey(FInputKeyEventArgs(viewport,FInputDeviceId::CreateFromInternalId(0),key,
                down?IE_Pressed:IE_Released,down?1.f:0.f,false,FPlatformTime::Cycles64()));
        };
        if(extra) press(5,EKeys::RightBracket);
        press(14,EKeys::F);
        for(int at=16;at<=28;at+=2) press(at,EKeys::MouseScrollUp);
        press(188,EKeys::F);
        if(frame>=10){
            TActorIterator<AGrove> it(&world);
            if(!it || !it->FitsRoster(s)) return false;
            if(!sample(mode,**it)) return false;
            const bool obstructed=!extra && (design==Construction::Byre || design==Construction::Lodge);
            const bool supplement=overhead && obstructed;
            if(frame==195){
                // F has been released. Frame the doorway in its own coordinates
                // for every orientation, even when the subject is still indoors.
                const Site site(**it,s,extra);
                // At exit the visitor is still well to the right, in the bay for Lodge.
                FVector target(-245,0,62),position(-905,-215,355);
                if(supplement){
                    const bool lodge=design==Construction::Lodge;
                    target=lodge ? FVector(-195,280,50) : FVector(-375,150,50);
                    position=lodge ? FVector(-390,280,565) : FVector(-425,150,425);
                }
                const FVector aim=site.deck.TransformPosition(target);
                const FVector eye=site.deck.TransformPosition(position);
                auto* camera=world.SpawnActor<ACameraActor>(eye,(aim-eye).Rotation());
                if(!camera) return false;
                camera->GetCameraComponent()->SetFieldOfView(supplement ? 92.f : approachFov);
                normalView=player->GetViewTarget();
                exterior=camera;
                player->SetViewTarget(camera);
            }
            if(frame==216 && player->GetViewTarget()!=exterior.Get()) return false;
            if(reverse && obstructed && (frame==229 || frame==294)){
                if(!exterior.IsValid() || player->GetViewTarget()!=exterior.Get()) return false;
                auto* lens=exterior->GetCameraComponent();
                if(frame==229){
                    // Look outward below the eave for the passing trial only.
                    approach=exterior->GetActorTransform();
                    const Site site(**it,s,extra);
                    const bool lodge=design==Construction::Lodge;
                    const FVector eye=site.deck.TransformPosition(lodge ? FVector(-155,-105,62) : FVector(-155,40,52));
                    const FVector aim=site.deck.TransformPosition(lodge ? FVector(-285,25,48) : FVector(-305,40,45));
                    if(!exterior->SetActorLocationAndRotation(eye,(aim-eye).Rotation())) return false;
                    lens->SetFieldOfView(lodge ? 112.f : 118.f);
                }else{
                    if(!exterior->SetActorTransform(approach)) return false;
                    lens->SetFieldOfView(approachFov);
                }
            }
            if(frame==229 && supplement){
                // Both now use the approach. Look diagonally across their paths
                // to separate the two silhouettes and keep the axe in frame.
                if(!exterior.IsValid() || player->GetViewTarget()!=exterior.Get()) return false;
                const Site site(**it,s,extra);
                const FVector eye=site.deck.TransformPosition(FVector(-415,125,425));
                const FVector aim=site.deck.TransformPosition(FVector(-240,10,50));
                if(!exterior->SetActorLocationAndRotation(eye,(aim-eye).Rotation())) return false;
            }
            if(frame==343){
                if(!normalView.IsValid() || !exterior.IsValid()) return false;
                player->SetViewTarget(normalView.Get());
                exterior->Destroy();
            }
        }
        // Render at 1x, while only explicit offline steps advance the world.
        mode.Seconds=0;
        if(frame==11) mode.Rate=1;
        if(frame>=15 && frame<140 && (frame-15)%30==0) s.step();
        if(frame==146) mode.Rate=0;
        if(frame==180){
            auto saved=s.snapshot();
            if(saved.empty() || !s.restore(saved) || saved!=s.snapshot()){
                UE_LOG(LogTemp,Error,TEXT("Survey snapshot restore failed"));
                return false;
            }
        }
        // Comparison poses below are deliberately staged and excluded from
        // offline movement. Never save a staged load or tool to the journal.
        if(frame==191){
            mode.Rate=1;
            auto& walker=s.people[int(extra)];
            walker.task=Walk;
            s.destination[int(extra)]=host.project.local(center,5.);
            ++s.stockRevision;
        }
        if(frame==194 || frame==224) s.step();
        if(frame==229){
            mode.Rate=0;
            for(int i:{0,1}){
                auto& actor=s.people[i];
                actor.task=Think;
                actor.pos=host.project.local(center,2.55,i?.66:-.66);
            }
            ++s.stockRevision;
        }
        if(frame==231){
            // Begin on opposite sides. Let Storm's offline navigation decide
            // whether the two walkers can actually pass beside the entrance.
            mode.Rate=1;
            for(int i:{0,1}){
                s.people[i].task=Walk;
                s.destination[i]=host.project.local(center,2.55,i?-1.5:1.5);
            }
            s.step();
        }
        if(frame==261) s.step();
        if(frame==295){
            auto& guest=s.people[1];
            guest.pos=host.project.local(center,2.44,.36);
            guest.task=Deliver;
            guest.load=1;
            guest.site=center;
            ++s.stockRevision;
        }
        if(frame==310){
            // The work anchor changes the visible root. Submit it paused first:
            // Settler suppresses tool strokes during the one-second walk blend.
            mode.Rate=0;
            auto& guest=s.people[1];
            guest.task=Build;
            guest.load=0;
            guest.tool=true;
            guest.site=center;
            ++s.stockRevision;
        }
        if(frame==312){
            mode.Rate=1;
            ++s.stockRevision;
        }
        for(const auto& shot:TMap<int,FString>{{150,TEXT("follow")},{165,TEXT("paused")},
                {186,TEXT("reload")},{221,TEXT("exit")},{251,TEXT("passing")},
                {309,TEXT("load")},{337,TEXT("tool")}}){
            if(frame==shot.Key) FScreenshotRequest::RequestScreenshot(path/(shot.Value+TEXT(".png")),false,false);
        }
        if(frame==345){
            if(mode.Minds.Calls) return false;
            if(!extra && design>=Construction::Lodge) extra=true;
            else {extra=false;++design;}
            if(design==Construction::Designs){
                UE_LOG(LogTemp,Display,TEXT("Dwelling survey complete: offline captures only"));
                FPlatformMisc::RequestExit(false);
                return true;
            }
            frame=0;
        }else ++frame;
        return true;
    }
};

static void begin(UWorld* world){
    const auto* args=FCommandLine::Get();
    FString directory;
    if(!world || world->WorldType!=EWorldType::Game || !FParse::Param(args,TEXT("DwellingSurvey")) ||
       !FParse::Param(args,TEXT("OfflineLock")) || !FParse::Value(args,TEXT("DwellingOutput="),directory) ||
       directory.IsEmpty() || IFileManager::Get().DirectoryExists(*directory)) return;
    auto run=MakeShared<Session>();
    run->directory=directory;
    run->overhead=FParse::Param(args,TEXT("DwellingOverhead"));
    run->reverse=FParse::Param(args,TEXT("DwellingReverse"));
    run->spacious=FParse::Param(args,TEXT("SpaciousRooms"));
    run->checkedSites=FParse::Param(args,TEXT("CheckedRoomSites"));
    run->entrants=FParse::Param(args,TEXT("EntranceStudy"));
    if(run->reverse && run->overhead) return;
    FTimerHandle timer;
    world->GetTimerManager().SetTimer(timer,FTimerDelegate::CreateWeakLambda(world,[world,run](){
        auto* mode=world->GetAuthGameMode<AStormMode>();
        if(!mode || !run->advance(*world,*mode)){
            UE_LOG(LogTemp,Error,TEXT("Dwelling survey incomplete design=%d bay=%d frame=%d"),
                run->design,int(run->extra),run->frame);
            run->design=Construction::Designs;
            FPlatformMisc::RequestExit(false);
        }
    }),1.f/30,true);
}

static FAutoConsoleCommandWithWorld survey(TEXT("Dwelling.Survey"),
    TEXT("Record the offline dwelling study in an isolated editor game."),
    FConsoleCommandWithWorldDelegate::CreateStatic(&begin));
}
#endif
