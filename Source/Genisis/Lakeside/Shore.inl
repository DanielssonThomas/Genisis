#include "Scenario.h"
namespace LakeArt {
constexpr int FineEnd=5800, ClusterEnd=12500;
struct Field {
    double grass,trail,patch;
    int color(double bank) const {
        int base=Woodland::Blend(0x2d5233,0x708943,grass);
        int soil=Woodland::Blend(0x815b39,0xd89853,patch);
        base=Woodland::Blend(base,soil,trail);
        int sediment=Woodland::Blend(0x686044,0xb69961,patch);
        return Woodland::Blend(sediment,base,FMath::SmoothStep(-.2,.89,bank));
    }
};
Field Cover(Point p,const Storm& s){
    double x=p.x,y=p.y;
    double track=fabs(y-2.45-1.6*sin(.62*(x+14))+.18*(x+12));
    if(s.bankStone<0 || s.ecology()) track=fabs(y-1.6*sin(.32*x)-.08*x);
    double patch=FMath::Clamp(.52+.18*cos(1.21*x+y)+.17*sin(1.1*y-.5*x)+.066*sin(4.7*x-2*y),0.,1.);
    double wear=(1-FMath::SmoothStep(.23,.89,track+.31*(patch-.5)))*FMath::SmoothStep(-16.,-14.,x);
    if(s.bankStone<0 || s.ecology()) wear=FMath::Max(wear,1.-FMath::SmoothStep(1.6,3.8,hypot(x,y)));
    for(const auto& resident:s.people){
        // A route worn into the approach, with an irregular margin around delivered timber.
        double dx=x-resident.site.x, dy=y-resident.site.y;
        if(fabs(dx)>3 || fabs(dy)>3) continue;
        double edge=hypot(dx*.8,dy*1.16)+.54*(patch-.5);
        double traffic=resident.work || resident.wood?.87:.24;
        wear=FMath::Max(wear,traffic*(1-FMath::SmoothStep(.85,2.12,edge)));
    }
    return {(.38+.62*patch)*(1-wear),wear,patch};
}
}

UInstancedStaticMeshComponent* AGrove::PlantBatch(const TCHAR* id,const TCHAR* asset){
    auto* batch=NewObject<UInstancedStaticMeshComponent>(this);
    batch->SetupAttachment(GetRootComponent());
    bool river=FCString::Strcmp(id,asset)==0 && (FString(id).Contains(TEXT("Birch")) ||
        FString(id).Contains(TEXT("Willow")) || FString(id)==TEXT("Fungi") || FString(id)==TEXT("Herbs"));
    static const auto distanceMeshes=[](){
        TArray<FString> names;
        GConfig->GetArray(TEXT("Genisis.Rendering"),TEXT("DistanceMesh"),names,GGameIni);
        return names;
    }();
    if(river || distanceMeshes.Contains(asset)){
        const TCHAR* folder=river?TEXT("Ecology"):TEXT("Distance");
        batch->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,
            *FString::Printf(TEXT("/Game/Art/%s/%s.%s"),folder,asset,asset)));
    }else batch->SetStaticMesh(LakeArt::Asset<UStaticMesh>(asset));
    // The historical character material must retain its published package path.
    // The pre-recovery scenery still references that path in its mesh slots.
    if(batch->GetMaterial(0)==LakeArt::Asset<UMaterialInterface>(TEXT("M_Paint")))
        batch->SetMaterial(0,LakeArt::Asset<UMaterialInterface>(TEXT("M_WoodPaint")));
    batch->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    batch->ComponentTags.Add(TEXT("Scenery"));
    batch->RegisterComponent();
    Batches.Add(id,batch);
    return batch;
}

void AGrove::Shore(const Storm& s){
    using namespace LakeArt;
    FRandomStream r(s.seed+173);
    auto rand=[&](double lo,double hi){return double(r.FRandRange(float(lo),float(hi)));};
    bool swap=FParse::Param(FCommandLine::Get(),TEXT("LakeSwap"));
    auto* oak=Shoreline?PlantBatch(TEXT("OldOak"),swap?TEXT("Spruce"):TEXT("Oak")):nullptr;
    auto* pine=Shoreline?PlantBatch(TEXT("ShorePine"),TEXT("Spruce")):nullptr;
    auto* fern=PlantBatch(TEXT("Bracken"),TEXT("Fern"));
    auto* lupine=PlantBatch(TEXT("Pink"),TEXT("Lupine"));
    auto* daisy=PlantBatch(TEXT("Cream"),TEXT("Daisy"));
    auto* buttercup=PlantBatch(TEXT("Gold"),TEXT("Buttercup"));
    auto* sedge=PlantBatch(TEXT("Shore"),TEXT("Sedge"));
    auto* grass=PlantBatch(TEXT("Blade"),TEXT("Tuft"));
    auto* spray=PlantBatch(TEXT("Cluster"),TEXT("Spray"));
    grass->ComponentTags.Add(TEXT("Blade"));
    spray->ComponentTags.Add(TEXT("Spray"));
    for(auto* batch:{grass,spray}){
        auto* mat=batch->CreateDynamicMaterialInstance(0);
        mat->SetScalarParameterValue(TEXT("FadeStart"),batch==grass?2400:4600);
        mat->SetScalarParameterValue(TEXT("FadeEnd"),batch==grass?FineEnd:ClusterEnd);
        batch->SetCastShadow(false);
    }
    auto* pebble=PlantBatch(TEXT("Shale"),TEXT("Scree"));
    auto* crag=PlantBatch(TEXT("Bank"),TEXT("Ledge"));
    auto put=[&](auto* mesh,Point p,double scale){
        auto pose=At(Ground(p),rand(0,360),scale);
        IndexScatter(mesh,mesh->AddInstance(pose),pose);
    };
    if(Shoreline) for(int k=0;k<2;k++){
        auto* batch=k?pine:oak;
        auto t=At(Ground(s.trees[k].pos),k?31:65,k?1.12:1.23);
        int slot=batch->AddInstance(t);
        Trees.Add({batch,slot,t});
        batch->ComponentTags.Add(TEXT("Landmark"));
        Targets.trunks.Add({Picking::Subject::Timber,k},{batch,slot});
    }
    for(int j=0;j<90;j++){
        Point p=Map.lakeEdge(j*2.4,rand(.99,1.2));
        if(j%5==1) put(crag,p,rand(.21,.56));
        else put(sedge,p,rand(.54,1.15));
    }
    // Continue the bank into the shallows, down to the last submerged stones.
    for(int j=0;j<216;j++){
        Point p=Map.lakeEdge(j*2.4,rand(.57,1.04));
        double waterline=Map.lakeBank(p);
        if(waterline>-.43 && j%5==1) put(sedge,p,rand(.67,1.2));
        else if(j%17==0) put(crag,p,rand(.34,.77));
        else put(pebble,p,rand(.26,1.04));
    }
    if(Shoreline) for(int j=0;j<16;j++){
        Point p{-14.7+rand(-1,1),-1.15+rand(-.7,1.1)};
        put(j%3==0?crag:fern,p,rand(.38,.93));
    }
    // Both density tiers sample the same field as the meadow. Their fades overlap.
    TArray<FTransform> nearGrass,farGrass;
    const Point focus=Shoreline?Lakeside::Meeting:Point{};
    int count=Levels[Options.Foliage].GrassSamples;
    for(int j=0;j<count;j++){
        // Taper the footprint instead of leaving a sharp square at the camp boundary.
        double radius=j<count*.55?9:22;
        Point p{focus.x+rand(-radius,radius),focus.y+rand(-radius,radius)};
        if(Map.lakeBank(p)<.22) continue;
        auto field=Cover(p,s);
        if(field.trail>.48 && j%13==0) put(pebble,p,rand(.08,.27));
        double density=1.-FMath::SmoothStep(13.,22.,p.distance(focus));
        if(rand(0,1)>field.grass*density) continue;
        auto t=At(Ground(p),rand(0,360),rand(.39,1.)*field.grass+.22);
        if(j%3) nearGrass.Add(t); else farGrass.Add(t);
        if(field.grass>.61 && p.distance(focus)>1.3){
            double light=.5+.24*sin(.76*p.x+.51*p.y)+.24*cos(.93*p.y-.32*p.x);
            if(j%11==1 && light>.41) put(light>.67?buttercup:daisy,p,rand(.56,1.07));
            if(j%30==0 && light>.31) put(lupine,p,rand(.51,1.13));
            if(j%16==0 && (light<.58 || Map.lakeBank(p)<1.9)) put(fern,p,rand(.41,.98));
        }
    }
    if(Shoreline) for(auto p:std::array<Point,6>{{{-13.95,3.8},{-11.12,3.42},{-11.34,4.32},{-13.31,4.55},{-12.14,2.02},{-13.98,2.91}}}){
        put(daisy,p,.81);
        for(int j=0;j<7;j++) put(grass,{p.x+rand(-.22,.22),p.y+rand(-.2,.2)},rand(.48,.91));
    }
    // Seed colonies along the cool side of live trees, leaving sites and footpaths open.
    for(const auto& tree:s.trees){
        if(tree.pos.distance(focus)>22 || tree.pos.distance(focus)<3) continue;
        for(int i=0;i<((Effects&Undergrowth)?24:7);++i){
            double a=rand(0,2*PI),radius=rand(.67,2.38);
            Point p{tree.pos.x+radius*cos(a),tree.pos.y+radius*sin(a)};
            if(Map.lakeBank(p)<.22 || Cover(p,s).trail>.32) continue;
            if(i%8==0) put(Batches[TEXT("Bush")],p,rand(.43,1.04));
            else if(i%3==0) put(crag,p,rand(.13,.41));
            else put(fern,p,rand(.37,1.13));
        }
    }
    // Keep a coarser grid for flowers than for grass to limit component count.
    // Share meshes and their fade material. Slots stay with their owning batch
    // through lot clearing and restoration, even while the batch is hidden.
    TMap<UInstancedStaticMeshComponent*,TMap<FIntPoint,UInstancedStaticMeshComponent*>> patches;
    auto patchFor=[&](UInstancedStaticMeshComponent* source,Point p){
        if(source==sedge || source==Batches[TEXT("Bush")]) return source;
        const int span=source==spray?2:4;
        FIntPoint cell(Storm::resourceCell(p.x/span),Storm::resourceCell(p.y/span));
        auto& batch=patches.FindOrAdd(source).FindOrAdd(cell);
        if(!batch){
            batch=NewObject<UInstancedStaticMeshComponent>(this);
            batch->SetupAttachment(GetRootComponent());
            batch->SetStaticMesh(source->GetStaticMesh());
            batch->SetMaterial(0,source->GetMaterial(0));
            batch->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            batch->ComponentTags=source->ComponentTags;
            batch->SetCastShadow(source->CastShadow);
            batch->RegisterComponent();
            const auto extent=source->GetStaticMesh()->GetBounds().BoxExtent;
            Colonies.Add({batch,2.*extent.Size()*1.35,source==spray?double(ClusterEnd):0.});
        }
        return batch;
    };
    // Continue in colonies outside camp. This stream never moves a landmark.
    if(s.ecology()){
        // Only decorative colonies share this visibility rule. Record the largest
        // possible footprint once, including the upper scale of the placement stream.
        for(auto* mesh:{fern,daisy,lupine,buttercup}){
            const auto extent=mesh->GetStaticMesh()->GetBounds().BoxExtent;
            Colonies.Add({mesh,2.*extent.Size()*1.35});
        }
        FRandomStream colonies(s.seed+724);
        for(int j=0;j<6200;++j){
            Point p{colonies.FRandRange(-495.f,495.f),colonies.FRandRange(-495.f,495.f)};
            if(p.distance({})<33 || !s.dryTreeSite(p)) continue;
            auto g=s.assessGround(p);
            if(g.habitat==Habitat::Upland && g.stone>.76) continue;
            auto* form=g.habitat==Habitat::Woodland?fern:g.habitat==Habitat::Shore?sedge:
                g.planting>.52?(j%2?daisy:lupine):j%7?buttercup:Batches[TEXT("Bush")];
            int colonySize=2+int(5*g.fertility);
            for(int k=0;k<colonySize;++k){
                double a=k*2.4+j;
                Point q{p.x+.66*k*cos(a),p.y+.66*k*sin(a)};
                if(!s.reachable(q)) continue;
                if(k<2) put(patchFor(form,q),q,rand(.65,1.35));
                else if(Effects&Undergrowth) farGrass.Add(At(Ground(q),a*57,rand(.75,1.44)));
            }
        }
    }
    auto meadow=[&](auto* mesh,const TArray<FTransform>& poses){
        int first=mesh->GetInstanceCount();
        mesh->AddInstances(poses,false);
        for(int i=0;i<poses.Num();++i) IndexScatter(mesh,first+i,poses[i]);
    };
    meadow(grass,nearGrass);
    if(!s.ecology()) meadow(spray,farGrass);
    else {
        TMap<UInstancedStaticMeshComponent*,TArray<FTransform>> patchesOfGrass;
        for(const auto& pose:farGrass){
            const auto v=pose.GetLocation();
            patchesOfGrass.FindOrAdd(patchFor(spray,{v.Y*.01,-v.X*.01})).Add(pose);
        }
        for(auto& patch:patchesOfGrass) meadow(patch.Key,patch.Value);
    }
    if(!Shoreline && !s.ecology()) return;
    PlantBatch(TEXT("Shelf"),TEXT("Ledge"));
    PlantBatch(TEXT("Loose"),TEXT("Scree"));
    for(auto key:{"Shelf","Loose"}) Batches[FName(key)]->ComponentTags.Add(TEXT("Landmark"));
    if(!Shoreline) return;
    PlantBatch(TEXT("Markers"),TEXT("Stake"));
    PlantBatch(TEXT("Delivered"),TEXT("Log"));
    for(auto key:{"Markers","Delivered"}) Batches[FName(key)]->ComponentTags.Add(TEXT("Landmark"));
    Shape cord;
    auto site=s.people[0].site;
    auto corner=[&](int i){return Ground({site.x+(i%4==0||i%4==3?-1.65:1.65),site.y+(i%4<2?-1.25:1.25)});};
    for(int j=0;j<4;j++){
        V a=corner(j),b=corner(j+1);
        for(int k=0;k<6;k++){
            auto knot=[&](double t){return a+(b-a)*t+V(0,0,40-6*sin(PI*t));};
            cord.Beam(knot(k/6.),knot((k+1)/6.),1.25,0xe6b069,6);
        }
        Batches[TEXT("Markers")]->AddInstance(At(a,45));
    }
    Batches.Add(TEXT("Rope"),cord.Bake(this,0,Surface()));
    Batches[TEXT("Rope")]->AddInstance(FTransform::Identity);
}

void AGrove::Supplies(const Storm& s){
    if(Shoreline){
        auto& owner=s.people.front();
        for(FName key:{FName("Rope"),FName("Markers")}) Batches[key]->SetVisibility(!owner.work && owner.wood>0);
        int available=FMath::Max(0,owner.wood-owner.work/30);
        auto* logs=Batches[TEXT("Delivered")];
        if(available!=logs->GetInstanceCount()){
            logs->ClearInstances();
            for(int j=0;j<available;j++){
                Point p{owner.site.x-2.25+.065*sin(j*12.3),owner.site.y+1.81+(j%3)*.267+(j>=3?.135:0)};
                logs->AddInstance(At(Ground(p)+V(0,0,j/3*23),j*.32-.65));
            }
        }
    }
    if(LastBank==s.bankStone && LastLoose==s.looseCount()) return;
    LastLoose=s.looseCount();
    LastBank=s.bankStone;
    auto* ledge=Batches[TEXT("Shelf")];
    auto* loose=Batches[TEXT("Loose")];
    ledge->ClearInstances(); loose->ClearInstances();
    auto p=s.resources[Storm::StoneNode];
    int stock=s.bankStone-s.looseCount();
    for(int k=0;k<Storm::Shelves && stock>k*Storm::ShelfUnits;k++){
        Point spot{p.x+.41*k,p.y+.69-k*.72};
        ledge->AddInstance(At(Ground(spot),74+17*k,.82+k*.22));
    }
    for(int j=0;j<s.looseCount();j++){
        Point rock{p.x-1.08+.21*sin(j*4.),p.y+.65-j*.38};
        loose->AddInstance(At(Ground(rock),j*74.,.79+j*.07));
    }
}
