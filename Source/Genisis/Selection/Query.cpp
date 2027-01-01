#include "../Grove.h"
#include "Engine/StaticMesh.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PoseableMeshComponent.h"

using namespace Picking;
using namespace Clearing;

bool AGrove::Locate(const Storm& s,Target key,Point& spot) const {
    int i=key.index;
    if(i<0) return false;
    switch(key.kind){
    case Subject::Ground:
        spot={i*.01-s.mapRadius(),key.part*.01-s.mapRadius()};
        if(!s.withinMap(spot)) return false;
        break;
    case Subject::Patch:
        if(!s.ecology() || i<Herbs || i>Fungi || !s.harvest[i].units) return false;
        spot=s.productSite(i);
        break;
    case Subject::Resident:
        if(!s.member(i)) return false;
        spot=s.people[i].pos;
        return true;
    case Subject::Wildlife:
        if(i>=int(s.beasts.size()) || s.beasts[i].awayUntil>s.time) return false;
        spot=s.beasts[i].pos;
        break;
    case Subject::Supply:
        if(i>=4) return false;
        spot=s.resources[i];
        if((Shoreline || (Natural && s.ecology())) && i==Storm::StoneNode){
            if(!s.bankStone) return false;
            if(key.part>0){
                auto* batch=Batches.FindRef(key.part>Storm::Shelves?TEXT("Loose"):TEXT("Shelf"));
                if(!batch || batch->GetInstanceCount()<=key.part-1-(key.part>Storm::Shelves?Storm::Shelves:0)) return false;
            }
        }
        break;
    case Subject::Site: case Subject::Storage:
        if(i>=s.size()) return false;
        if(key.kind==Subject::Storage && !s.people[i].furniture[Rack]) return false;
        if(!s.people[i].project.claimed() && !s.people[i].wood && !s.people[i].work) return false;
        spot=s.people[i].site;
        break;
    case Subject::Timber:
        if(i>=int(s.trees.size()) || (i>=90 && !s.trees[i].stock)) return false;
        spot=s.trees[i].pos;
        break;
    case Subject::Woodland:
        if(!Targets.woods.IsValidIndex(i)) return false;
        spot=Targets.woods[i].spot;
        break;
    case Subject::Fire: spot={}; if(!s.fireside) return false; break;
    default: return false;
    }
    return !s.fireside || s.revealed(spot);
}

double AGrove::TerrainHit(FVector eye,FVector ray,Point* surfacePoint) const {
    // March only the vertical band occupied by this terrain. Near the surface
    // refine the first crossing so a cursor cannot reach through a ridge.
    double stop=800000;
    const double top=Map.continental()?6400.:3000.;
    const double bottom=Map.continental()?-2400.:-800.;
    double start=ray.Z<-.001?FMath::Max(0.,(eye.Z-top)/-ray.Z):0;
    for(double d=start;d<stop && d-start<160000;){
        FVector a=eye+d*ray;
        if(a.Z>top+100 || a.Z<bottom) break;
        double gap=a.Z-Height(a.Y*.01,-a.X*.01);
        if(gap<0){stop=d;break;}
        d+=FMath::Clamp(gap*.42,12.,210.);
    }
    if(surfacePoint && stop<800000){
        FVector a=eye+ray*stop;
        *surfacePoint={a.Y*.01,-a.X*.01};
    }
    return stop;
}

bool AGrove::SampleSurface(FVector eye,FVector ray,Point& spot) const {
    return TerrainHit(eye,ray,&spot)<800000;
}

TArray<Hit> AGrove::Query(const Storm& s,FVector eye,FVector ray,double focal,double slop,Point* surfacePoint) const {
    TArray<Hit> hits;
    double stop=TerrainHit(eye,ray,surfacePoint);
    auto test=[&](Target key,FVector center,FVector extent,FRotator rotation=FRotator::ZeroRotator){
        FVector delta=center-eye;
        double along=delta|ray;
        if(along<=0 || along>stop+extent.GetMax()) return;
        double px=focal/along;
        double miss=(delta-ray*along).Size();
        if(miss>extent.GetMax()+slop/px) return;
        Point spot;
        if(!Locate(s,key,spot)) return;
        FVector local=rotation.UnrotateVector(delta),direction=rotation.UnrotateVector(ray);
        auto nearPoint=[&](FVector radii,double& entry){
            FVector a=local/radii,b=direction/radii;
            double mid=(a|b)/b.SizeSquared();
            double inside=1-(a-b*mid).SizeSquared();
            if(inside<0) return false;
            entry=mid-sqrt(inside/b.SizeSquared());
            return entry<=stop+6;
        };
        double depth=along;
        bool direct=nearPoint(extent,depth);
        if(!direct){
            // A small target gets a pixel floor. A near canopy gets no extra halo.
            double margin=FMath::Max(0.,slop/px-extent.GetMin()*.55);
            if(!margin || !nearPoint(extent+FVector(margin),depth) || along>stop+extent.GetMax()*.65) return;
            depth=along;
        }
        Hit hit{key,miss*px,depth,direct};
        for(auto& existing:hits) if(existing.target==key){
            if(hit<existing) existing=hit;
            return;
        }
        hits.Add(hit);
    };
    auto* survey=Parts.FindRef(TEXT("Survey"));
    auto* roomSurvey=Parts.FindRef(TEXT("RoomSurvey"));
    auto* baySurvey=Parts.FindRef(TEXT("RoomBaySurvey"));
    auto instance=[&](Target key,Piece piece,bool canopy=false){
        FTransform pose;
        if(!piece.batch || !piece.batch->IsVisible() || !piece.batch->GetInstanceTransform(piece.slot,pose,true)) return;
        auto at=pose.GetLocation();
        if(piece.batch==survey || piece.batch==roomSurvey || piece.batch==baySurvey){
            // The marker is hollow. A single ellipsoid would hit empty soil
            // and miss the four visible posts at the corners of its bounds.
            const auto stakes=s.people[key.index].project.stake(piece.batch==baySurvey);
            const double x=100*stakes.x,y=100*stakes.y,z=100*Construction::Project::cordHeight;
            const auto frame=pose.Rotator();
            for(double side:{-1.,1.}){
                for(double end:{-1.,1.})
                    test(key,pose.TransformPosition({end*x,side*y,15}),{6.6,6.6,31},frame);
                test(key,pose.TransformPosition({0,side*y,z}),{x,1.6,1.6},frame);
                test(key,pose.TransformPosition({side*x,0,z}),{1.6,y,1.6},frame);
            }
            return;
        }
        const auto bounds=piece.batch->GetStaticMesh()->GetBounds();
        if(canopy){
            if(at.Z< -1000) return; // Hidden by ClearSight.
            const TreeShape shape(pose,bounds);
            test(key,shape.trunk.center,shape.trunk.extent);
            test(key,shape.crown.center,shape.crown.extent,pose.Rotator());
            return;
        }
        const auto size=bounds.BoxExtent*pose.GetScale3D().GetAbs();
        test(key,pose.TransformPosition(bounds.Origin),size.ComponentMax(FVector(5)),pose.Rotator());
    };
    for(int i=0;i<s.size();i++){
        if(!s.member(i)) continue;
        Target body{Subject::Resident,i};
        if(Actors[i] && Actors[i]->IsVisible()){
            for(auto* bone:{TEXT("BootL"),TEXT("BootR"),TEXT("ShinL"),TEXT("ShinR"),TEXT("Hips"),TEXT("Chest"),TEXT("Head")})
                test(body,Actors[i]->GetSocketLocation(bone),FVector(28));
            for(auto* bone:{TEXT("HandL"),TEXT("HandR")}) test(body,Actors[i]->GetSocketLocation(bone),FVector(14));
        }else for(double z:{27.,68.,108.,151.}) test(body,Last[i]+FVector(0,0,z),{31,31,34});
        const auto& p=s.people[i];
        if(!p.work && !p.wood && !p.project.claimed()) continue;
        Target site{Subject::Site,i};
        for(auto piece:Modules[i]) instance(site,piece);
        auto base=Ground(p.site);
        auto* hut=Batches.FindRef(*FString::Printf(TEXT("Hut%d"),i));
        if(p.work && hut) instance(site,{hut,0});
        if(!p.work && !p.project.claimed()){
            test(site,base+FVector(0,0,20),{133,170,28});
            if(Shoreline && !i) for(int j=0;j<4;j++) instance(site,{Batches[TEXT("Markers")],j});
        }
        if(p.furniture[Rack]) instance({Subject::Storage,i},{Batches.FindRef(*FString::Printf(TEXT("Rack%d"),i)),0});
    }
    for(auto& held:Targets.handheld) instance({Subject::Resident,held.Key},held.Value);
    for(int i=0;i<Targets.poles.Num();i++) instance(Targets.poles[i],{Batches[TEXT("Pole")],i});
    if(Shoreline) for(int j=0;j<Batches[TEXT("Delivered")]->GetInstanceCount();j++)
        instance({Subject::Site,0},{Batches[TEXT("Delivered")],j});
    for(int i=0;i<Fauna.Num();i++) if(Fauna[i].Visible){
        Target key{Subject::Wildlife,i};
        if(WildSkins[i] && WildSkins[i]->IsVisible()){
            if(Fauna[i].Kind!=Storm::Hare){
                auto* skin=WildSkins[i];
                const bool bear=Fauna[i].Kind==Storm::Bear,doe=Fauna[i].Kind==Storm::Deer;
                auto joint=[&](FName id){return skin->GetSocketLocation(id);};
                if(Fauna[i].Kind==Storm::Fox){
                    test(key,joint(TEXT("Spine")),FVector(34,12,16),skin->GetComponentRotation());
                    test(key,joint(TEXT("Head")),FVector(16));
                    test(key,joint(TEXT("Tail"))-skin->GetForwardVector()*24,FVector(26,12,14),skin->GetComponentRotation());
                    continue;
                }
                test(key,joint(TEXT("Spine")),bear?FVector(86,40,44):doe?FVector(58,21,24):FVector(54,27,30),skin->GetComponentRotation());
                test(key,joint(TEXT("Head")),FVector(bear?30:doe?16:21));
                test(key,(joint(TEXT("Neck"))+joint(TEXT("Head")))*.5,FVector(bear?29:doe?14:20));
                for(auto leg:{TEXT("FrontL"),TEXT("FrontR"),TEXT("BackL"),TEXT("BackR")}){
                    auto ankle=joint(*(FString(TEXT("Foot"))+leg));
                    auto knee=joint(*(FString(TEXT("Shin"))+leg));
                    double r=bear?15:doe?6:9;
                    test(key,(ankle+knee)*.5,{r,r,25});
                }
                continue;
            }
            auto* hare=WildSkins[i];
            test(key,hare->GetSocketLocation(TEXT("Spine"))+FVector(0,0,10),{36,22,31},hare->GetComponentRotation());
            test(key,hare->GetSocketLocation(TEXT("Face")),FVector(23));
        }else if(Targets.animals[i]>=0){
            int slot=Targets.animals[i];
            auto part=[&](const TCHAR* label,int index){
                instance(key,{Batches.FindRef(*FString::Printf(TEXT("%s%d"),label,Fauna[i].Kind)),index});
            };
            part(TEXT("Fauna"),slot);
            part(TEXT("Snout"),slot);
            for(int j=0;j<4;j++) part(TEXT("Paws"),slot*4+j);
        }
    }
    if(s.fireside) test({Subject::Fire,0},Ground({})+FVector(0,0,30),{74,74,55});
    test({Subject::Supply,0},Ground(s.resources[0]),{99,99,36});
    for(int i=1;i<4;i++){
        Target key{Subject::Supply,i};
        if((Shoreline || (Natural && s.ecology())) && i==Storm::StoneNode){
            int offset=1;
            for(auto name:{TEXT("Shelf"),TEXT("Loose")}){
                auto* batch=Batches[name];
                for(int j=0;j<batch->GetInstanceCount();j++) instance({key.kind,i,offset+j},{batch,j});
                offset+=Storm::Shelves;
            }
        }else for(auto piece:Targets.sources[i]) instance(key,piece);
    }
    if(s.ecology() && Natural) for(int kind:{int(Herbs),int(Fungi)})
        instance({Subject::Patch,kind},{Batches.FindRef(kind==Herbs?TEXT("Herbs"):TEXT("Fungi")),0});
    for(const auto& item:Targets.trunks) instance(item.Key,item.Value,true);
    for(int i=0;i<Targets.stocks.Num();i++){
        auto slots=Targets.stocks[i];
        if(slots.X==slots.Y) continue;
        FTransform first;
        if(!Batches[TEXT("Stocks")]->GetInstanceTransform(slots.X,first,true)) continue;
        FVector base=first.GetLocation();
        if(FVector::CrossProduct(base-eye,ray).Size()>220+slop*(base-eye).Size()/focal) continue;
        for(int j=slots.X;j<slots.Y;j++) instance({Subject::Timber,i},{Batches[TEXT("Stocks")],j});
    }
    // Query the simulation's existing spatial index along the section of ray
    // that can intersect a crown. Ignore decorative satellites and grass.
    if(s.fireside && stop<800000){
        FVector end=eye+ray*stop;
        double reach=12.+slop*stop/focal*.01;
        double span=FMath::Min(stop,1400./FMath::Max(.12,-ray.Z));
        FVector mid=end-ray*(span*.5);
        s.nearbyTrunks({mid.Y*.01,-mid.X*.01},reach+span*.005,[&](Point point){
            if(auto* id=Targets.woodId.Find(Scene::coordinate(point)))
                instance({Subject::Woodland,*id},Targets.woods[*id].piece,true);
        });
    }
    hits.Sort();
    return hits;
}
