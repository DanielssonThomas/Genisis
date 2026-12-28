#include "../Grove.h"
#include "Materials/Material.h"
#include "MaterialDomain.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PoseableMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"

using namespace Picking;
void AGrove::Highlight(Target hover,Target chosen){
    int used=0;
    TArray<TWeakObjectPtr<UPrimitiveComponent>> active;
    auto draw=[&](Target key,int stencil){
        int i=key.index;
        if(!key || i<0) return;
        auto mark=[&](UPrimitiveComponent* component){
            if(!component || !component->IsVisible()) return;
            component->SetCustomDepthStencilValue(stencil);
            component->SetRenderCustomDepth(true);
            active.Add(component);
        };
        // One custom-depth-only duplicate per selected instance. The shared
        // batch stays in the main pass and keeps its normal shadow behaviour.
        auto piece=[&](Piece source){
            FTransform pose;
            if(!source.batch || !source.batch->IsVisible() ||
                !source.batch->GetInstanceTransform(source.slot,pose,true)) return;
            if(used==Targets.masks.Num()){
                auto* mask=NewObject<UStaticMeshComponent>(this);
                mask->SetupAttachment(GetRootComponent());
                mask->SetCollisionEnabled(ECollisionEnabled::NoCollision);
                mask->SetRenderInMainPass(false);
                mask->SetRenderInDepthPass(false);
                mask->SetCastShadow(false);
                mask->SetVisibleInRayTracing(false);
                mask->RegisterComponent();
                Targets.masks.Add(mask);
            }
            auto* mask=Targets.masks[used++];
            if(mask->GetStaticMesh()!=source.batch->GetStaticMesh()){
                mask->SetStaticMesh(source.batch->GetStaticMesh());
                mask->SetMaterial(0,UMaterial::GetDefaultMaterial(MD_Surface));
            }
            mask->SetWorldTransform(pose);
            mark(mask);
        };
        auto whole=[&](FName name){mark(Batches.FindRef(name));};
        auto family=[&](const TCHAR* prefix){whole(*FString::Printf(TEXT("%s%d"),prefix,i));};
        switch(key.kind){
        case Subject::Resident:
            if(i<0 || i>=int(Actors.size())) break;
            mark(Actors[i]); mark(Cords[i]);
            for(auto& held:Targets.handheld) if(held.Key==i) piece(held.Value);
            if(!Actors[i] || !Actors[i]->IsVisible()){
                for(auto name:{TEXT("Body"),TEXT("Arms"),TEXT("Legs"),TEXT("Foot"),TEXT("Shin"),TEXT("Forearm")}) family(name);
                for(int j=0;j<Targets.boots.Num();j++) if(Targets.boots[j]==i) piece({Batches[TEXT("Boots")],j});
            }
            for(int j=0;j<Targets.tools.Num();j++) if(Targets.tools[j]==i) piece({Batches[TEXT("Axe")],j});
            break;
        case Subject::Wildlife:
            if(!WildSkins.IsValidIndex(i)) break;
            if(WildSkins[i] && WildSkins[i]->IsVisible()) mark(WildSkins[i]);
            else if(Targets.animals.IsValidIndex(i) && Targets.animals[i]>=0){
                int slot=Targets.animals[i];
                auto part=[&](const TCHAR* label,int index){
                    piece({Batches.FindRef(*FString::Printf(TEXT("%s%d"),label,Fauna[i].Kind)),index});
                };
                part(TEXT("Fauna"),slot);
                part(TEXT("Snout"),slot);
                for(int j=0;j<4;j++) part(TEXT("Paws"),slot*4+j);
            }
            break;
        case Subject::Timber:
            if(auto* trunk=Targets.trunks.Find(key)) piece(*trunk);
            if(Targets.stocks.IsValidIndex(i)){
                auto slots=Targets.stocks[i];
                for(int j=slots.X;j<slots.Y;j++) piece({Batches[TEXT("Stocks")],j});
            }
            break;
        case Subject::Woodland:
            if(Targets.woods.IsValidIndex(i)) piece(Targets.woods[i].piece);
            break;
        case Subject::Patch:
            piece({Batches.FindRef(i==Clearing::Herbs?TEXT("Herbs"):TEXT("Fungi")),0});
            break;
        case Subject::Supply:
            if(Batches.Contains(TEXT("Shelf")) && i==Clearing::Storm::StoneNode){
                bool loose=key.part>Clearing::Storm::Shelves;
                if(key.part>0) piece({Batches[loose?TEXT("Loose"):TEXT("Shelf")],
                    key.part-1-(loose?Clearing::Storm::Shelves:0)});
            }else if(i<4) for(auto part:Targets.sources[i]) piece(part);
            break;
        case Subject::Site:
            family(TEXT("Hut"));
            for(auto module:Modules[i]) piece(module);
            if(!i && Shoreline){
                whole(TEXT("Rope"));whole(TEXT("Markers"));whole(TEXT("Delivered"));
            }
            break;
        case Subject::Storage: family(TEXT("Rack"));break;
        case Subject::Fire: whole(TEXT("Hearth"));whole(TEXT("Fire"));break;
        default: break;
        }
        for(int j=0;j<Targets.poles.Num();j++) if(Targets.poles[j]==key) piece({Batches[TEXT("Pole")],j});
    };
    if(hover!=chosen) draw(hover,1);
    draw(chosen,2);
    for(auto& old:Targets.marked) if(old.IsValid() && !active.Contains(old)) old->SetRenderCustomDepth(false);
    if(Overlay && active.IsEmpty()!=Targets.marked.IsEmpty())
        Overlay->SetScalarParameterValue(TEXT("Highlight"),active.IsEmpty()?0.f:1.f);
    Targets.marked=MoveTemp(active);
}
