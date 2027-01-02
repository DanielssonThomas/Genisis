#include "Grove.h"
#include "Environment/GroundCover.h"
#include "Misc/ConfigCacheIni.h"
#include "Release/FieldTrial.h"
#include "Lakeside/Scenario.h"
#include "Woodland.h"
#include "Components/PointLightComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "SettlerPalette.h"
#include "Garments.h"
#include "Engine/World.h"
#include "Engine/AssetManager.h"
#include "Engine/StreamableManager.h"
#include "GameFramework/PlayerController.h"
#include "Camera/PlayerCameraManager.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/StaticMesh.h"
#include "Engine/DirectionalLight.h"
#include "EngineUtils.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Texture2D.h"
#include "TextureResource.h"

using namespace Meadow;
using namespace Clearing;
#include "Environment/Orchard.h"

AGrove::AGrove(){
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Clearing")));
}

static V WorldPoint(Point p,double height){
    return {-p.y*100,p.x*100,height};
}

double AGrove::Height(double x,double y) const {
    double hills=Map.relief(x,y);
    if(!Map.terrainVersion && Natural && !ReviewRelief){
        // Attenuate the short axial ripples before transitioning to four-metre cells.
        double farField=FMath::SmoothStep(26.,50.,hypot(x,y));
        hills-=farField*(sin(x*.14)*65+cos(y*.16)*72+sin((x+y)*.32)*23);
    }
    if(Detail>=2) hills+=(3.8*sin(x*.93+y*.43)*cos(y*.74-x*.19)+2.1*sin(x*1.35-y*.62))*
        (1-FMath::SmoothStep(26.,36.,hypot(x,y)));
    if(Shoreline) hills=FMath::Lerp(30.+2.8*sin(x*1.1+y)*cos(y*1.7),hills,FMath::SmoothStep(6.,14.,Point{x,y}.distance(Lakeside::Meeting)));
    double river=fabs(y-Map.channel(x));
    if(Map.continental()){
        auto t=Map.terrain();
        river=t.riverDistance(x,y);
        if(t.ocean(x,y)) return hills;
    }
    if(Map.terrainVersion){
        double depth=Map.ford(x)?24.:114.;
        hills-=depth*(1-FMath::SmoothStep(1.7,5.6,river));
    } else if(!Map.ford(x)) hills-=FMath::SmoothStep(0.,3.8,4.-river)*180;
    if(Map.low({x,y})) hills-=32;
    double shore=Map.lakeBank({x,y});
    return FMath::Lerp(FMath::Clamp(shore*52.,-105.,38.),hills,FMath::SmoothStep(1.,9.,shore));
}

V AGrove::Ground(Point p) const {return WorldPoint(p,Height(p.x,p.y));}

#include "Lakeside/Playback.inl"
#include "Lakeside/Carriers.inl"
#include "Motion/Quadruped.inl"
#include "Motion/Wildlife.inl"
#include "Environment/WildlifeLoad.inl"
#include "Lakeside/Shore.inl"
#include "Environment/Surface.inl"
#include "Environment/Vista.inl"
#include "Construction/Architecture.inl"
#include "Interiors/EntrancePose.inl"

void AGrove::SurveyGround(){
    // The terrain and river have their own batches outside this registry.
    for(const auto& item:Batches) item.Value->SetVisibility(false);
    for(auto group:Colonies) group.Plants->SetVisibility(false);
    Colonies.Reset();
}
void AGrove::Landscape(const Storm& S){
    TRACE_CPUPROFILER_EVENT_SCOPE(CampLandscape);
    Shoreline=!S.ecology() && S.bankStone>=0 && S.size()==2;
    Natural=S.fireside || Shoreline;
    const Point focus=Shoreline?Lakeside::Meeting:Point{};
    ReviewRelief=Shoreline && FParse::Param(FCommandLine::Get(),TEXT("LakeRelief"));
    Map=S;
    FRandomStream random(S.seed+157);
    SurfaceMesh(S,focus);
    Shape river;
    if(S.continental()){
        const auto terrain=S.terrain();
        const int half=S.mapRadius();
        auto sea=[&](double x,double y){return WorldPoint({x,y},Terrain::seaLevel);};
        river.Quad(sea(-half,-half),sea(half,-half),sea(half,half),sea(-half,half),0x226681);
        for(int x=Terrain::source;x<Terrain::mouth;++x){
            auto ribbon=[&](bool feeder){
                auto bank=[&](double east,double side){
                    double south=feeder?terrain.tributary(east):terrain.channel(east);
                    return WorldPoint({east,south+side*5.7},terrain.surface(east)+(feeder?.5:0.));
                };
                river.Quad(bank(x,-1),bank(x+1,-1),bank(x+1,1),bank(x,1),S.ford(x)?0x9dcebb:0x378996);
            };
            ribbon(false);
            if(x<Terrain::confluence) ribbon(true);
        }
    } else for(int x=-500;x<500;x++){
        auto bankPoint=[&](double east,double side){
            if(S.terrainVersion){
                double south=S.channel(east)+side*5.7;
                return V(-100*south,100*east,S.terrain().surface(east));
            }
            double south=S.channel(east)+side*(S.ford(east)?1.2:3.);
            return V(-100*south,100*east,S.relief(east,south)-(S.ford(east)?-5:31));
        };
        river.Quad(bankPoint(x,-1),bankPoint(x+1,-1),bankPoint(x+1,1),bankPoint(x,1),S.ford(x)?0x9dcebb:0x378996);
    }
    auto addWater=[&](Shape& surface){
        auto* batch=surface.Bake(this,0,Natural?TEXT("/Game/Art/Lakeside/M_Water.M_Water"):Surface(true));
        if(!Natural && (Effects&Reflections)){
            if(!Water) Water=batch->CreateDynamicMaterialInstance(0);
            else batch->SetMaterial(0,Water);
        }
        batch->SetCastShadow(false);
        batch->AddInstance(FTransform::Identity);
        return batch;
    };
    addWater(river);
    Shape lake;
    const V center=WorldPoint(Map.lakeCenter(),1);
    auto edge=[&](int i,double scale){
        return WorldPoint(Map.lakeEdge(i*PI/48,scale),1);
    };
    for(int i=0;i<96;i++){
        if(Detail>=2){
            V a=edge(i,.75),b=edge(i+1,.75),c=edge(i,1.08),d=edge(i+1,1.08);
            lake.Face(center,a,b,0x105066,1,0x167983,0x167983);
            lake.Face(a,c,d,0x167983,1,0x55af93,0x55af93);
            lake.Face(a,d,b,0x167983,1,0x55af93,0x167983);
        } else {
            lake.Face(center,edge(i,.78),edge(i+1,.78),0x389da9);
            lake.Quad(edge(i,.78),edge(i,1.08),edge(i+1,1.08),edge(i+1,.78),0x64c6bc);
        }
        if(i%3==0){
            V a=edge(i,random.FRandRange(.15,.92))+V(0,0,2);
            double length=random.FRandRange(18,68);
            if(!Natural && Detail<2 && !(Effects&Reflections)) lake.Beam(a,a+V(0,length,0),1.6,0xc0ebe1,4);
        }
    }
    auto* intake=addWater(lake);
    Targets.sources[0].Add({intake,0});
    auto scatter=[&](FName id,Shape& shape,int cull=13000,Shape* close=nullptr,bool foliage=false){
        const TCHAR* material=foliage && Detail>=2?TEXT("/Game/Art/Canopy.Canopy"):Surface();
        auto* batch=close?close->Bake(this,cull,material,&shape):shape.Bake(this,cull,material);
        if(cull<13000) batch->ComponentTags.Add(TEXT("SmallScenery"));
        Batches.Add(id,batch);
        return batch;
    };
    Shape granite;
    granite.Crown({0,0,24},{72,56,65},0x99978c,6);
    granite.Crown({27,42,19},{42,39,41},0xc5bca4,5);
    Shape stone,shrub,blades,branch;
    if(Detail>=2){
        Woodland::Stone(stone);
        Woodland::Shrub(shrub);
        for(int j=0;j<14;j++){
            double a=2.4*j;
            Woodland::Blade(blades,Woodland::Radial(a,j*2.3,-4),Woodland::Radial(a,8+j,19+10*cos(a)),2.9,
                j%2?0x91b540:0x639539);
        }
        Woodland::Timber(branch,76,9);
        branch.Beam({0,14,0},{22,32,14},6,0x67452b,7,.62);
        branch.Beam({22,32,14},{43,40,18},4,0x795133,6,.35);
    }
    auto* rocks=Natural?PlantBatch(TEXT("Granite"),TEXT("Ledge")):
        scatter(TEXT("Granite"),granite,13000,Detail>=2?&stone:nullptr);
    Shape scrub;
    scrub.Crown({0,0,29},{64,54,49},0x578b42);
    scrub.Crown({17,-35,31},{36,36,37},0x83a840);
    auto* bushes=Natural?PlantBatch(TEXT("Bush"),TEXT("Thicket")):
        scatter(TEXT("Bush"),scrub,13000,Detail>=2?&shrub:nullptr,true);
    Shape flowers;
    for(int j=0;j<9;j++){
        V base(random.FRandRange(-34,34),random.FRandRange(-32,32),-5);
        V tip=base+V(random.FRandRange(-12,12),6,random.FRandRange(20,46));
        flowers.Beam(base,tip,3,0x69923d,3,.18);
        if(Detail>=2 && j%3==0){
            for(int leaf=0;leaf<Detail+3;leaf++){
                double angle=leaf*2*PI/(Detail+3);
                flowers.Crown(tip+V(5*cos(angle),5*sin(angle),0),{4,4,2},j==3?0xffb937:0xfff3db,5);
            }
            flowers.Crown(tip+V(0,0,2),{3,3,3},0xe49429,5);
        } else if(j%3==0) flowers.Crown(tip,{6,6,5},j==3?0xffae38:0xfff0cc,4);
    }
    auto* bloom=Natural?PlantBatch(TEXT("Flowers"),TEXT("Buttercup")):scatter(TEXT("Flowers"),flowers,6800,nullptr,true);
    Shape grass;
    for(int j=0;j<8;j++){
        V base(random.FRandRange(-35,35),random.FRandRange(-30,30),-6);
        V tip=base+V(random.FRandRange(-18,18),6,random.FRandRange(19,41));
        if(j<5+Detail) grass.Beam(base,tip,3.8,j%2?0x779947:0xa8c65c,3,0);
        if(Detail>=2) grass.Beam(base,base+(tip-base)*.57+V(-9,8,0),2.7,0x91b855,3,0);
    }
    auto* tufts=Natural?PlantBatch(TEXT("Grass"),TEXT("Spray")):scatter(TEXT("Grass"),grass,5200,Detail>=2?&blades:nullptr,true);
    Shape log;
    log.Beam({0,-82,9},{0,82,9},10,0x82462b);
    log.Beam({0,22,10},{37,46,22},5,0xa46b3c);
    auto* twigs=Natural?PlantBatch(TEXT("Twigs"),TEXT("Log")):scatter(TEXT("Twigs"),log,8500,Detail>=2?&branch:nullptr);
    TArray<UInstancedStaticMeshComponent*> forest;
    const int palette[]={0x347956,0x467c53,0x6da347,0x98b941,0x4e944f,0xb6c74a};
    for(int k=0;k<6;k++){
        if(Natural){
            forest.Add(PlantBatch(*FString::Printf(TEXT("Tree%d"),k),k<2?TEXT("Fir"):TEXT("Copse")));
            continue;
        }
        Shape tree;
        if(Detail>=2){
            Shape rich;
            Woodland::Tree(tree,k,false,false);
            Woodland::Tree(rich,k,true,Detail==3);
            forest.Add(scatter(*FString::Printf(TEXT("Tree%d"),k),tree,19500,&rich,true));
            continue;
        }
        tree.Beam({0,0,-36},{0,0,350},23,0x71442d,7,.55);
        if(k<2){
            for(int j=0;j<3;j++)
                tree.Beam({0,0,132.+103*j},{0,0,398.+94*j},149-25*j,palette[k]+j*0x0b1006,8,0);
        } else {
            for(int j=0;j<3;j++){
                double t=j*2.094;
                V tip(76*cos(t),76*sin(t),305.+j*23);
                tree.Beam({0,0,150},tip,12,0x774832,5,.65);
                tree.Crown(tip,{117,106,130},palette[k],7);
            }
            tree.Crown({5,5,423},{142,135,139},palette[k]+0x100b04,8);
        }
        forest.Add(scatter(*FString::Printf(TEXT("Tree%d"),k),tree,19500));
    }
    if(Natural && S.ecology()){
        for(auto name:{TEXT("SilverBirch"),TEXT("RiverWillow"),TEXT("BirchGrove"),TEXT("WillowGrove")})
            forest.Add(PlantBatch(name,name));
        for(auto name:{TEXT("Herbs"),TEXT("Fungi")}){
            auto* patch=PlantBatch(name,name);
            patch->ComponentTags.Add(TEXT("Landmark"));
            patch->AddInstance(At(Ground(S.productSite(name==FString(TEXT("Herbs"))?Herbs:Fungi))));
        }
    }
    auto* fringe=Natural?PlantBatch(TEXT("Fringe"),TEXT("Spruce")):nullptr;
    auto* fringeOak=Natural?PlantBatch(TEXT("FringeOak"),TEXT("Oak")):nullptr;
    bool solidTrees=false;
    int supply=-1,stand=-1;
    auto place=[&](UInstancedStaticMeshComponent* batch,Point p,double scale){
        if(Shoreline && !solidTrees && supply<0 && p.distance(Lakeside::Meeting)<9.7) return;
        if(Shoreline && solidTrees && (p.distance(S.trees[0].pos)<.01 || p.distance(S.trees[1].pos)<.01)) return;
        if(forest.Contains(batch)){
            if(!S.dryTreeSite(p)) return;
            if(S.fireside && !solidTrees) return;
            if(!S.fireside) for(auto& settler:S.people) if(settler.site.distance(p)<3.35) return;
            if(p.distance({0,0})<4.2) return;
        }
        bool canopy=forest.Contains(batch);
        if(Natural && canopy && forest.IndexOfByKey(batch)<6 && p.distance(focus)<(Detail>=2?19:12)){
            batch=forest.IndexOfByKey(batch)<(S.ecology()?2:3)?fringe:fringeOak;
            if(!S.ecology() || stand<0) scale*=.75+.13*cos(p.x*3.1-p.y*1.6);
        }
        FTransform pose=At(Ground(p),random.FRand()*360,scale);
        int32 id=batch->AddInstance(pose);
        if(supply>=0){
            batch->ComponentTags.AddUnique(TEXT("Landmark"));
            Targets.sources[supply].Add({batch,id});
        }
        if(canopy && solidTrees){
            if(stand>=0){
                Targets.trunks.Add({Picking::Subject::Timber,stand},{batch,id});
                if(S.ecology()) StandCanopies.Add(stand,Trees.Num());
            }
            else {
                int index=Targets.woods.Add({{batch,id},p});
                Targets.woodId.Add(Picking::Scene::coordinate(p),index);
            }
        }
        if(canopy) Trees.Add({batch,id,pose});
        else if(supply<0){
            int shrub=batch==bushes?Trees.Add({batch,id,pose,true}):INDEX_NONE;
            IndexScatter(batch,id,pose,shrub);
        }
    };
    // Group crowns at the edges of the clearing; leave the central routes readable.
    for(Point centerPoint:std::array<Point,9>{{{-14,-8},{-7.5,-9},{-.5,-8.8},{6.5,-8.8},{14,-7},{-14,10},{-8,12},{2,12},{14,11}}}){
        for(int j=0;j<5;j++){
            Point spot{centerPoint.x+random.FRandRange(-1.6,1.6),centerPoint.y+random.FRandRange(-1.3,1.3)};
            if(Map.lakeBank(spot)<1.5) continue;
            if(j<2) place(forest[random.RandRange(0,5)],spot,random.FRandRange(.59,1.02));
            else place(bushes,spot,random.FRandRange(.8,1.4));
        }
    }
    Shape reeds;
    for(int side=-3;side<=3;side++){
        if(Detail>=2){
            double angle=2.4*side;
            V root=Woodland::Radial(angle,10+abs(side)*6,-12);
            V head=root+Woodland::Radial(angle,7+side,79+14*sin(angle));
            reeds.Beam(root,head,1.7,0x709445,6,.68);
            reeds.Beam(head,head+Woodland::Radial(angle,2,15+side),2.6,0x803e1c,7,.82);
            for(double offset:{-.8,.75}) Woodland::Blade(reeds,root,Woodland::Radial(angle+offset,24,51+side*4),4,0x749635,4);
            continue;
        }
        V tip(side*11.,side*6.,77.+side*5);
        reeds.Beam({side*7.,0,-8},tip,4,0x829343,4,.4);
        reeds.Beam(tip,tip+V(0,0,20),4,0x975120,5);
    }
    auto* rushes=Natural?PlantBatch(TEXT("Reeds"),TEXT("Sedge")):scatter(TEXT("Reeds"),reeds,12500,nullptr,true);
    supply=3; place(rushes,S.resources[3],1); supply=-1;
    FRandomStream stands(S.seed+306);
    const float span=float(S.mapRadius());
    for(int j=0;j<8500;j++){
        Point a{random.FRandRange(-span,span),random.FRandRange(-span,span)};
        if(fabs(a.x)<100 && fabs(a.y)<100) continue;
        if(!S.reachable(a)) continue;
        switch(S.region(a)){
            case Ocean:case Coast:case Desert:case Tundra:break;
            case Ridge: place(rocks,a,random.FRandRange(1.3,5.));break;
            case Marsh: place(rushes,a,1.8);break;
            default:
                place(forest[j%6],a,random.FRandRange(.82,1.62));
                if(Natural){
                    double patch=sin(a.x*.053+a.y*.036)+cos(a.y*.123-.045*a.x)+.62*sin(a.x*.161-a.y*.082);
                    if(S.terrainVersion) patch=S.terrain().sample(a.x,a.y).canopy*2.7-1.;
                    int count=FMath::Clamp(int(3.+patch*4.),0,12);
                    for(int k=0;k<count;k++){
                        double angle=k*2.4, r=sqrt(k+1.)*4.1;
                        if(S.terrainVersion){
                            angle+=stands.FRandRange(-1.1,1.1);
                            r*=stands.FRandRange(.62,1.49);
                        }
                        Point sapling{a.x+cos(angle)*r,a.y+sin(angle)*r*.78};
                        if(S.region(sapling)!=Forest || !S.dryTreeSite(sapling)) continue;
                        if(S.terrainVersion && stands.FRand()>S.terrain().sample(sapling.x,sapling.y).canopy+.16) continue;
                        auto t=At(Ground(sapling),stands.FRandRange(0,360),stands.FRandRange(.84,1.68));
                        // Consume the same stream on every tier. Thin only decorative satellites.
                        if(k>=Levels[Options.Foliage].StandSamples) continue;
                        auto* cluster=forest[(j+k%3)%6];
                        Trees.Add({cluster,cluster->AddInstance(t),t});
                    }
                }
                break;
        }
    }
    for(int j=0;j<1000;j++){
        double x=S.continental()?random.FRandRange(float(Terrain::source),float(Terrain::mouth)):random.FRandRange(-500,500);
        if(!S.ford(x)) place(rushes,{x,S.channel(x)+(j%2?3.5:-3.5)},1.25);
    }
    for(int j=0;j<3100;j++){
        Point a{random.FRandRange(-128,128),random.FRandRange(-128,128)};
        if(Map.lakeBank(a)<1.5 || (fabs(a.x)<15 && fabs(a.y)<13)) continue;
        if(!S.reachable(a)) continue;
        if(S.region(a)==Ridge) place(rocks,a,random.FRandRange(1,2.7));
        else if(S.region(a)==Marsh && j%2) place(rushes,a,1.2);
        else place(forest[random.RandRange(0,5)],a,random.FRandRange(.62,1.56));
        if(j%3==0) place(bushes,{a.x+1.6,a.y+1.2},1.2);
    }
    for(int j=0;j<5500;j++){
        double r=j<1900?33:124;
        Point a{random.FRandRange(-r,r),random.FRandRange(-r,r)};
        if(Map.lakeBank(a)<.45 || (S.fireside && a.distance({})<4)) continue;
        bool inside=false;
        for(auto& settler:S.people) if(settler.site.distance(a)<2.4) inside=true;
        if(inside) continue;
        auto* batch=j%17==0?rocks:j%13==0?bushes:j%8==0?bloom:j%29==0?twigs:tufts;
        if(fabs(a.x)<15 && fabs(a.y-1.6*sin(.32*a.x)-.08*a.x)<1.2) continue;
        if(fabs(a.x)<15 && fabs(a.y)<13 && batch==rocks) continue;
        place(batch,a,random.FRandRange(.44,1.22));
    }
    auto model=[&](Wood type,int variant){
        return forest[type==Spruce?variant%2:type==Oak?2+variant%4:
            6+int(type==Willow)+2*(variant%2)];
    };
    for(int i=0;i<90;i++){
        solidTrees=true; stand=i;
        auto a=S.trees[i].pos;
        auto& tree=S.trees[i];
        if(tree.bearsFruit()){
            auto* stem=PlantBatch(*FString::Printf(TEXT("Stand%d"),i),
                *Orchard::path(tree.fruit,tree.standing()?TEXT(""):TEXT("Stump")));
            auto* crop=PlantBatch(*FString::Printf(TEXT("Crop%d"),i),*Orchard::path(tree.fruit,TEXT("Fruit")));
            const FTransform pose=At(Ground(a),random.FRand()*360,1.);
            const int32 slot=stem->AddInstance(pose);
            stem->ComponentTags.Add(TEXT("Landmark"));
            crop->ComponentTags.Add(TEXT("Landmark"));
            if(tree.ripe(S.time,Storm::yearSeconds)) crop->AddInstance(pose);
            Targets.trunks.Add({Picking::Subject::Timber,i},{stem,slot});
            StandCanopies.Add(i,Trees.Add({stem,slot,pose,false,false,!tree.standing()}));
        }else if(S.ecology() && Natural) place(model(tree.species,i),a,tree.scale());
        else place(forest[i%6],a,.92);
    }
    stand=-1;
    if(S.fireside){
        int kind=0;
        for(auto& item:S.woodland) for(auto point:item.second){
            auto* mesh=S.ecology()?model(S.speciesAt(point),kind):forest[kind%6];
            place(mesh,point,random.FRandRange(.7,1.35));
            ++kind;
        }
    }
    // These meshes already represent whole crowns. Camera height can exceed
    // every finite range, so only secondary dressing uses the scenery cutoff.
    for(auto* batch:forest) batch->ComponentTags.Add(TEXT("Landmark"));
    for(auto* batch:{rocks,fringe,fringeOak}) if(batch) batch->ComponentTags.Add(TEXT("Landmark"));
    solidTrees=false;
    for(int i=0;i<90;i++){
        auto a=edge(i,.99);
        double scale=random.FRandRange(.22,.78);
        if(Detail<2) place(rocks,{a.Y/100,-a.X/100},scale);
        else random.FRand(); // Keep the original scattering stream aligned.
    }
    if(Detail>=2 || (Effects&Undergrowth)){
        FRandomStream scatterSeed(S.seed+919);
        auto plant=[&](UInstancedStaticMeshComponent* batch,Point p,double size){
            if(Shoreline && p.distance(Lakeside::Meeting)<9.7) return;
            auto pose=At(Ground(p),scatterSeed.FRand()*360,size);
            IndexScatter(batch,batch->AddInstance(pose),pose);
        };
        if(Detail>=2) for(int j=0;j<13;j++){
            int start=scatterSeed.RandRange(0,95);
            for(int k=0;k<3+j%4;k++){
                V a=edge(start+k,scatterSeed.FRandRange(.94,1.12));
                Point p{a.Y*.01,-a.X*.01};
                plant(j%3==1?rushes:rocks,p,scatterSeed.FRandRange(.26,.86));
            }
        }
        if(Effects&Undergrowth){
            Shape lily;
            for(int j=0;j<11;j++){
                double a=.52*j;
                lily.Face({0,0,0},Woodland::Radial(a,14,1),Woodland::Radial(a+.52,14,1),0x579349);
            }
            auto* pads=scatter(TEXT("Lily"),lily,6800);
            for(int j:{12,39,66,79}) for(int k=0;k<8;k++){
                V point=edge(j+k/2,.83+.056*sin(2.4*k));
                pads->AddInstance(At(point+V(0,0,1.5),k*87,.78+.25*cos(k)));
            }
            Shape stump;
            stump.Beam({0,0,-12},{2,0,31},21,0x67432a,10,.78);
            stump.Beam({2,0,31},{2,0,32},14,0xd39856,10);
            stump.Beam({2,0,32},{2,0,32.5},9,0xac6c39,10);
            for(int n=0;n<5;n++) stump.Beam(Woodland::Radial(n*1.257,31,-5),{0,0,19},8,0x664028,5,.67);
            auto* stumps=scatter(TEXT("Stumps"),stump,7000);
            Shape fern;
            Woodland::Fern(fern);
            auto* fronds=Natural?PlantBatch(TEXT("Fern"),TEXT("Fern")):scatter(TEXT("Fern"),fern,5200,nullptr,true);
            for(int j=0;j<510;j++){
                Point patch{scatterSeed.FRandRange(-34,34),scatterSeed.FRandRange(-26,26)};
                if(j<110 && !Trees.IsEmpty()) {
                    auto v=Trees[scatterSeed.RandRange(0,Trees.Num()-1)].Pose.GetLocation();
                    patch={v.Y*.01,-v.X*.01};
                }
                if(j>=110 && j<158){
                    V v=edge(j*2,1.21);
                    patch={v.Y*.01,-v.X*.01};
                }
                if(patch.distance({})<3 || Map.lakeBank(patch)<.2) continue;
                if(fabs(patch.x)<16 && fabs(patch.y-1.6*sin(.32*patch.x)-.08*patch.x)<1.4) continue;
                if(std::any_of(S.people.begin(),S.people.end(),[&](const Person& p){return p.site.distance(patch)<2.9;})) continue;
                if(j%29==0 && patch.distance({})>15) plant(stumps,patch,.7+.21*cos(j));
                for(int n=0;n<(Detail==3?11:6);n++){
                    Point p{patch.x+scatterSeed.FRandRange(-1,1),patch.y+scatterSeed.FRandRange(-1,1)};
                    auto* batch=n==0?(j%3?fronds:bloom):n==1 && j%4==0?rocks:tufts;
                    plant(batch,p,scatterSeed.FRandRange(.45,1.15)*(batch==rocks?.2:1.));
                }
            }
        }
    }
    if(Natural) Shore(S);
    // Keep the original component slots for selection, lot clearing and harvest.
    // The follow camera only needs to search crowns within its 20 m safety margin.
    for(int i=0;i<Trees.Num();++i){
        const auto v=Trees[i].Pose.GetLocation();
        Stands.FindOrAdd({coverCell(v.X),coverCell(v.Y)}).Indices.Add(i);
    }
    Shape berries;
    for(int i=0;i<24;i++){
        double t=i*2.4;
        berries.Crown({56*cos(t),51*sin(t),45.+i%5*6},{7,7,8},0xe2373f,5);
    }
    auto* fruit=scatter(TEXT("Fruit"),berries);
    for(int i=-1;i<=1;i++){
        Point a=S.resources[1];
        a.x+=i*1.1;
        supply=1; place(bushes,a,1);
        place(fruit,a,1);
        a=S.resources[2];
        a.y+=i*.96;
        supply=2; if(!Shoreline && !(Natural && S.ecology())) place(rocks,a,1.3);
        a=S.resources[3];
        a.x+=i*.61;
        supply=3; place(rushes,a,1.15);
    }
}


// The last skin ring is also the first hair ring. Its edge clears both eyes
// and drops behind the ears, so there is no second scalp crossing the face.
static void SculptHead(Shape& body,int skin,int hair,int style,int sides){
    bool tied=style%2!=0;
    double width=tied?21.5:23;
    V chin(5,0,124),top(-3,0,180.+style%3*2);
    auto section=[&](int index){
        double t=index*2*PI/sides;
        double x=cos(t),y=sin(t);
        double fringe=151+12*FMath::Max(0.,x)-6*FMath::Max(0.,-x);
        if(tied) fringe+=x*3+y*3;
        else if(index%sides==1) fringe-=4;
        return std::array<V,5>{{
            {4+16*x,width*.68*y,131},
            {2+24*x,width*y,146},
            {1+25*x,(width+1)*y,fringe},
            {-1+28*x,(width+4)*y,fringe+6},
            {-3+21*x,(width-2)*y,173}
        }};
    };
    for(int j=0;j<sides;j++){
        auto a=section(j),b=section(j+1);
        body.Face(chin,b[0],a[0],skin);
        for(int k=0;k<4;k++)
            body.Quad(a[k],b[k],b[k+1],a[k+1],k<2?skin:hair);
        body.Face(a[4],b[4],top,hair);
    }
    body.Crown({-19,0,148},{11,width*.81,tied?22.:14.},hair,8);
    if(!tied){
        body.Crown({19,5,170},{11,16,10},hair,7);
        body.Crown({17,-12,169},{10,11,8},hair,6);
    } else {
        body.Crown({-20,0,177},{15,15,14},hair,8);
        body.Crown({-30,0,161},{14,14,15},hair,7);
        body.Beam({-32,0,149},{-33,0,154},10,0xb87742,8);
        body.Crown({-32,0,138},{10,11,17},hair,7);
    }
    for(int side:{-1,1}){
        body.Crown({-1,side*width,146},{5,4,7},skin,6);
        body.Beam({24.7,side*5.,157},{23,side*11.,157.5},.95,hair,5);
        body.Beam({22,side*8.,152},{25,side*8.,152},2.45,0x33231e,8);
        body.Beam({24.9,side*8.-.65,152.8},{25.3,side*8.-.65,152.8},.65,0xffebc6,5);
    }
    body.Crown({26,0,146},{3,2.4,3.2},skin,5);
    body.Beam({24, -2.6,141},{24,2.6,141},.72,0x854539,5);
}


void AGrove::Dress(int i,const Person& p){
    using namespace SettlerPalette;
    const int facets=Levels[Detail].Facets;
    const int style=p.style,flesh=skin[style%4],locks=hair[(style*3+style/4)%4];
    const auto& appearance=Family[i];
    const auto outfit=appearance.outfit(p.outfit);
    Wardrobe[i]=outfit;
    Shape body,arm;
    auto replace=[&](const TCHAR* part,Shape& shape,int count){
        if(&shape==&body && !Actors[i]) FitBody(shape,appearance.fit,appearance.youth);
        FName key(*FString::Printf(TEXT("%s%d"),part,i));
        if(auto* previous=Batches.FindRef(key)) previous->DestroyComponent();
        auto* mesh=shape.Bake(this,22000,Surface());
        Batches.Add(key,mesh);
        mesh->ComponentTags.Add(TEXT("Landmark"));
        mesh->SetCullDistances(0,0);
        for(int instance=0;instance<count;instance++) mesh->AddInstance(FTransform::Identity);
    };
    if(Detail==3){
        bool bare=outfit==Outfit::Unclothed,winter=outfit==Outfit::Winter;
        Shape forearm,thigh,shin,foot;
        Sculpt::Head(body,flesh,locks,style);
        Sculpt::Torso(body,flesh,cloth[style],winter,bare);
        Sculpt::Arms(arm,forearm,flesh,cloth[style],winter,bare);
        Sculpt::Legs(thigh,shin,foot,flesh,bare);
        replace(TEXT("Foot"),foot,2);
        replace(TEXT("Body"),body,1);
        replace(TEXT("Arms"),arm,2);
        replace(TEXT("Forearm"),forearm,2);
        replace(TEXT("Legs"),thigh,2);
        replace(TEXT("Shin"),shin,2);
        return;
    }
    if(outfit==Outfit::Unclothed){
        Shape leg;
        BareFigure(body,arm,leg,facets,flesh);
        replace(TEXT("Legs"),leg,2);
    } else {
        FName key(*FString::Printf(TEXT("Legs%d"),i));
        if(auto* previous=Batches.FindRef(key)){
            previous->DestroyComponent();
            Batches.Remove(key);
        }
    }
    if(outfit==Outfit::Winter) WinterCoat(body,arm,facets,cloth[style]);
    if(outfit==Outfit::Summer){
        if(Detail>=2) Tunic(body,facets,cloth[style]);
        else {
            // Shared waist rings keep the tunic, leather belt and hem concentric.
            body.Beam({0,0,63},{0,0,67},29,0x49332b,facets,.98);
            body.Beam({0,0,67},{0,0,86},28.5,cloth[style],facets,.81);
            body.Beam({0,0,84},{0,0,92},24.8,0x583929,facets);
            body.Beam({0,0,91},{0,0,114},23.5,cloth[style],facets,1.14);
            body.Beam({0,0,114},{0,0,122},26.8,cloth[style],facets,.68);
        }
        if(Detail) body.Beam({0,0,120},{0,0,126},19,0x354854,facets,.88);
        body.Crown({25,0,88},{2,6,4},0xdca55e,6);
        if(Detail){
            body.Crown({12,-22,82},{9,7,10},0x754626,7);
            body.Beam({12,-22,85},{12,-22,88},9,0x995d37,8);
            for(double side:{-1.,1.}){
                V shoulder(15,side*14,123),fold(25,side*10,115),pin(28,0,109);
                body.Beam(shoulder,fold,3,0x354854);
                body.Beam(fold,pin,3,0x354854);
            }
            body.Crown({30,0,109},{2,3,3},0xefbd65,8);
        }
        if(Detail>=2) Sleeve(arm,facets,cloth[style],flesh);
        else {
            if(Detail) arm.Crown({0,0,0},{11,11,10},cloth[style],facets);
            arm.Beam({0,0,Detail?0.:6.},{0,0,-23},11,cloth[style],facets,.85);
            if(Detail) arm.Beam({0,0,-20},{0,0,-24},9.8,0x354854,facets);
            arm.Beam({0,0,-23},{4,0,-48},8,flesh);
            arm.Crown({5,0,-49},{9,9,10},flesh,5);
        }
    }
    body.Beam({0,0,120},{0,0,133},12,flesh);
    if(Detail>=2) Portrait(body,flesh,locks,style,facets);
    else SculptHead(body,flesh,locks,style,facets);
    replace(TEXT("Body"),body,1);
    replace(TEXT("Arms"),arm,2);
}

#include "Atmosphere.inl"

void AGrove::Create(const Storm& S,Scenery Settings,int Features){
    Last.resize(S.size());
    From.resize(S.size());
    IndoorSpeakers.resize(S.size());
    Passages.resize(S.size());
    Wardrobe.resize(S.size());
    Actors.resize(S.size());
    Cords.resize(S.size());
    WinterMesh.resize(S.size());
    GrowthMesh.resize(S.size());
    Family.resize(S.size());
    const Motion::Visits visits(S);
    for(int i=0;i<S.size();++i) Family[i]=Motion::appearance(S,i,&visits);
    Alternate.resize(S.size());
    Heading.resize(S.size());
    Stride.resize(S.size());
    Gait.resize(S.size());
    Reach.resize(S.size());
    Knees.resize(S.size());
    Seat.resize(S.size());
    Flex.resize(S.size());
    Stage.resize(S.size());
    LotState.resize(S.size());
    LotOrigin.resize(S.size());
    Prepared.resize(S.size());
    BayPrepared.resize(S.size());
    BayOrigin.resize(S.size());
    Modules.resize(S.size());
    Entrances.resize(S.size());
    Movement.resize(S.size());
    TRACE_CPUPROFILER_EVENT_SCOPE(CampCreation);
    if(S.fireside) PrepareWildlife(S);
    Effects=Features;
    Options=Settings;
    Detail=Options.Geometry;
    const int facets=Levels[Detail].Facets;
    for(TActorIterator<AStaticMeshActor> it(GetWorld());it;++it) it->SetActorHiddenInGame(true);
    for(TActorIterator<ADirectionalLight> it(GetWorld());it;++it) it->SetActorHiddenInGame(true);
    const bool m1=FParse::Param(FCommandLine::Get(),TEXT("LakeM1Light"));
    auto light=[this,m1](FRotator rotation,float power,FLinearColor tint,bool shadow){
        auto* lamp=NewObject<UDirectionalLightComponent>(this);
        lamp->SetupAttachment(GetRootComponent());
        lamp->SetRelativeRotation(rotation);
        lamp->SetIntensity(power);
        lamp->SetLightColor(tint);
        lamp->SetCastShadows(shadow && (Effects&Shadows));
        lamp->ContactShadowLength=shadow && Options.Shadow>=2?(m1?.025f:.022f):0.f;
        lamp->ShadowSharpen=m1?.20f:.025f;
        lamp->ShadowBias=.21f;
        lamp->ShadowSlopeBias=.31f;
        lamp->DynamicShadowCascades=2+Options.Shadow;
        lamp->SetForwardShadingPriority(shadow?1:0);
        lamp->SetLightSourceAngle(Detail>=2?(m1?3.f:4.7f):2.f);
        lamp->DynamicShadowDistanceMovableLight=11000;
        lamp->RegisterComponent();
        return lamp;
    };
    Sun=light({-51,131,0},7,{1,.87f,.7f},true);
    Sky=light({-61,-46,0},1.6f,{.55f,.76f,1},false);
    if(m1){
        light({-19,32,0},.68f,{.57f,.74f,1},false);
        light({-28,-141,0},.58f,{.84f,.86f,1},false);
    }else{
        Rim=light({-14,32,0},1.06f,{.74f,.85f,1},false);
        Bounce=light({-18,-141,0},1.23f,{1,.86f,.69f},false);
    }
    Mist=NewObject<UExponentialHeightFogComponent>(this);
    Mist->SetupAttachment(GetRootComponent());
    Mist->SetFogInscatteringColor({.48f,.69f,.78f});
    Mist->SetStartDistance(2300);
    Mist->SetVolumetricFog((Effects&Atmosphere)!=0);
    Mist->SetVolumetricFogDistance(11500);
    Mist->SetVolumetricFogScatteringDistribution(.51f);
    Mist->SetVolumetricFogExtinctionScale(.72f);
    Mist->RegisterComponent();
    Landscape(S);
    if(S.fireside) PrepareVista(S);
    auto* screen=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Art/Selection.Selection"));
    if(ensure(screen)) Overlay=UMaterialInstanceDynamic::Create(screen,this);
    if(S.fireside){
        for(int kind:{Storm::Hare,Storm::Boar,Storm::Bear}){
            Shape animal,head,limb;
            int coat=kind==Storm::Hare?0xbd9167:kind==Storm::Boar?0x623b27:0x362a25;
            animal.Crown({0,0,42},{47,24,26},coat,facets);
            if(kind==Storm::Bear) animal.Crown({19,0,56},{28,27,24},coat,facets);
            if(kind==Storm::Hare) animal.Crown({-44,0,42},{10,9,10},0xf7e5cd,7);
            if(kind==Storm::Boar) animal.Crown({5,0,62},{32,12,12},0x43281e,8);
            head.Crown({38,0,54},{22,20,20},coat,7);
            head.Crown({56,0,48},{11,12,9},0x291e18,6);
            for(double side:{-1.,1.}){
                head.Crown({29,side*10,70},{6,5,kind==Storm::Hare?23.:8.},coat,6);
                head.Crown({49,side*15,58},{4,4,4},0x121419,5);
                if(kind==Storm::Boar) head.Beam({52,side*10,43},{65,side*16,60},3,0xffefcf);

            }
            limb.Beam({0,0,33},{0,0,0},9,coat);
            Batches.Add(*FString::Printf(TEXT("Fauna%d"),kind),animal.Bake(this,20000,Surface()));
            Batches.Add(*FString::Printf(TEXT("Snout%d"),kind),head.Bake(this,0,Surface()));
            Batches.Add(*FString::Printf(TEXT("Paws%d"),kind),limb.Bake(this,0,Surface()));
        }
    }
    auto addCarrier=[&](FName id,const FString& path){
        auto* carrier=NewObject<UInstancedStaticMeshComponent>(this);
        carrier->SetupAttachment(GetRootComponent());
        carrier->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,*path));
        carrier->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        carrier->RegisterComponent();
        Batches.Add(id,carrier);
    };
    addCarrier(TEXT("Load"),TEXT("/Game/Art/CarryingGear/Load.Load"));
    for(const auto& fit:CarryingArt::fits){
        const auto folder=FString::Printf(TEXT("/Game/Art/CarrierShells/%s/"),fit.folder);
        addCarrier(fit.basket,folder+TEXT("Basket.Basket"));
        addCarrier(fit.pack,folder+TEXT("Pack.Pack"));
    }
    if(Natural){
        LakeCast(S);
        PlantBatch(TEXT("HandStone"),TEXT("Scree"));
        Shape serving,cup;
        serving.Crown({0,0,2},{4,4,4},0xaa3433,7);
        serving.Crown({1,1,6},{2,3,1},0x57752f,5);
        cup.Beam({0,0,-4},{0,0,6},5,0xa87542,10,1.15);
        cup.Beam({0,0,6},{0,0,6.2},4.6,0x74ada9,10);
        Batches.Add(TEXT("Serving"),serving.Bake(this,0,Surface()));
        Batches.Add(TEXT("Cup"),cup.Bake(this,0,Surface()));
    }
    for(int i=0;i<S.size();i++) Dress(i,S.people[i]);
    if(S.fireside){
        Shape hearth,flames;
        for(int k=0;k<12;k++){
            double a=k*PI/6;
            hearth.Crown({59*cos(a),59*sin(a),8},{17,15,12},k%2?0x64615c:0x867869,6);
            if(k<6) hearth.Beam({45*cos(a*2),45*sin(a*2),9},{0,0,35},9,0x56372a,6);
            flames.Crown({19*cos(a),19*sin(a),30},{14,14,25.+k%4*7},k%2?0xff8024:0xffb226,5);
        }
        flames.Crown({0,0,46},{17,17,42},0xffdd64,6);
        // The communal cooking frame straddles the logs at the origin.
        for(int side:{-1,1}){
            double x=side*69.;
            hearth.Beam({x,-29,0},{x,0,94},4,0x684934,7);
            hearth.Beam({x,29,0},{x,0,94},4,0x684934,7);
        }
        hearth.Beam({-79,0,87},{79,0,87},4,0x97683c,8);
        hearth.Beam({0,0,87},{0,0,70},1.7,0x383531,7);
        hearth.Beam({0,0,52},{0,0,74},15,0x473b32,12,1.42);
        hearth.Beam({0,0,74},{0,0,75},19,0xc48141,12);
        auto* firepit=hearth.Bake(this,0,Surface());
        Batches.Add(TEXT("Hearth"),firepit);
        firepit->AddInstance(At(Ground({})));
        auto* fire=flames.Bake(this,0,TEXT("/Game/Art/Ember.Ember"));
        fire->SetCastShadow(false);
        if(Detail>=2 || S.ecology()){
            Glow=NewObject<UPointLightComponent>(this);
            Glow->SetupAttachment(GetRootComponent());
            Glow->SetRelativeLocation(Ground({})+V(0,0,85));
            Glow->SetLightColor(FLinearColor(1,.29f,.055f));
            Glow->SetAttenuationRadius(540);
            Glow->SetCastShadows(false);
            Glow->RegisterComponent();
        }
        if(Detail>=2){
            Shape spark,smoke;
            spark.Crown({},{1.4,1.4,3.8},0xffbd63,4);
            smoke.Crown({},{25,23,29},0x81796a,7);
            auto add=[&](FName name,Shape& shape,const TCHAR* material,int count){
                auto* batch=shape.Bake(this,0,material);
                batch->SetCastShadow(false);
                for(int n=0;n<count;n++) batch->AddInstance(FTransform::Identity);
                Batches.Add(name,batch);
            };
            add(TEXT("Sparks"),spark,TEXT("/Game/Art/Ember.Ember"),12);
            add(TEXT("Smoke"),smoke,TEXT("/Game/Art/Smoke.Smoke"),7);
        }
        Batches.Add(TEXT("Fire"),fire);
        fire->AddInstance(At(Ground({})));
    }
    if(Detail<3){
        Shape leg;
        if(Detail>=2) Boot(leg,facets);
        else {
            leg.Beam({0,0,0},{0,0,-51},11,0x423c39);
            leg.Beam({0,0,-46},{0,0,-64},12,0x72442c);
            leg.Beam({0,0,-60},{15,0,-60},9,0x583922);
        }
        Batches.Add(TEXT("Boots"),leg.Bake(this,22000,Surface()));
    }
    {
        // A torn russet cuff gives way to three overlapping turns of linen.
        // Both follow the same forearm socket on the cast and generated bodies.
        Shape mark,wrap;
        mark.Beam({0,0,-5},{0,0,5},1,0x923b28,12);
        mark.Beam({0,0,-2},{0,0,2},1.04,0xc66535,12);
        for(int k=-1;k<=1;++k)
            wrap.Beam({0,0,k*4.-2.4},{0,0,k*4.+2.4},1.03, k?0xeeddb1:0xfff6df,14,.96);
        wrap.Oval({0,-1.,0},{.4,.22,2.4},0xf9edce,10);
        Batches.Add(TEXT("Injury"),mark.Bake(this,0,Surface()));
        Batches.Add(TEXT("Dressing"),wrap.Bake(this,0,Surface()));
    }
    {
        Shape axe;
        axe.Beam({0,0,-13},{0,0,31},1.95,0x71412b,9,.86);
        axe.Beam({-4,0,26},{10,0,26},4.4,0x51585a,7,1.35);
        axe.Beam({9,0,26},{13,0,26},5.9,0x919999,7,.6);
        axe.Beam({0,0,18},{0,0,23},2.4,0xad8759,9);
        Batches.Add(TEXT("Axe"),axe.Bake(this,22000,Surface()));
    }
    Shape pole;
    if(Detail>=2) Woodland::Timber(pole,100,9);
    else pole.Beam({0,-100,0},{0,100,0},9,0x865030,7);
    for(int side:{-1,1}) pole.Beam({0,99.*side,0},{0,101.*side,0},8,0xe3b577);
    Batches.Add(TEXT("Pole"),pole.Bake(this,22000,Surface()));
    Shape timber;
    if(Detail>=2) Woodland::Timber(timber,100,8);
    else timber.Beam({0,-100,0},{0,100,0},8,0x925439,7);
    if(Natural) PlantBatch(TEXT("Stocks"),TEXT("Log"));
    else Batches.Add(TEXT("Stocks"),timber.Bake(this,10000,Surface()));
#if WITH_EDITOR
    if(auto* batch=Batches.FindRef(TEXT("Stocks"))) batch->ComponentTags.Add(TEXT("SurveyTimber"));
#endif
    for(auto key:{"Stocks","Boots","Axe","Pole","Fauna0","Fauna1","Fauna2"})
        if(auto* batch=Batches.FindRef(FName(key))) batch->ComponentTags.Add(TEXT("Landmark"));
    FRandomStream showers(S.seed);
    Shape inundation,puddles,wind;
    auto water=[&](int east,int south){
        double y=south*.25;
        return Ground({east*S.waterWidth(y)*.25,y})+V(0,0,16);
    };
    for(int y=-36;y<28;y++) for(int x=-4;x<4;x++){
        int colour=x==-4||x==3?0x689fa2:0x438997;
        if(y>-36) inundation.Face(water(x,y),water(x+1,y),water(x,y+1),colour);
        if(y<27) inundation.Face(water(x+1,y),water(x+1,y+1),water(x,y+1),colour);
        if(x==-1 && y%3==0){
            auto ripple=water(x,y)+V(0,0,4);
            inundation.Beam(ripple,ripple+V(0,27,0),1.2,0xa7c8c0,4);
        }
    }
    for(int j=0;j<58;j++){
        V center=Ground({showers.FRandRange(-14,14),showers.FRandRange(1,11)})+V(0,0,5);
        if(std::any_of(Trees.begin(),Trees.end(),[&](const Canopy& tree){return (tree.Pose.GetLocation()-center).Size2D()<105;})) continue;
        if(Detail>=2){
            auto rim=[&](int k){
                double a=k*PI/6;
                V v=center+Woodland::Radial(a+j,(34+14*sin(j))*(1+.2*cos(3*a+j)),0);
                v.Y=center.Y+(v.Y-center.Y)*(.64+.26*cos(j));
                v.Z=Height(v.Y*.01,-v.X*.01)+2.5;
                return v;
            };
            for(int k=0;k<12;k++) puddles.Face(center-V(0,0,2),rim(k),rim(k+1),0x526862,1,0x697341,0x697341);
        } else {
            puddles.Crown(center,{52,34,4},0x6f9696,7);
            puddles.Beam(center+V(0,0,5),center+V(0,24,5),1.2,0xa2c8ce);
        }
        wind.Beam(center+V(0,0,135),center+V(28,114,142),1.4,0xc2ded9);
    }
    auto layer=[&](FName key,Shape& shape){
        bool wet=key!=TEXT("Wind");
        auto* batch=shape.Bake(this,0,Surface(wet));
        if(wet && Water) batch->SetMaterial(0,Water);
        batch->AddInstance(FTransform::Identity);
        batch->SetCastShadow(false);
        Batches.Add(key,batch);
    };
    layer(TEXT("Flood"),inundation);
    layer(TEXT("Puddles"),puddles);
    layer(TEXT("Wind"),wind);
    Shape rain;
    FRandomStream random(32);
    for(int j=0;j<1450;j++){
        V a(random.FRandRange(-2600,2600),random.FRandRange(-2600,2600),random.FRandRange(0,2000));
        rain.Beam(a,a+V(-13,4,58),1.35,0xb6d6ee,3);
    }
    Batches.Add(TEXT("Rain"),rain.Bake(this));
}

static constexpr int Bark=0x73432a;
#include "Interiors/Floor.inl"

static void BuildShelter(Shape& house,int i,int phase,const Person& p,bool fine){
    int deck=p.house==Cabin?55:0;
    if(fine) house.BeamSides=10;
    for(int side:{-1,1}){
        double y=side*156.;
        house.Beam({-109,y,-25},{-109,y,228},12,Bark);
        if(phase>=2){
            house.Beam({106,y,-26},{106,y,94},11,Bark);
            house.Beam({-129,y,225},{135,y,69},10,0x9c5e33);
        }
        if(phase>=3){
            house.Beam({-110,y,107},{-38,y,173},8,0xb77b44);
            for(int j=0;j<4;j++) house.Beam({-109,y,189.+j*6},{-109,y,194.+j*6},14,0xe8c98a);
        }
    }
    house.Beam({-109,-182,207},{-109,182,207},12,Bark);
    if(phase>=3) for(int j=0;j<4;j++)
        house.Beam({106,-156,13.+j*19},{106,156,13.+j*19},11,0x945733);
    for(int k=0;k<phase-3;k++){
        for(int j=0;j<6;j++){
            double y=-171+k*120+j*20;
            int roof=p.styleRoof==1?0xa8623d:p.styleRoof==2?0x937943:j%2?0xc27b37:0xdb9d4c;
            if(fine){
                house.Board({-135,y,240},{143.+(j*7%5),y,75.-(j*7%5)*.59},10.2,6,roof);
                house.Board({-136,y,252},{-22,y,184.5},10.2,5,j%3?0xd8984e:0xe6ac60);
                for(double x:{-104.,112.})
                    house.Beam({x,y,166-x*.594},{x+1,y,169-x*.594},2,0x684433);
                continue;
            }
            house.Beam({-135,y,229},{142,y,66},16,roof,5);
            house.Beam({-124,y,238},{-22,y,181},15,0xe5ac54,5);
        }
    }
    if(phase>=4){
        for(int side:{-1,1}){
            double y=156.*side;
            house.Beam({-109,y,42},{100,y,42},7,Bark);
            for(int j=0;j<6;j++){
                double x=-75+j*33;
                house.Beam({x,y,-12},{x,y,53.+j*3},9,0xc48547,5);
            }
            house.Beam({-109,y,131},{-109,y,174},14,i%2?0xa9442c:0x317875,6);
            house.Beam({-99,y,9},{89,y,9},9,Bark);
        }

    }
    int trim=p.styleTrim%2?0xd46439:0x398993;
    int planks=p.styleWall%2?0x996244:0xb28050;

    if(phase>=4){
        for(int j=0;j<13;j++){
            double x=j*16-96;
            if(fine) house.Board({x,-153,deck+4.},{x,153,deck+4.},8.1,4,p.styleFloor?0x9d6943:0xb68251);
            else house.Beam({x,-153,deck+1.},{x,153,deck+1.},11,p.styleFloor?0x9d6943:0xb68251,4);
        }
    }
    if(p.house>=Hut){
        for(int j=4;j<10;j++)
            house.Beam({106,-156,13.+j*19},{106,156,13.+j*19},11,planks);
        for(double y:{-156.,156.}) for(int k=0;k<8;k++){
            double x=-92+k*27;
            house.Beam({x,y,53},{x,y,191-x*.61},14,planks,5);
        }
        for(int side:{-1,1}){
            double y=side*98.;
            house.Beam({-109,y,deck+7.},{-109,y,198},10,trim);
            for(int j=0;j<5;j++) house.Beam({-109,y+side*j*13.,double(deck)},{-109,y+side*j*13.,205},9,planks);
        }
    }
    if(p.house==Cabin){
        for(int s:{-1,1}) for(int t:{-1,1}) house.Crown({s*100.,t*145.,17},{36,36,47},0x796f63);
        for(int j=0;j<3;j++) house.Beam({-190.+j*29,-90,12.+j*18},{-190.+j*29,90,12.+j*18},17,planks);
    }
    if(phase==6) for(int j=0;j<3;j++)
        house.Beam({-135,-191,248.-j*4},{-135,191,248.-j*4},10,0x91512e);
}
void AGrove::Shelter(int i,int phase,V origin,const Person& p){
    FName key=*FString::Printf(TEXT("Hut%d"),i);
    if(auto** old=Batches.Find(key)) (*old)->DestroyComponent();
    FName shelf=*FString::Printf(TEXT("Rack%d"),i);
    if(auto* old=Batches.FindRef(shelf)){old->DestroyComponent(); Batches.Remove(shelf);}
    FName privyKey=*FString::Printf(TEXT("Privy%d"),i);
    if(auto* old=Batches.FindRef(privyKey)){old->DestroyComponent();Batches.Remove(privyKey);}
    if(p.furniture[Privy]){
        // Timber privacy panels, stone-lined seat and a sloping cap opposite the rack.
        Shape stall;
        for(double x:{-174.,-114.}) for(double y:{-66.,6.})
            stall.Beam({x,y,0},{x,y,142.-y*.14},5,0x765034);
        for(int j=0;j<7;++j){
            double z=10.+j*19;
            stall.Beam({-174,-66,z},{-114,-66,z},11,0x95623c);
            stall.Beam({-174,-66,z},{-174,6,z},11,0x996c49);
            stall.Beam({-174,6,z},{-114,6,z},11,0x925c37);
        }
        stall.Crown({-145,-30,20},{25,27,19},0x817469);
        const auto stallAt=Interiors::Layout::privy;
        const bool roomy=p.project.spacious;
        if(roomy) stall.Board({-144,-80,156},{-144,20,143},45,7,0x67452e);
        else stall.Board({-183,-75,156},{-183,15,143},81,7,0x67452e);
        auto* mesh=stall.Bake(this,0,Surface());
        const double yaw=p.project.claimed()?90.*p.project.orientation:(i%3-1)*11.+(i<4?18:158);
        const V shift=roomy?FRotator(0,yaw,0).RotateVector(V(stallAt.x+144,stallAt.y+30,0)):V::ZeroVector;
        mesh->AddInstance(At(origin+shift,yaw));
        Batches.Add(privyKey,mesh);
    }
    FName hazard=*FString::Printf(TEXT("HouseFire%d"),i);
    if(auto* old=Batches.FindRef(hazard)){old->DestroyComponent(); Batches.Remove(hazard);}
    auto& incident=p.project.fire;
    if(incident.active()){
        Shape tongues;
        for(int j=0;j<7;++j)
            tongues.Crown({12*cos(j),28*sin(j),36.+j*6},{18,19,45.+j*4},j%2?0xff8024:0xffdd64,6);
        auto* blaze=tongues.Bake(this,0,TEXT("/Game/Art/Ember.Ember"));
        blaze->SetCastShadow(false);
        blaze->ComponentTags.Add(TEXT("HouseFire"));
        auto addFire=[&](Point point,double height){
            blaze->AddInstance(At(Ground(point)+V(0,0,height),90.*p.project.orientation));
        };
        if(p.project.spacious){
            const auto shelfAt=Interiors::Layout::rack;
            addFire(p.project.local(p.site,-shelfAt.x*.01,shelfAt.y*.01),35);
        }else addFire(p.project.local(p.site,1.55),35);
        if(incident.phase>=Construction::HearthFire::RoofFlame) addFire(p.site,215);
        if(incident.phase==Construction::HearthFire::BayFlame) addFire(p.project.bay(p.site),120);
        Batches.Add(hazard,blaze);
    }
    Shape rack;
    if(p.furniture[Rack]){
        const auto shelfAt=p.project.spacious?Interiors::Layout::rack:Interiors::Point2{155,0};
        const V base(shelfAt.x,shelfAt.y,0);
        for(double y:{-90.,90.}) rack.Beam(base+V(0,y,-7),base+V(0,y,119),7,0x73432a);
        for(int j=0;j<3;j++) if(Detail>=2) rack.Board(base+V(0,-95,20.+j*36),base+V(0,95,20.+j*36),18,4,p.styleWall%2?0x996244:0xb28050);
        else rack.Beam(base+V(0,-95,20.+j*36),base+V(0,95,20.+j*36),11,p.styleWall%2?0x996244:0xb28050);
        auto* mesh=rack.Bake(this,0,Surface());
        mesh->AddInstance(At(origin,p.project.claimed()?90.*p.project.orientation:(i%3-1)*11.+(i<4?18:158)));
        Batches.Add(shelf,mesh);
    }
    Shape house,distant;
    if(p.project.claimed()){
        Batches.Remove(key);
        return;
    }
    if(!phase && ((Shoreline && !i) || !p.wood)){Batches.Remove(key);return;}
    if(!phase){
        // Empty lots with a delivery use the existing shelter post footprint.
        for(int x:{-109,106}) for(int y:{-156,156}){
            V stake(x,y,0);
            house.Beam(stake,stake+V(0,0,42),4,0x966437);
            if(x<0) house.Beam({-109,double(y),31},{106,double(y),31},1.6,0xe6b069);
            if(y<0) house.Beam({double(x),-156,31},{double(x),156,31},1.6,0xe6b069);
        }
        auto* survey=house.Bake(this,0,Surface());
        Batches.Add(key,survey);
        survey->AddInstance(At(origin,(i%3-1)*11.+(i<4?18:158)));
        return;
    }
    BuildShelter(house,i,phase,p,Detail>=2);
    if(Detail>=2) BuildShelter(distant,i,phase,p,false);
    Batches.Add(key,house.Bake(this,0,Surface(),Detail>=2?&distant:nullptr));
    Batches[key]->AddInstance(At(origin,(i%3-1)*11.+(i<4?18:158)));
}

bool AGrove::Reconfigure(Scenery settings,int features){
    // Mesh detail, planted instances and the classic water material are baked.
    // Keep the current components, interaction anchors and motion otherwise.
    const int changed=Effects^features;
    if(settings.Geometry!=Options.Geometry || settings.Foliage!=Options.Foliage ||
       (changed&Undergrowth) || (!Natural && (changed&Reflections))) return false;
    if((changed&Shadows) || settings.Shadow!=Options.Shadow){
        const bool shadows=(features&Shadows)!=0;
        Sun->SetCastShadows(shadows);
        Sun->DynamicShadowCascades=2+settings.Shadow;
        Sun->ContactShadowLength=shadows && settings.Shadow>=2?.022f:0.f;
        Sun->MarkRenderStateDirty();
    }
    if(changed&Atmosphere) Mist->SetVolumetricFog((features&Atmosphere)!=0);
    Options=settings;
    Effects=features;
    return true;
}

void AGrove::SetRange(int metres){
    Range=metres*100;
    TInlineComponentArray<UInstancedStaticMeshComponent*> batches(this);
    for(auto* batch:batches) if(batch->ComponentHasTag(TEXT("Scenery"))){
        int end=batch->ComponentHasTag(TEXT("SmallScenery"))?FMath::Min(Range?Range:13000,Detail==3?10500:7200):Range;
        if(batch->ComponentHasTag(TEXT("Landmark"))) end=0;
        if(batch->ComponentHasTag(TEXT("Blade"))) end=LakeArt::FineEnd;
        if(batch->ComponentHasTag(TEXT("Spray"))) end=LakeArt::ClusterEnd;
        batch->SetCullDistances(0,end);
        batch->MarkRenderStateDirty();
    }
}

// Offline journey gate. Inspect submitted components and picking slots after
// switching subjects, including a real restore while the carrier is away.
bool AGrove::CheckJourney(const Storm& s) const {
    if(!FitsRoster(s) || Batches[TEXT("Pole")]->GetInstanceCount()!=Targets.poles.Num()) return false;
    TSet<UPrimitiveComponent*> residents;
    TMap<UInstancedStaticMeshComponent*,TSet<int>> pieces;
    int buildings=0,loads=0,eligible=0,total=0;
    for(int i=0;i<s.size();++i){
        const auto& p=s.people[i];
        auto* body=Batches.FindRef(*FString::Printf(TEXT("Body%d"),i));
        const bool skin=Actors[i] && Actors[i]->IsVisible();
        if(!p.departed){
            bool rigid=body && body->IsVisible() && body->GetInstanceCount()==1;
            if(skin==rigid || p.id!=i+1) return false;
            residents.Add(skin?static_cast<UPrimitiveComponent*>(Actors[i]):body);
        }
        auto* hut=Batches.FindRef(*FString::Printf(TEXT("Hut%d"),i));
        if(!p.project.claimed() && (p.work || p.wood)){
            FTransform pose;
            if(!hut || !hut->IsVisible() || hut->GetInstanceCount()!=1 ||
               !hut->GetInstanceTransform(0,pose) || !pose.GetLocation().Equals(Ground(p.site),.1)) return false;
            ++buildings;
        }
        if(p.project.claimed() && (hut || Modules[i].IsEmpty())) return false;
        for(const auto& part:Modules[i]){
            if(!part.batch || !part.batch->IsVisible() || part.slot<0 || part.slot>=part.batch->GetInstanceCount()) return false;
            auto& slots=pieces.FindOrAdd(part.batch);
            if(slots.Contains(part.slot)) return false;
            slots.Add(part.slot);
        }
        buildings+=Modules[i].Num();
        int carried=0;
        for(auto key:Targets.poles) if(key.kind==Picking::Subject::Resident && key.index==i) ++carried;
        if(carried!=int(p.load && (!skin || Movement[i].gripped))) return false;
        loads+=carried;
    }
    for(auto& batch:Parts) if(batch.Value->GetInstanceCount()!=pieces.FindRef(batch.Value).Num()) return false;
    if(residents.Num()!=s.size()) return false;
    for(auto group:Colonies){
        // Compare the same four kinds of plants as the original follow capture.
        if(group.FadeEnd) continue;
        total+=group.Plants->GetInstanceCount();
        if(group.Plants->IsVisible()) eligible+=group.Plants->GetInstanceCount();
    }
    UE_LOG(LogTemp,Display,TEXT("Follow t=%d residents=%d buildingPieces=%d loads=%d cover=%d/%d"),
        s.time,residents.Num(),buildings,loads,eligible,total);
    return true;
}

void AGrove::UpdateGroundCover(V eye,V aim){
    if(Colonies.IsEmpty()) return;
    auto* player=GetWorld()->GetFirstPlayerController();
    if(!player || !player->PlayerCameraManager) return;
    int width=0,height=0;
    player->GetViewportSize(width,height);
    if(!width || !height) return;
    const double focal=.5*width/tan(FMath::DegreesToRadians(player->PlayerCameraManager->GetFOVAngle()*.5));
    const V direction=(aim-eye).GetSafeNormal();
    const V right=V::CrossProduct(V::UpVector,direction).GetSafeNormal();
    const V up=V::CrossProduct(direction,right);
    const double horizontal=.5*width/focal,vertical=.5*height/focal;
    for(const auto& group:Colonies){
        auto* plants=group.Plants;
        const auto& bounds=plants->Bounds;
        const auto relative=bounds.Origin-eye;
        const double depth=V::DotProduct(relative,direction);
        const double nearest=depth-V::DotProduct(bounds.BoxExtent,direction.GetAbs());
        const double distance=FMath::Sqrt(bounds.GetBox().ComputeSquaredDistanceToPoint(eye));
        const double shadow=Sun->DynamicShadowDistanceMovableLight;
        bool visible=groundDetail(group.FadeEnd?distance:nearest,group.FadeEnd,shadow,group.Diameter,focal);
        // Never clip a potential shadow contributor at the frame edge.
        if(visible && distance>shadow && !right.IsNearlyZero()){
            visible=withinView(depth,V::DotProduct(relative,right),bounds.SphereRadius,horizontal) &&
                withinView(depth,V::DotProduct(relative,up),bounds.SphereRadius,vertical);
        }
        if(plants->IsVisible()!=visible) plants->SetVisibility(visible);
    }
}

void AGrove::ClearSight(V eye,V aim,bool follow){

    double distance=(eye-aim).Size();
    // Expand the cascades with the view, preserving near contact resolution.
    const float limit=Levels[Options.ShadowDistance].ShadowReach;
    float shadowRange=FMath::Clamp(float(distance*2.15),11000.f,limit);
    if(FMath::Abs(Sun->DynamicShadowDistanceMovableLight-shadowRange)>300.f)
        Sun->SetDynamicShadowDistanceMovableLight(shadowRange);
    UpdateGroundCover(eye,aim);
    if(Tracking==follow && eye.Equals(PreviousEye,1) && aim.Equals(PreviousAim,1)) return;
    PreviousEye=eye;
    PreviousAim=aim;
    Tracking=follow;
    // The conversation flag stays set when a manual camera leaves the pair.
    // In a wide shot the ray may pass a crown even though neither actor is behind it.
    const bool clear=distance<2200 || (follow && !Shoreline);
    if(!clear && !Concealed) return;
    V body=aim;
    if(clear && follow) body.Z=Height(aim.Y*.01,-aim.X*.01)+85;
    const V centre=follow?aim:eye;
    constexpr double reach=2000.;
    const FIntPoint low(coverCell(centre.X-reach),coverCell(centre.Y-reach));
    const FIntPoint high(coverCell(centre.X+reach),coverCell(centre.Y+reach));
    for(auto& stand:Stands){
        const auto cell=stand.Key;
        auto& group=stand.Value;
        // A camera cut must also restore trees hidden in the previous view.
        if(!group.Obstructed && (!clear || cell.X<low.X || cell.X>high.X || cell.Y<low.Y || cell.Y>high.Y)) continue;
        group.Obstructed=false;
        for(int index:group.Indices){
            auto& tree=Trees[index];
            if(tree.Cleared) continue;
            V base=tree.Pose.GetLocation();
            if(!tree.Hidden && (base-centre).SizeSquared()>FMath::Square(reach)) continue;
            double scale=tree.Pose.GetScale3D().X;
            V crown=base+V(0,0,(tree.Shrub?32.:350.)*scale);
            double radius=(tree.Shrub?68.:224.)*scale;
            double margin=FMath::Clamp(1500.-distance,0.,155.);
            bool obstructs=clear && FMath::PointDistToSegment(crown,eye,aim)<radius+margin;
            if(!obstructs && clear && follow && !tree.Shrub && tree.Mesh->GetStaticMesh()){
                // A willow's curtain hangs far below the old generic crown.
                const Picking::TreeShape shape(tree.Pose,tree.Mesh->GetStaticMesh()->GetBounds());
                obstructs=shape.crown.obscures(eye,body,tree.Pose.GetRotation()) ||
                    shape.trunk.obscures(eye,body,FQuat::Identity);
            }
            group.Obstructed|=obstructs;
            if(obstructs==tree.Hidden) continue;
            for(auto& site:Storm::orchard){
                auto* canopy=StandCanopies.Find(site.stand);
                if(!canopy || *canopy!=index) continue;
                if(auto* cluster=Batches.FindRef(*FString::Printf(TEXT("Crop%d"),site.stand)))
                    cluster->SetVisibility(!obstructs && cluster->GetInstanceCount()>0);
                break;
            }
            Concealed+=obstructs?1:-1;
            tree.Hidden=obstructs;
            FTransform pose=tree.Pose;
            if(obstructs) pose.AddToTranslation(V(0,0,-3000));
            tree.Mesh->UpdateInstanceTransform(tree.Index,pose,false,true);
        }
    }
}

void AGrove::Sync(const Storm& S,double delta,V target,int rate,FPresentationCosts* costs){
    if(!ensure(FitsRoster(S))) return;
    if(costs) *costs={};
    const bool tickChanged=S.time!=LastTime;
    Deferred+=delta;
    const bool priority=NearbyAction || Tracking || Priority.kind!=Picking::Subject::None || S.talking() ||
        (!PreviousEye.IsZero() && (PreviousEye-PreviousAim).SizeSquared()<FMath::Square(2600.));
    const int hz=FMath::Max(Levels[Options.Animation].FPS,priority?60:0);
    if(!S.tactical() && LastTime==S.time && StockRevision==S.stockRevision && delta>0 && Deferred<1./hz) return;
    delta=Deferred;
    Deferred=0;
    NearbyAction=false;

    if(S.time!=LastTime || StockRevision!=S.stockRevision || (S.fireside && Fauna.Num()!=int(S.beasts.size()))){
        Blend=LastTime<0 || !rate?1:0;
        for(int i=0;i<S.size();i++) From[i]=Last[i];
        bool flood=S.rain() && S.biome==Marsh && S.intensity>=.7;
        Batches[TEXT("Flood")]->SetVisibility(flood);
        Batches[TEXT("Wind")]->SetVisibility(S.windy());
        Batches[TEXT("Puddles")]->SetVisibility(S.mud>.33);
        if(StockRevision!=S.stockRevision){
            StockRevision=S.stockRevision;
            TArray<FTransform> stock;
            Targets.stocks.Reset();
            for(auto& site:Storm::orchard){
                auto& tree=S.trees[site.stand];
                if(!tree.bearsFruit()) continue;
                auto& crown=Trees[StandCanopies[site.stand]];
                if(!tree.standing() && !crown.Cleared){
                    // A cut stand no longer obstructs the camera. Restore its
                    // ground pose even when the crown was hidden behind us.
                    crown.Cleared=true;
                    crown.Mesh->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,*Orchard::path(tree.fruit,TEXT("Stump"))));
                    if(crown.Hidden){
                        --Concealed;
                        crown.Hidden=false;
                        crown.Mesh->UpdateInstanceTransform(crown.Index,crown.Pose,false,true);
                    }
                }
                auto* cluster=Batches.FindRef(*FString::Printf(TEXT("Crop%d"),site.stand));
                if(!tree.ripe(S.time,Storm::yearSeconds)) cluster->ClearInstances();
                else if(!cluster->GetInstanceCount()) cluster->AddInstance(crown.Pose);
                cluster->SetVisibility(!crown.Hidden);
            }
            if(S.ecology() && Natural){
                for(auto& entry:StandCanopies){
                    if(S.trees[entry.Key].bearsFruit()) continue;
                    auto& crown=Trees[entry.Value];
                    double scale=S.trees[entry.Key].scale();
                    if(FMath::IsNearlyEqual(crown.Pose.GetScale3D().X,scale)) continue;
                    crown.Pose.SetScale3D(V(scale));
                    if(!crown.Hidden) crown.Mesh->UpdateInstanceTransform(crown.Index,crown.Pose,false,true);
                }
                Batches[TEXT("Herbs")]->SetVisibility(S.harvest[Herbs].units>0);
                Batches[TEXT("Fungi")]->SetVisibility(S.harvest[Fungi].units>0);
                Batches[TEXT("Fruit")]->SetVisibility(S.harvest[Berries].units>0);
            }
            for(auto& tree:S.trees){
                int first=stock.Num();
                // Orchard timber is still on the tree. Reserve its empty
                // picking range so dropped logs retain their own indices.
                if(!tree.bearsFruit() && (!Shoreline || &tree>=&S.trees[2])) for(int j=0;j<tree.stock;j++){
                    Construction::DroppedLog piece{j};
                    stock.Add(At(Ground(tree.pos)+V(piece.offset(Natural),0,piece.height(Natural)),piece.yaw(),piece.scale));
                }
                Targets.stocks.Add({first,stock.Num()});
            }
            auto* logs=Batches[TEXT("Stocks")];
            logs->ClearInstances();
            logs->AddInstances(stock,false);
        }
        Daylight(S);
        if(S.fireside){
            if(Overlay && (LastTime<0 || Chart!=S.explored)){
                Chart=S.explored;
                const int width=S.chartSize();
                Overlay->SetScalarParameterValue(TEXT("WorldMetres"),2.f*S.mapRadius());
                auto* mask=UTexture2D::CreateTransient(width,width,PF_B8G8R8A8);
                mask->SRGB=true;
                mask->AddressX=mask->AddressY=TA_Clamp;
                auto& bytes=mask->GetPlatformData()->Mips[0].BulkData;
                auto* texels=static_cast<FColor*>(bytes.Lock(LOCK_READ_WRITE));
                for(int i=0;i<width*width;i++) texels[i]=Chart[i]?FColor::White:FColor::Black;
                bytes.Unlock();
                mask->UpdateResource();
                Overlay->SetTextureParameterValue(TEXT("Exploration"),mask);
            }
            for(int k=int(S.beasts.size());k<WildSkins.Num();k++) if(WildSkins[k]) WildSkins[k]->DestroyComponent();
            WildSkins.SetNum(S.beasts.size());
            Fauna.SetNum(S.beasts.size());
            for(auto& pose:Fauna) pose.Origin=pose.Position;
        }
        LastTime=S.time;
    }
    if(Shoreline || (Natural && S.ecology())) Supplies(S);
    if(!rate && tickChanged && Clock>0) delta=.18; // One new paused sample.
    PlaybackRate=rate;
    MotionDelta=delta;
    Clock+=delta;
    Blend=FMath::Min(1.,Blend+delta*rate);
    const double animals=costs?FPlatformTime::Seconds():0;
    if(S.fireside){
        LakeArt::Tracks visible[3];
        Targets.animals.Init(-1,Fauna.Num());
        for(int k=0;k<Fauna.Num();++k){
            const auto& beast=S.beasts[k];
            auto& pose=Fauna[k];
            if(pose.Kind!=beast.kind || pose.AnimalId!=beast.id){
                if(WildSkins[k]) WildSkins[k]->DestroyComponent();
                WildSkins[k]=nullptr;
                pose=AnimalPose{};
                pose.Kind=beast.kind;
                pose.AnimalId=beast.id;
            }
            if(WildSkins[k] && (!S.revealed(beast.pos) || S.time<beast.awayUntil)) WildSkins[k]->SetVisibility(false);
            if(!S.revealed(beast.pos) || S.time<beast.awayUntil){pose.Visible=false;continue;}
            Point goal=beast.pos;
            if(beast.opponent>=0 || beast.activity=="Charging"){
                int opponent=beast.opponent;
                if(opponent<0){
                    double range=2;
                    for(int i=0;i<S.size();++i){
                        if(!S.member(i)) continue;
                        double distance=beast.pos.distance(S.people[i].pos);
                        if(distance<range){opponent=i;range=distance;}
                    }
                }
                if(opponent>=0){
                    Point origin=pose.Visible?Point{pose.Origin.Y*.01,-pose.Origin.X*.01}:goal;
                    goal=Motion::approach(beast,S.people[opponent].pos,origin);
                }
            }
            V destination=Ground(goal);
            if(!pose.Visible || FVector::Dist(pose.Origin,destination)>600) pose.Origin=destination;
            pose.Visible=true;
            V old=pose.Position;
            pose.Position=FMath::Lerp(pose.Origin,destination,Blend);
            pose.Distance=FVector::Dist2D(old,pose.Position);
            if(pose.Distance>600) pose.Distance=0;
            V direction=destination-pose.Origin;
            if(beast.opponent>=0) direction=Ground(S.people[beast.opponent].pos)-destination;
            if((rate || tickChanged) && direction.Size2D()>1) pose.Yaw+=FMath::FindDeltaAngleDegrees(pose.Yaw,direction.Rotation().Yaw)*(rate?1-exp(-10*delta):1);
            if(beast.kind==Storm::Hare && Natural){
                if(!WildSkins[k]) WildSkins[k]=LakeArt::Skin(this,TEXT("Hare"));
                if(WildSkins[k]){Bound(S,k,pose,pose.Distance>.001);continue;}
            }
            if(beast.kind!=Storm::Hare){
                // The frozen quadruped player uses 54/126 cm cycles for
                // non-bear, non-deer rigs. Convert the fox's 34/71 cm stride.
                const double travelled=pose.Distance;
                if(beast.kind==Storm::Fox)
                    pose.Distance*=beast.activity=="Fleeing"?126./71.:54./34.;
                Wildlife(beast,k,pose);
                pose.Distance=travelled;
                if(WildSkins[k] || beast.kind>=Storm::Deer) continue;
            }
            auto& track=visible[beast.kind];
            Targets.animals[k]=track.body.Num();
            LakeArt::Quadruped(beast,k,Clock,delta,rate,pose.Distance,pose.Yaw,pose.Position,
                pose.MotionState,pose.Feed,pose.Rest,track);
        }
        for(int kind:{Storm::Hare,Storm::Boar,Storm::Bear}){
            auto updateParts=[&](const TCHAR* label,TArray<FTransform>& poses){
                auto* batch=Batches[*FString::Printf(TEXT("%s%d"),label,kind)];
                if(batch->GetInstanceCount()!=poses.Num()){
                    batch->ClearInstances();
                    batch->AddInstances(poses,false);
                }else if(poses.Num()) batch->BatchUpdateInstancesTransforms(0,poses,false,true);
            };
            updateParts(TEXT("Fauna"),visible[kind].body);
            updateParts(TEXT("Snout"),visible[kind].head);
            updateParts(TEXT("Paws"),visible[kind].feet);
        }
    }
    if(costs) costs->Wildlife=(FPlatformTime::Seconds()-animals)*1000;
    Firelight(Clock);
    Targets.boots.Reset(); Targets.tools.Reset(); Targets.poles.Reset();
    Batches[TEXT("Wind")]->SetRelativeLocation(V(0,150*sin(Clock*2),0));
    Batches[TEXT("Grass")]->SetRelativeRotation(FRotator(0,0,S.windy()?.03*sin(Clock*5):0));
    auto* drops=Batches[TEXT("Rain")];
    drops->SetCastShadow(false);
    drops->SetVisibility(S.rain());
    if(S.rain()){
        if(!drops->GetInstanceCount()){
            drops->AddInstance(FTransform::Identity);
            drops->AddInstance(At(V(0,0,2000)));
        }
        drops->SetRelativeLocation(target-V(0,0,fmod(Clock*970,2000.)));
    }
    TArray<FTransform> boots;
    HandProps held;
    auto& axes=held.axes;
    auto& loads=held.timber;
    const double buildings=costs?FPlatformTime::Seconds():0;
    Architecture(S);
    bool refreshProps=false;
    const bool indoorTalk=OpenRoom && FHomeRoom::dialogue(S)==OpenRoom;
    auto dialogueSpot=[&](int resident){
        const auto& host=S.people[OpenRoom.Owner];
        const double side=resident==S.initiator?-56.:resident==S.listener?56.:0.;
        const auto position=OpenRoom.spacious(host)?
            OpenRoom.layout().talk(resident==S.initiator?0:resident==S.listener?1:2):
            Interiors::Point2{resident==S.third?12.:66.,side};
        const V spot(position.x,position.y,OpenRoom.deck(host));
        return Ground(OpenRoom.center(S))+FRotator(0,OpenRoom.yaw(host),0).RotateVector(spot);
    };
    const double characters=costs?FPlatformTime::Seconds():0;
    if(costs) costs->Buildings=(characters-buildings)*1000;
    auto familyPoint=[&](int i){
        const auto& p=S.people[i];
        V pos=Ground(p.pos);
        // Birth and care can share a navigation point. Keep the smaller
        // silhouette beside its caregiver without changing simulation positions.
        if(p.carer>0 && !S.adult(i) && S.member(p.carer-1)){
            V apart=pos-Ground(S.people[p.carer-1].pos);
            const double gap=apart.Size2D();
            if(gap<63){
                pos+=(gap<1?V(0,(i%2?1.:-1.),0):apart.GetSafeNormal2D())*(63-gap);
                pos.Z=Height(pos.Y*.01,-pos.X*.01);
            }
        }
        return pos;
    };
    CarryingArt::Frame carriers;
    Targets.handheld.Reset();
    const Motion::Visits visits(S);
    for(int i=0;i<S.size();i++){
        auto& p=S.people[i];
        auto& look=Family[i];
        // Static generated bodies need a new shell only at visible changes.
        auto cut=[](double value){return FMath::RoundToInt(32*value);};
        auto prior=look;
        look=Motion::appearance(S,i,&visits);
        if(look.outfit(p.outfit)!=Wardrobe[i] || (!Actors[i] &&
           (cut(prior.fit)!=cut(look.fit) || cut(prior.youth)!=cut(look.youth)))) Dress(i,p);
        V site=Ground(p.site);
        // An empty lot starts to exist with the first delivery, before work begins.
        int phase=(p.work+29)/30+int(p.furniture.to_ulong())*10;
        if(!phase && p.wood && (!Shoreline || i)) phase=10;
        // Cache the stage together with the affected sections.
        phase+=p.project.fire.phase*100000;
        if(phase!=Stage[i]){
            if(OpenRoom.Owner==i) refreshProps=true;
            Stage[i]=phase;
            Shelter(i,phase%10,site,p);
        }
        if(!p.project.claimed() && (!Shoreline || i!=0)) for(int j=p.work/30;j<p.wood && phase%10<6;j++)
            {loads.Add(At(site+V(-150,0,12+18*j)));Targets.poles.Add({Picking::Subject::Site,i});}
        auto* building=Batches.FindRef(*FString::Printf(TEXT("Hut%d"),i));
        if(building) building->SetVisibility(p.work?OpenRoom.Owner!=i:p.wood>0);
        if(p.departed){
            for(auto* part:{TEXT("Body"),TEXT("Arms"),TEXT("Forearm"),TEXT("Legs"),TEXT("Foot"),TEXT("Shin")})
                if(auto* batch=Batches.FindRef(*FString::Printf(TEXT("%s%d"),part,i))) batch->SetVisibility(false);
            if(Actors[i]) Actors[i]->SetVisibility(false);
            if(Cords[i]) Cords[i]->SetVisibility(false);
            continue;
        }
        V pos=familyPoint(i);
        const int doorway=S.threshold(i);
        if(doorway>=0){
            const auto& owner=S.people[doorway];
            pos=WorldPoint(S.doorPosition(doorway),Ground(owner.site).Z+FHomeRoom{doorway,false}.deck(owner));
        }
        auto bed=FHomeRoom::sleeping(S,i);
        const bool atHearth=!bed && indoorTalk && S.participant(i);
        double bedYaw=0;
        auto& passage=Passages[i];
        if(atHearth || !passage.Room.complete(S)) passage={};
        if(bed){
            const auto& host=S.people[bed.Owner];
            bedYaw=bed.yaw(host);
            int slot=!bed.Bay && i!=bed.Owner && S.plannedBeds(bed.Owner)>1?1:0;
            auto place=bed.layout().bed(slot);
            const auto root=bed.spacious(host)?place.root:Interiors::Point2{-30,bed.bedSide(S,slot)};
            const V anchor(root.x,root.y,bed.deck(host)+20.);
            pos=Ground(bed.center(S))+FRotator(0,bedYaw,0).RotateVector(anchor);
            if(bed.spacious(host)){
                bedYaw+=place.yaw;
                passage={bed,slot};
            }else passage={};
        }else if(atHearth){
            pos=dialogueSpot(i);
        }
        double workYaw=(i%3-1)*11.+(i<4?18:158);
        const auto work=S.constructionAnchor(i);
        if(work.active){
            // Move the presented stance to the working face. Navigation and
            // ownership stay at the reserved entry. The clip owns the hands.
            workYaw=V(work.outward.y,-work.outward.x,0).Rotation().Yaw;
            const bool strike=work.tool==Construction::Tool::Axe && work.phase==Construction::Walls;
            const V reach=V(strike?75:52,35,0)*(p.female?1.:1.065);
            const V stance=Ground(work.contact)-FRotator(0,workYaw,0).RotateVector(reach);
            pos+=(stance-pos).GetClampedToMaxSize2D(125.);
            pos.Z=Height(pos.Y*.01,-pos.X*.01);
        }else if(!p.project.claimed() && !Actors[i] && (p.task==Build || p.job.type>=100) && p.pos.distance(p.site)<.3){
            pos=site+FRotator(0,workYaw,0).RotateVector(V(-190,126,0));
            pos.Z=Height(pos.Y*.01,-pos.X*.01);
        }else if(!p.project.claimed() && Actors[i] && (p.task==Build || p.job.type>=100) && p.pos.distance(p.site)<=(S.fireside?Storm::houseRadius+.16:.3)){
            // The navigation goal is the lot. Face an actual BuildShelter upright.
            const FRotator frame(0,workYaw,0);
            const V local=frame.UnrotateVector(pos-site);
            const bool rear=local.X>0 && p.work>30;
            const V post=site+frame.RotateVector(V(rear?106:-109,local.Y<0?-156:156,0));
            const bool tool=p.bronzeAxes || p.tool || p.skills[StoneAxe];
            const V reach=V(tool?75:52,35,0)*(p.female?1.:1.065);
            if(local.Size2D()>=30) workYaw=(post-pos).Rotation().Yaw-reach.Rotation().Yaw;
            const V at=post-FRotator(0,workYaw,0).RotateVector(reach+reach.GetSafeNormal()*11.);
            if(local.Size2D()<30) pos=at;
            else pos+=(at-pos).GetClampedToMaxSize2D(125.);
            pos.Z=Height(pos.Y*.01,-pos.X*.01);
        }
        if(!S.fireside && p.partner>=0 && p.task==Carry) pos.Y+=p.source<0?55:-55;
        const bool resumed=Last[i].IsZero() && (p.collapse || look.patient>=0 || look.child || look.mourning);
        double previousYaw=Heading[i];
        if(Last[i].IsZero()) Heading[i]=atan2(p.pos.y,-p.pos.x)*180/PI;
        if(work.active || (!p.project.claimed() && (p.task==Build || p.job.type>=100))) Heading[i]=workYaw;
        // A cutaway switches between two staging positions, even mid-step
        // while paused. Rebase only the speakers crossing that boundary.
        const bool changedStage=IndoorSpeakers[i]!=atHearth;
        if(changedStage || Last[i].IsZero() || (!passage.Room && (Last[i]-pos).Size()>450))
            From[i]=Last[i]=pos;
        IndoorSpeakers[i]=atHearth;
        V offset=pos-From[i];
        bool walking=rate && offset.Size2D()>3 && !Last[i].Equals(pos,.01);
        if(!walking && S.fireside && p.task!=Build && p.job.type<100) Heading[i]=90+S.facing[i]*180/PI;
        if(!walking && Actors[i]) {
            auto task=Motion::work(S,i,&look);
            if(task==Motion::Action::Chop || task==Motion::Action::Mine || task==Motion::Action::Lift){
                const bool stone=p.task==Study && p.trip==2;
                const V anchor=Ground(stone?S.resources[Storm::StoneNode]:S.trees[p.source].pos);
                // Offset the body's line of approach by the right-hand strike bearing.
                double grip=task==Motion::Action::Chop?25.:task==Motion::Action::Mine?34.:0.;
                if((anchor-pos).Size2D()>10) Heading[i]=(anchor-pos).Rotation().Yaw-grip;
            }
            if(p.load && (!Movement[i].load || Movement[i].event==Motion::Action::Lift)) Heading[i]=previousYaw;
        }
        if(walking) Heading[i]=offset.Rotation().Yaw;

        V previous=Last[i];
        // Blend acceleration on the first step, preserving constant-speed stance on long walks.
        double u=Blend;
        if(Actors[i] && rate==1 && offset.Size2D()>3){
            if(tickChanged){
                auto& move=Movement[i];
                move.starting=move.speed<1;
                // Only clear real low obstacles already crossed by a successful navigation step.
                move.stepOver=false;
                if(!p.load && p.task==Walk && offset.Size2D()>75){
                    for(int log=Motion::standingTrees;log<int(S.trees.size());++log){
                        if(!S.trees[log].stock) continue;
                        V spot=Ground(S.trees[log].pos);
                        double t=((spot-From[i])|offset)/offset.SizeSquared();
                        if(t>.18 && t<.82 && (From[i]+offset*t-spot).Size2D()<26){move.stepOver=true;break;}
                    }
                }
            }
            if(Movement[i].starting) u=Blend*Blend*(2-Blend);
        }
        Last[i]=FMath::Lerp(From[i],pos,u);
        // A step can cross the entrance between samples. Test the displayed
        // position against the footprint and keep the exterior approach on soil.
        if(doorway>=0){
            // Round the jamb on the landing before entering the clear opening.
            const auto operation=S.doorway(doorway);
            const auto& home=S.people[doorway];
            const bool arrival=!operation.leaving && operation.step==1;
            const bool departure=operation.leaving && operation.step==2;
            if((arrival || departure) && !From[i].Equals(pos,.01)){
                const double apron=home.project.spacious?2.36:1.86;
                const V turn=WorldPoint(home.project.local(home.site,apron),pos.Z);
                const double split=V::Dist2D(From[i],turn)/FMath::Max(.01,V::Dist2D(From[i],turn)+V::Dist2D(turn,pos));
                if(split>.001 && split<.999) Last[i]=u<split?
                    FMath::Lerp(From[i],turn,u/split):FMath::Lerp(turn,pos,(u-split)/(1.-split));
                if(walking && !previous.Equals(Last[i],.01)) Heading[i]=(Last[i]-previous).Rotation().Yaw;
            }else if(operation.leaving && !operation.step && passage.Room)
                WalkToBed(S,i,pos,u,false);
            Last[i].Z=EntryHeight(S,doorway,Last[i]);
            if(!operation.step && !operation.leaving && From[i].Z<pos.Z-10){
                // Lift the arriving foot over the side board instead of
                // snapping the entire body vertically on the first deck frame.
                const double stop=EntryHeight(S,doorway,pos);
                Last[i].Z=FMath::Lerp(From[i].Z,stop,FMath::SmoothStep(0.,.75,u));
            }else if(!operation.step && operation.leaving && From[i].Z>pos.Z)
                Last[i].Z=FMath::Lerp(From[i].Z,pos.Z,FMath::SmoothStep(0.,.5,u));
        }
        else if(!bed && OpenRoom && OpenRoom.encloses(S,{Last[i].Y*.01,-Last[i].X*.01}))
            Last[i].Z=Ground(OpenRoom.center(S)).Z+OpenRoom.deck(S.people[OpenRoom.Owner]);
        else if(!bed && walking && Actors[i]) Last[i].Z=Height(Last[i].Y*.01,-Last[i].X*.01);
        if(doorway<0 && (passage.Room || (!bed && p.task==Sleep)) && WalkToBed(S,i,pos,u,bool(bed)) &&
           walking && !previous.Equals(Last[i],.01))
            Heading[i]=(Last[i]-previous).Rotation().Yaw;
        if(doorway<0 && !bed && S.fireside){
            const int home=S.place(i);
            if(home>=0 && Entrances[home].Item>=0){
                const auto& house=S.people[home];
                const auto& door=Entrances[home];
                // The final half-turn and the return to the approach share
                // this tick. Let the catch land before approaching the arc.
                if(door.ReturnTime==S.time && door.Released==i && door.Item==PivotDoor)
                    Last[i]=FMath::Lerp(From[i],pos,FMath::SmoothStep(.45,1.,Blend));
                const V local=FRotator(0,90.*house.project.orientation,0).UnrotateVector(Last[i]-Ground(house.site));
                if(local.X< -110 && local.X> -425 && FMath::Abs(local.Y)<186)
                    Last[i].Z=EntryHeight(S,home,Last[i]);
            }
        }
        if(MeadowFloor && i<2) MeadowFloor->SetVectorParameterValue(i?TEXT("ResidentB"):TEXT("ResidentA"),
            FLinearColor(Last[i].X,Last[i].Y,0,1));
        bool speaking=S.hold && S.transcript.back().actor==i;
        int tone=speaking?S.transcript.back().tone:0;
        if(S.talking()){
            int other=i==S.initiator?S.listener:S.initiator;
            V gaze=Ground(other<0?Point{}:S.people[other].pos);
            if(S.hold && !S.transcript.empty()){
                const auto& line=S.transcript.back();
                int partner=line.actor==i?line.other:line.actor;
                if(partner>=0 && partner!=i) gaze=Last[partner].IsZero()?Ground(S.people[partner].pos):Last[partner];
            }
            const bool heard=!S.hold || speaking || (S.transcript.back().audience.contains(i));
            const auto action=Motion::work(S,i,&look);
            if(heard && S.participant(i) && !walking && (gaze-Last[i]).Size2D()>1 &&
               (action==Motion::Action::Idle || action==Motion::Action::Teach ||
                (action==Motion::Action::Haul && p.task!=Carry))){
                const double bearing=(gaze-Last[i]).Rotation().Yaw;
                // Let the head lead small changes of attention. Feet need not turn for every reply.
                double angle=FMath::FindDeltaAngleDegrees(previousYaw,bearing);
                double slack=Actors[i] && !previous.IsZero() && !speaking?14.:0.;
                Heading[i]=bearing-FMath::Clamp(angle,-slack,slack);
            }
        }
        if(!walking && !bed && !S.talking() && (look.patient>=0 || (look.child && p.carer))){
            int other=look.patient>=0?look.patient:p.carer-1;
            if(S.member(other)){
                V toward=familyPoint(other)-Last[i];
                if(toward.Size2D()>8 && toward.Size2D()<320) Heading[i]=toward.Rotation().Yaw;
            }
        }
        bool alert=S.tactical() && (S.combatant==i || S.rival==i || S.helper==i);
        if(alert){
            V danger=Ground(i==S.combatant && S.adversary>=0?S.beasts[S.adversary].pos:
                S.people[i==S.combatant?S.rival:S.combatant].pos);
            Heading[i]=(danger-Last[i]).Rotation().Yaw;
        }
        bool rest=!alert && (p.task==Rest || (p.task==Sleep && S.covered(i)));
        double ease=rate && delta>0?1-exp(-9*delta):1;
        if(Actors[i] && rate && S.hold && !speaking && !walking && !alert && S.participant(i))
            ease=1-exp(-(3.4+3.1*p.social)*delta);
        if(!rate && !tickChanged && !previous.IsZero() && !changedStage) ease=0;
        if(changedStage && atHearth){
            // The partner may still have the exterior pose in this frame.
            int partner=i==S.initiator?S.listener:S.initiator;
            Heading[i]=(dialogueSpot(partner)-Last[i]).Rotation().Yaw;
        }
        if(resumed) previousYaw=Heading[i];
        else if(!previous.IsZero()) Heading[i]=previousYaw+look.turnWeight(prior,rate,ease)*FMath::FindDeltaAngleDegrees(previousYaw,Heading[i]);
        bool running=walking && offset.Size2D()>220;
        double length=look.scale*(Actors[i]?(p.female?96.8:103.5):(running?225.:155.));
        Stride[i]+=FVector::Dist2D(previous,Last[i])*2*PI/length;
        auto& motion=Movement[i];
        double speed=offset.Size2D();
        if(delta>0){
            motion.speed=walking?speed:0;
            if(!walking || rate!=1) motion.stepOver=false;
            motion.turn=FMath::FindDeltaAngleDegrees(previousYaw,Heading[i])/delta;
            motion.gait.advance(FVector::Dist2D(previous,Last[i]),(look.hurt?84.:speed>142?139.:speed<78?73.:96.)*length*.01,delta,rate);
        }
        // A paused clock cannot finish an outgoing transition. Re-sample
        // the new care state immediately on a stepped simulation second.
        if(!rate && prior.patient!=look.patient){
            motion.clip=NAME_None;
            motion.from.Reset();
            motion.lastHands.Reset();
        }
        if(bed && !walking && !alert) Heading[i]=bedYaw;
        double reachWeight=0;
        if(doorway>=0){
            auto& view=Entrances[doorway];
            const auto state=S.doorway(doorway);
            if(state.phase==Storm::Doorway::Opening || state.phase==Storm::Doorway::Closing){
                reachWeight=state.item==PivotDoor?1.-FMath::SmoothStep(.015,.14,view.Opening):
                    1.-FMath::SmoothStep(.50,.90,view.Opening);
                if(state.level==0) reachWeight*=FMath::SmoothStep(.44,1.,u);
                if(reachWeight>0){
                    const double turn=(view.Grip-Last[i]).Rotation().Yaw-18.;
                    Heading[i]+=reachWeight*FMath::FindDeltaAngleDegrees(Heading[i],turn);
                }
            }
        }
        if(LakePerson(i,S,walking)){
            if(reachWeight>0 && Actors[i]->IsVisible())
                Entrances[doorway].Contact=CatchReach(Actors[i],Entrances[doorway].Grip,reachWeight);
#if WITH_EDITOR
            if(IsolatedSubject==i && !ReviewClip.IsNone() && Actors[i]->IsVisible()){
                LakeArt::Sample(Actors[i],Clips.FindRef(ReviewClip),ReviewPhase,Actors[i]->BoneSpaceTransforms);
                Actors[i]->RefreshBoneTransforms();
            }
#endif
            carriers.animated(p,Actors[i],Alternate[i]);
            Props(i,p,held,work);
            continue;
        }
        Gait[i]=FMath::Lerp(Gait[i],walking?(running?39.:27.):0.,ease);
        double swing=sin(Stride[i])*Gait[i];
        if(look.hurt && swing>0) swing*=1-.42*look.hurt;
        bool crouch=Detail==3 && !walking && !rest && p.task==Gather && !p.load && !alert;
        double drop=rest?-46.:3+fabs(swing)*.11;
        if(Detail==3){
            Knees[i]=FMath::Lerp(Knees[i],crouch?1.:0.,ease);
            Seat[i]=FMath::Lerp(Seat[i],rest?1.:0.,ease);
            // Sink the hips as the legs flex so the soles stay close to the ground.
            drop=3-31*Seat[i]-9*Knees[i]-4*FMath::Square(swing/28.);
        }
        const double push=walking?sin(Stride[i]):.26*sin(Clock*3);
        if(look.curl) drop=FMath::Lerp(drop,3.,look.curl)-52*(1-cos(.5*PI*look.curl));
        FTransform root=At(Last[i]+V(0,0,drop*look.scale),Heading[i],look.scale);
        if(running && Detail!=3) root.SetRotation(FRotator(-7,Heading[i],0).Quaternion());
        if(speaking){
            double beat=sin(Clock*(tone<0?12:7));
            root.SetRotation(FRotator(tone<0?-8:3*beat,Heading[i]+(tone<0?10*beat:0),tone>0?4*beat:0).Quaternion());
            root.AddToTranslation(V(0,0,tone>0?5*fabs(beat):0));
        }
        auto* torso=Batches[*FString::Printf(TEXT("Body%d"),i)];
        auto* arms=Batches[*FString::Printf(TEXT("Arms%d"),i)];
        FTransform chest=root;
        if(Detail==3){
            // Bend around the waist. The collar, pendant and shoulder sockets follow.
            FRotator lean(-10*Knees[i]-(running?7.:0.),swing*.13,2*Seat[i]);
            V pivot(0,0,85);
            chest=FTransform(lean,pivot-lean.RotateVector(pivot))*root;
        }
        const double bow=look.mourning*(15+4*sin(Clock*1.6))+look.fatigue*14+look.hurt*6+
            (look.patient>=0?25+6*sin(Clock*4):0)-look.fit*9+look.curl*(10-4*push);
        if(bow){
            FRotator lean(-bow,0,look.hurt*6);
            V pivot(0,0,85);
            chest=FTransform(lean,pivot-lean.RotateVector(pivot))*chest;
        }
        torso->UpdateInstanceTransform(0,chest,false,true);
        if(IsolatedSubject<0 || IsolatedSubject==i)
            carriers.generated(p,chest,Wardrobe[i],Detail);
        auto* legs=Batches.FindRef(*FString::Printf(TEXT("Legs%d"),i));
        bool winter=Wardrobe[i]==Outfit::Winter,bare=Wardrobe[i]==Outfit::Unclothed;
        double shoulder=Detail==3?(winter?29.:bare?23.:26.):winter?31.:legs?24.:29.;
        auto* forearms=Detail==3?Batches.FindRef(*FString::Printf(TEXT("Forearm%d"),i)):nullptr;
        auto* shins=Detail==3?Batches.FindRef(*FString::Printf(TEXT("Shin%d"),i)):nullptr;
        auto* feet=Detail==3?Batches.FindRef(*FString::Printf(TEXT("Foot%d"),i)):nullptr;
        V grip(47,0,97);
        for(int side:{-1,1}){
            double reach=p.load||p.task==Carry?68:p.task==Build||p.job.type>=100?64+40*sin(Clock*7):p.job.type>=0?45+20*sin(Clock*5+side):side*swing;
            if(!walking && p.task==Gather) reach=51+32*sin(Clock*6+side*.4);
            if(rest) reach=32+3*sin(Clock*2);
            if(speaking) reach=(side>0 || tone!=0)?(tone<0?86:tone>0?56:33)+18*sin(Clock*8+side):0;
            if(look.patient>=0) reach=40+14*sin(Clock*4+side*.6);
            else if(!walking && !p.load && look.mourning && side<0) reach+=look.mourning*52;
            if(alert) reach=side>0?82:54;
            if(look.curl) reach=FMath::Lerp(reach,walking?19*side*push:38+9*side*push,look.curl);
            double& pose=Reach[i][(side+1)/2];
            pose=FMath::Lerp(pose,reach,ease);
            if(Detail==3){
                int index=(side+1)/2;
                bool carrying=p.load || p.task==Carry;
                bool wield=(p.tool || p.bronzeAxes) && side>0 && !carrying && (alert || crouch || p.task==Build);
                double bend=carrying?52:rest?42:wield?45+14*sin(Clock*7):alert?61:
                    speaking?36:running?55:12+fabs(swing)*.45;
                if(look.curl) bend=FMath::Lerp(bend,walking?16.:56.+10*side*push,look.curl);
                double& flex=Flex[i][index];
                flex=FMath::Lerp(flex,bend,ease);
                double pitch=carrying?37:pose-.46*flex;
                double clearance=(bare?3.:7.)*(1-FMath::SmoothStep(15.,60.,fabs(pitch)));
                FTransform upper(FRotator(pitch,0,-side*clearance),V(0,side*shoulder,111));
                FTransform lower=FTransform(FRotator(flex,0,0),V(0,0,-24))*upper;
                // Compress the sleeve towards the elbow as the forearm closes.
                double gather=FMath::Clamp(flex/90.,0.,1.);
                upper.SetScale3D(V(1+.045*gather,1,1-.065*gather));
                arms->UpdateInstanceTransform(index,upper*chest,false,index==1);
                forearms->UpdateInstanceTransform(index,lower*chest,false,index==1);
                if(side<0 && look.wounded){
                    auto forearm=lower*chest;
                    (look.bandaged?held.wraps:held.marks).Add(LakeArt::Forearm(forearm.GetLocation(),
                        forearm.TransformPosition(V(0,0,-26)),10*look.scale));
                }
                V hand=lower.TransformPosition(V(1,0,-27));
                if(carrying) grip=V(hand.X+1,0,hand.Z+5);
                if(wield) Targets.tools.Add(i);
                if(wield) axes.Add(FTransform(FRotator(pose-55,0,0),hand)*chest);
                double recovery=FMath::Max(0.,-side*cos(Stride[i]))*Gait[i];
                double knee=FMath::Lerp(5+recovery*(running?1.55:1.05),62.,Knees[i]);
                knee=FMath::Lerp(knee,86.,Seat[i]);
                double hip=FMath::Lerp(-side*swing+.53*knee,86.,Seat[i]);
                if(look.curl){
                    knee=FMath::Lerp(knee,40+7*side*push,look.curl);
                    hip=FMath::Lerp(hip,103+5*side*push,look.curl);
                }
                FTransform thigh(FRotator(hip,0,0),V(0,side*(bare?10.5:11.7),65));
                FTransform calf=FTransform(FRotator(-knee,0,0),V(0,0,-30))*thigh;
                legs->UpdateInstanceTransform(index,thigh*root,false,index==1);
                shins->UpdateInstanceTransform(index,calf*root,false,index==1);
                V ankle(0,0,-27);
                FRotator pitchFoot(FMath::Clamp(knee-hip-.45*recovery,-25.,36.),0,0);
                FTransform shoe(pitchFoot,ankle-pitchFoot.RotateVector(ankle));
                feet->UpdateInstanceTransform(index,shoe*calf*root,false,index==1);
                continue;
            }
            FTransform sleeve(FRotator(pose,0,0),V(0,side*shoulder,111));
            arms->UpdateInstanceTransform((side+1)/2,sleeve*chest,false,side==1);
            if(side<0 && look.wounded){
                auto limb=sleeve*chest;
                (look.bandaged?held.wraps:held.marks).Add(LakeArt::Forearm(limb.TransformPosition(V(0,0,-23)),
                    limb.TransformPosition(V(0,0,-46)),10*look.scale));
            }
            const double kick=FMath::Lerp(rest?85.:-side*swing,78+5*side*push,look.curl);
            FTransform step=FTransform(FRotator(kick,0,0),V(0,side*(legs?10.5:13.),65))*root;
            if(legs) legs->UpdateInstanceTransform((side+1)/2,step,false,side==1);
            else {boots.Add(step); Targets.boots.Add(i);}
        }
        if(p.load) Targets.poles.Add({Picking::Subject::Resident,i});
        if(p.load) loads.Add(At(grip+V(0,p.load==3?55:0,0),0,p.load==3?1.:.55)*chest);
    }
    // Both skeletons are now current. Keep the existing owner and instance index.
    // A rigid pole can bridge nearby, aligned grips only. Never stretch it or a limb.
    for(int k=0;k<loads.Num();++k){
        const auto key=Targets.poles[k];
        if(key.kind!=Picking::Subject::Resident) continue;
        const int i=key.index;
        const auto& p=S.people[i];
        const int j=p.partner;
        if(p.load!=3 || j<0 || j>=S.size() || !Actors[i] || !Actors[j] ||
           !Movement[i].gripped || !Movement[j].gripped || !Actors[j]->IsVisible()) continue;
        V grip=(LakeArt::Palm(Actors[j],TEXT("HandR"),TEXT("ElbowR"))+
                LakeArt::Palm(Actors[j],TEXT("HandL"),TEXT("ElbowL")))*.5+V(0,0,4);
        auto& pole=loads[k];
        const V axis=pole.GetUnitAxis(EAxis::Y);
        const V span=grip-pole.GetLocation();
        if(span.Size()>155 || FMath::Abs(span|axis)<50 || (span-axis*(axis|span)).Size()>18) continue;
        pole.AddToTranslation(span*.5);
        pole.SetRotation(FRotationMatrix::MakeFromY(span).ToQuat());
    }
    Interior(S,refreshProps);
    PreviousRoom=OpenRoom;
    auto update=[&](FName key,TArray<FTransform>& transforms){
        auto* batch=Batches[key];
        if(batch->GetInstanceCount()==transforms.Num()){
            if(transforms.Num()) batch->BatchUpdateInstancesTransforms(0,transforms,false,true);
        } else {
            batch->ClearInstances();
            batch->AddInstances(transforms,false);
        }
    };
    for(int fit=0;fit<CarryingArt::fitCount;++fit){
        update(CarryingArt::fits[fit].basket,carriers.baskets[fit]);
        update(CarryingArt::fits[fit].pack,carriers.packs[fit]);
    }
    update(TEXT("Load"),carriers.bundles);
    update(TEXT("Dressing"),held.wraps);
    update(TEXT("Injury"),held.marks);
    update(TEXT("Axe"),axes);
    if(Detail!=3) update(TEXT("Boots"),boots);
    update(TEXT("Pole"),loads);
    if(Natural){
        update(TEXT("HandStone"),held.stone);
        update(TEXT("Serving"),held.food);
        update(TEXT("Cup"),held.drink);
    }
    if(costs) costs->Actors=(FPlatformTime::Seconds()-characters)*1000;
}
