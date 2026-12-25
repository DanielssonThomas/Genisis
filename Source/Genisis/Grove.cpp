#include "Grove.h"
#include "SettlerPalette.h"
#include "Facets.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Camera/PlayerCameraManager.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/DirectionalLight.h"
#include "EngineUtils.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/StaticMeshComponent.h"

using namespace Meadow;
using namespace Clearing;

AGrove::AGrove(){
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Clearing")));
}

static double Bank(double x,double y){
    return Clearing::Watershed::lakeBank({x,y});
}

double AGrove::Height(double x,double y) const {
    double hills=Map.relief(x,y);
    double river=fabs(y-Map.channel(x));
    if(!Map.ford(x)) hills-=FMath::SmoothStep(0.,3.8,4.-river)*180;
    if(Map.low({x,y})) hills-=32;
    double shore=Bank(x,y);
    return FMath::Lerp(FMath::Clamp(shore*52.,-105.,38.),hills,FMath::SmoothStep(1.,9.,shore));
}

V AGrove::Ground(Point p) const {return {-p.y*100,p.x*100,Height(p.x,p.y)};}

void AGrove::Landscape(const Storm& S){
    Map=S;
    FRandomStream random(S.seed+157);
    Shape land;
    auto vertex=[this](int x,int y){
        double east=x*.01+.24*sin(x*5.31+y*2.7);
        double south=y*.01+.21*cos(y*3.13-x*1.1);
        return Ground({east,south});
    };
    // Shared border samples keep the outer coarse mesh connected to camp.
    auto next=[](int v){return v>=-3600 && v<3600?v+75:FMath::Min(v+400,v<0?-3600:50000);};
    for(int x=-50000;x<50000;x=next(x)) for(int y=-50000;y<50000;y=next(y)){
        V a=vertex(x,y),b=vertex(next(x),y),c=vertex(next(x),next(y)),d=vertex(x,next(y));
        auto pigment=[&](V point){
            double east=point.Y*.01,south=-point.X*.01;
            double shore=Bank(east,south);
            if(point.Size2D()>3500){
                switch(S.region({east,south})){
                    case Ridge: return point.Z>900?0xa9a59b:0x9ca86b;
                    case Marsh: return 0x71a47c;
                    default: return 0x86b45c;
                }
            }
            if(shore<1.3) return 0xe1c48e;
            if(shore<2) return 0xb5bf70;
            double trail=FMath::Abs(south-1.6*sin(.32*east)-.08*east);
            if(fabs(east)<15 && trail<1.1) return 0xd3be7b;
            for(auto& settler:S.people) if(settler.site.distance({east,south})<2.8) return 0xb9ab64;
            return 0x8bc955;
        };
        land.Face(a,b,c,pigment(a),1,pigment(b),pigment(c));
        land.Face(a,c,d,pigment(a),1,pigment(c),pigment(d));
    }
    land.Bake(this)->AddInstance(FTransform::Identity);
    Shape river;
    for(int x=-500;x<500;x++){
        auto bankPoint=[&](double east,double side){
            double south=S.channel(east)+side*(S.ford(east)?1.2:3.);
            return V(-100*south,100*east,S.relief(east,south)-(S.ford(east)?-5:31));
        };
        river.Quad(bankPoint(x,-1),bankPoint(x+1,-1),bankPoint(x+1,1),bankPoint(x,1),S.ford(x)?0x9dcebb:0x378996);
    }
    river.Bake(this)->AddInstance(FTransform::Identity);
    Shape lake;
    V center( -400,-2100,1);
    auto edge=[&](int i,double scale){
        double t=i*PI/48;
        double r=(4.5+.46*sin(3*t)+.22*cos(7*t))*100*scale;
        return center+V(-sin(t)*r,cos(t)*r/.82,0);
    };
    for(int i=0;i<96;i++){
        lake.Face(center,edge(i,.78),edge(i+1,.78),0x389da9);
        lake.Quad(edge(i,.78),edge(i,1.08),edge(i+1,1.08),edge(i+1,.78),0x64c6bc);
        if(i%3==0){
            V a=edge(i,random.FRandRange(.15,.92))+V(0,0,2);
            lake.Beam(a,a+V(0,random.FRandRange(18,68),0),1.6,0xc0ebe1,4);
        }
    }
    lake.Bake(this)->AddInstance(FTransform::Identity);
    auto scatter=[&](FName id,Shape& shape,int cull=13000){
        auto* batch=shape.Bake(this,cull);
        Batches.Add(id,batch);
        return batch;
    };
    Shape granite;
    granite.Crown({0,0,24},{72,56,65},0x99978c,6);
    granite.Crown({27,42,19},{42,39,41},0xc5bca4,5);
    auto* rocks=scatter(TEXT("Granite"),granite);
    Shape scrub;
    scrub.Crown({0,0,29},{64,54,49},0x578b42);
    scrub.Crown({17,-35,31},{36,36,37},0x83a840);
    auto* bushes=scatter(TEXT("Bush"),scrub);
    Shape flowers;
    for(int j=0;j<9;j++){
        V base(random.FRandRange(-34,34),random.FRandRange(-32,32),-5);
        V tip=base+V(random.FRandRange(-12,12),6,random.FRandRange(20,46));
        flowers.Beam(base,tip,3,0x69923d,3,.18);
        if(j%3==0) flowers.Crown(tip,{6,6,5},j==3?0xffae38:0xfff0cc,4);
    }
    auto* bloom=scatter(TEXT("Flowers"),flowers,6800);
    Shape grass;
    for(int j=0;j<8;j++){
        V base(random.FRandRange(-35,35),random.FRandRange(-30,30),-6);
        grass.Beam(base,base+V(random.FRandRange(-18,18),6,random.FRandRange(19,41)),5,j%2?0x729e43:0xbad05c,3,0);
    }
    auto* tufts=scatter(TEXT("Grass"),grass,5200);
    Shape log;
    log.Beam({0,-82,9},{0,82,9},10,0x82462b);
    log.Beam({0,22,10},{37,46,22},5,0xa46b3c);
    auto* twigs=scatter(TEXT("Twigs"),log,8500);
    TArray<UInstancedStaticMeshComponent*> forest;
    const int palette[]={0x347956,0x467c53,0x6da347,0x98b941,0x4e944f,0xb6c74a};
    for(int k=0;k<6;k++){
        Shape tree;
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
    bool solidTrees=false;
    auto place=[&](UInstancedStaticMeshComponent* batch,Point p,double scale){
        if(forest.Contains(batch)){
            if(!S.dryTreeSite(p)) return;
            if(S.fireside && !solidTrees) return;
            if(!S.fireside) for(auto& settler:S.people) if(settler.site.distance(p)<3.35) return;
            if(p.distance({0,0})<4.2) return;
        }
        FTransform pose=At(Ground(p),random.FRand()*360,scale);
        int32 id=batch->AddInstance(pose);
        if(forest.Contains(batch)) Trees.Add({batch,id,pose});
    };
    // Group crowns at the edges of the clearing; leave the central routes readable.
    for(Point centerPoint:std::array<Point,9>{{{-14,-8},{-7.5,-9},{-.5,-8.8},{6.5,-8.8},{14,-7},{-14,10},{-8,12},{2,12},{14,11}}}){
        for(int j=0;j<5;j++){
            Point spot{centerPoint.x+random.FRandRange(-1.6,1.6),centerPoint.y+random.FRandRange(-1.3,1.3)};
            if(Bank(spot.x,spot.y)<1.5) continue;
            if(j<2) place(forest[random.RandRange(0,5)],spot,random.FRandRange(.59,1.02));
            else place(bushes,spot,random.FRandRange(.8,1.4));
        }
    }
    Shape reeds;
    for(int side=-3;side<=3;side++){
        V tip(side*11.,side*6.,77.+side*5);
        reeds.Beam({side*7.,0,-8},tip,4,0x829343,4,.4);
        reeds.Beam(tip,tip+V(0,0,20),4,0x975120,5);
    }
    auto* rushes=scatter(TEXT("Reeds"),reeds,12500);
    place(rushes,S.resources[3],1);
    for(int j=0;j<8500;j++){
        Point a{random.FRandRange(-500,500),random.FRandRange(-500,500)};
        if(fabs(a.x)<100 && fabs(a.y)<100) continue;
        if(!S.reachable(a)) continue;
        switch(S.region(a)){
            case Ridge: place(rocks,a,random.FRandRange(1.3,5.));break;
            case Marsh: place(rushes,a,1.8);break;
            default: place(forest[j%6],a,random.FRandRange(.82,1.62));break;
        }
    }
    for(int j=0;j<1000;j++){
        double x=random.FRandRange(-500,500);
        if(!S.ford(x)) place(rushes,{x,S.channel(x)+(j%2?3.5:-3.5)},1.25);
    }
    for(int j=0;j<3100;j++){
        Point a{random.FRandRange(-128,128),random.FRandRange(-128,128)};
        if(Bank(a.x,a.y)<1.5 || (fabs(a.x)<15 && fabs(a.y)<13)) continue;
        if(!S.reachable(a)) continue;
        if(S.region(a)==Ridge) place(rocks,a,random.FRandRange(1,2.7));
        else if(S.region(a)==Marsh && j%2) place(rushes,a,1.2);
        else place(forest[random.RandRange(0,5)],a,random.FRandRange(.62,1.56));
        if(j%3==0) place(bushes,{a.x+1.6,a.y+1.2},1.2);
    }
    for(int j=0;j<5500;j++){
        double r=j<1900?33:124;
        Point a{random.FRandRange(-r,r),random.FRandRange(-r,r)};
        if(Bank(a.x,a.y)<.45 || (S.fireside && a.distance({})<4)) continue;
        bool inside=false;
        for(auto& settler:S.people) if(settler.site.distance(a)<2.4) inside=true;
        if(inside) continue;
        auto* batch=j%17==0?rocks:j%13==0?bushes:j%8==0?bloom:j%29==0?twigs:tufts;
        if(fabs(a.x)<15 && fabs(a.y-1.6*sin(.32*a.x)-.08*a.x)<1.2) continue;
        if(fabs(a.x)<15 && fabs(a.y)<13 && batch==rocks) continue;
        place(batch,a,random.FRandRange(.44,1.22));
    }
    for(int i=0;i<90;i++){
        solidTrees=true;
        auto a=S.trees[i].pos;
        place(forest[i%6],a,.92);
    }
    if(S.fireside){
        int kind=0;
        for(auto& item:S.woodland) for(auto point:item.second)
            place(forest[kind++%6],point,random.FRandRange(.7,1.35));
    }
    for(int i=0;i<90;i++){
        auto a=edge(i,.99);
        place(rocks,{a.Y/100,-a.X/100},random.FRandRange(.22,.78));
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
        place(bushes,a,1);
        place(fruit,a,1);
        a=S.resources[2];
        a.y+=i*.96;
        place(rocks,a,1.3);
        a=S.resources[3];
        a.x+=i*.61;
        place(tufts,a,2.7);
    }
}


// The last skin ring is also the first hair ring. Its edge clears both eyes
// and drops behind the ears, so there is no second scalp crossing the face.
static void SculptHead(Shape& body,int skin,int hair,int style){
    constexpr int sides=12;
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

void AGrove::Create(const Storm& S){
    for(TActorIterator<AStaticMeshActor> it(GetWorld());it;++it) it->SetActorHiddenInGame(true);
    for(TActorIterator<ADirectionalLight> it(GetWorld());it;++it) it->SetActorHiddenInGame(true);
    auto light=[this](FRotator rotation,float power,FLinearColor tint,bool shadow){
        auto* lamp=NewObject<UDirectionalLightComponent>(this);
        lamp->SetupAttachment(GetRootComponent());
        lamp->SetRelativeRotation(rotation);
        lamp->SetIntensity(power);
        lamp->SetLightColor(tint);
        lamp->SetCastShadows(shadow);
        lamp->SetForwardShadingPriority(shadow?1:0);
        lamp->SetLightSourceAngle(3);
        lamp->DynamicShadowDistanceMovableLight=11000;
        lamp->RegisterComponent();
        return lamp;
    };
    Sun=light({-51,131,0},7,{1,.87,.7},true);
    light({-63,-46,0},2.1,{.76,.91,1},false);
    light({-12,32,0},1.6,{.82,.91,1},false);
    light({-32,-141,0},1.8,{.66,.86,1},false);
    Mist=NewObject<UExponentialHeightFogComponent>(this);
    Mist->SetupAttachment(GetRootComponent());
    Mist->SetFogInscatteringColor({.48,.69,.78});
    Mist->SetStartDistance(1800);
    Mist->RegisterComponent();
    Landscape(S);
    if(S.fireside){
        Shape cloud;
        cloud.Crown({0,0,0},{960,960,620},0x788b9b,9);
        cloud.Crown({330,-230,160},{500,540,370},0x98abba,7);
        Batches.Add(TEXT("Uncharted"),cloud.Bake(this,130000));
        for(int kind:{Storm::Hare,Storm::Boar,Storm::Bear}){
            Shape animal;
            int coat=kind==Storm::Hare?0xbd9167:kind==Storm::Boar?0x623b27:0x362a25;
            animal.Crown({0,0,42},{47,24,26},coat,7);
            animal.Crown({38,0,54},{22,20,20},coat,7);
            animal.Crown({56,0,48},{11,12,9},0x291e18,6);
            for(double side:{-1.,1.}){
                animal.Crown({29,side*10,70},{6,5,kind==Storm::Hare?23.:8.},coat,6);
                animal.Crown({49,side*15,58},{4,4,4},0x121419,5);
                if(kind==Storm::Boar) animal.Beam({52,side*10,43},{65,side*16,60},3,0xffefcf);
                for(double foot:{-26.,26.}) animal.Beam({foot,side*13,36},{foot,side*13,3},9,coat);
            }
            Batches.Add(*FString::Printf(TEXT("Fauna%d"),kind),animal.Bake(this,20000));
        }
    }
    using namespace SettlerPalette;
    for(int i=0;i<S.size();i++){
        Shape body;
        int style=S.people[i].style;
        int flesh=skin[style%4],locks=hair[(style*3+style/4)%4];
        body.Beam({0,0,65},{0,0,122},31,cloth[style],7,.83);
        body.Beam({0,0,83},{0,0,91},30,0x583929,7,.98);
        body.Beam({0,0,121},{0,0,132},12,flesh);
        SculptHead(body,flesh,locks,style);
        auto* torso=body.Bake(this,22000);
        Batches.Add(*FString::Printf(TEXT("Body%d"),i),torso);
        torso->AddInstance(FTransform::Identity);
        Shape arm;
        arm.Beam({0,0,0},{0,0,-23},10,cloth[style]);
        arm.Beam({0,0,-23},{4,0,-48},8,flesh);
        arm.Crown({5,0,-49},{9,9,10},flesh,5);
        auto* sleeves=arm.Bake(this,22000);
        Batches.Add(*FString::Printf(TEXT("Arms%d"),i),sleeves);
        for(int side=0;side<2;side++) sleeves->AddInstance(FTransform::Identity);
    }
    if(S.fireside){
        Shape hearth,flames;
        for(int k=0;k<12;k++){
            double a=k*PI/6;
            hearth.Crown({59*cos(a),59*sin(a),8},{17,15,12},k%2?0x64615c:0x867869,6);
            if(k<6) hearth.Beam({45*cos(a*2),45*sin(a*2),9},{0,0,35},9,0x56372a,6);
            flames.Crown({19*cos(a),19*sin(a),30},{14,14,25.+k%4*7},k%2?0xff8024:0xffb226,5);
        }
        flames.Crown({0,0,46},{17,17,42},0xffdd64,6);
        hearth.Bake(this,22000)->AddInstance(At(Ground({})));
        auto* fire=flames.Bake(this,22000);
        Batches.Add(TEXT("Fire"),fire);
        fire->AddInstance(At(Ground({})));
    }
    Shape leg;
    leg.Beam({0,0,0},{0,0,-51},11,0x423c39);
    leg.Beam({0,0,-46},{0,0,-64},12,0x72442c);
    leg.Beam({0,0,-60},{15,0,-60},9,0x583922);
    Batches.Add(TEXT("Boots"),leg.Bake(this,22000));
    Shape pole;
    pole.Beam({0,-100,0},{0,100,0},9,0x865030,7);
    for(int side:{-1,1}) pole.Beam({0,99.*side,0},{0,101.*side,0},8,0xe3b577);
    Batches.Add(TEXT("Pole"),pole.Bake(this,22000));
    Shape timber;
    timber.Beam({0,-100,0},{0,100,0},8,0x925439,7);
    Batches.Add(TEXT("Stocks"),timber.Bake(this,10000));
    for(auto& tree:S.trees) for(int j=0;j<tree.stock;j++)
        Batches[TEXT("Stocks")]->AddInstance(At(Ground(tree.pos)+V((j%3)*16,0,10+j/3*14),j*5,.75));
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
        puddles.Crown(center,{52,34,4},0x6f9696,7);
        puddles.Beam(center+V(0,0,5),center+V(0,24,5),1.2,0xa2c8ce);
        wind.Beam(center+V(0,0,135),center+V(28,114,142),1.4,0xc2ded9);
    }
    auto layer=[&](FName key,Shape& shape){
        auto* batch=shape.Bake(this);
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

void AGrove::Shelter(int i,int phase,V origin,const Person& p){
    FName key=*FString::Printf(TEXT("Hut%d"),i);
    if(auto** old=Batches.Find(key)) (*old)->DestroyComponent();
    Shape house;
    constexpr int Bark=0x73432a;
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
            house.Beam({-135,y,229},{142,y,66},16,p.styleRoof==1?0xa8623d:p.styleRoof==2?0x937943:j%2?0xc27b37:0xdb9d4c,5);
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
        for(int j=0;j<2;j++){
            double y=j*140-70;
            house.Beam({-91,y,11},{70,y,11},43,0xe6b669,4);
            house.Beam({-74,y-42,40},{-74,y+42,40},13,0x964732,6);
        }
    }
    // Each improvement comes from the owner's actual completed inventory.
    int trim=p.styleTrim%2?0xd46439:0x398993;
    int planks=p.styleWall%2?0x996244:0xb28050;
    int deck=p.house==Cabin?55:0;
    if(phase>=4){
        for(int j=0;j<13;j++){
            double x=j*16-96;
            house.Beam({x,-153,deck+1.},{x,153,deck+1.},11,p.styleFloor?0x9d6943:0xb68251,4);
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
    if(p.furniture[Screen]) for(int j=0;j<14;j++)
        house.Beam({-80.+j*17,195,-10},{-89.+j*17,195,99.+j%3*8},10,0xa26838,5);
    if(p.furniture[Hearth]){
        for(int j=0;j<9;j++) house.Crown({-216+44*cos(j*.698),44*sin(j*.698),10},{17,15,17},0x665c56);
        house.Beam({-215,0,9},{-210,0,79},28,0xff6821,6,0);
        house.Beam({-227,0,9},{-230,0,55},15,0xffc539,5,0);
    }
    if(p.furniture[Roll]) house.Beam({-100,-100,59},{-100,-25,59},19,0xc28454);
    if(p.furniture[Mat]) for(int j=0;j<10;j++)
        house.Beam({-126.-j*6,-51,9},{-126.-j*6,51,9},4,j%3?0xddb66c:trim);
    if(p.furniture[Rack]){
        for(double y:{-90.,90.}) house.Beam({155,y,-7},{155,y,119},7,Bark);
        for(int j=0;j<3;j++) house.Beam({155,-95,20.+j*36},{155,95,20.+j*36},11,planks);
    }
    if(p.furniture[Post]){
        house.Beam({-160,183,-15},{-160,183,161},14,Bark);
        for(int j=0;j<5;j++) house.Crown({-160,183,82.+j*18},{19,19,11},j%2?trim:0xf3cb8c);
    }
    if(p.furniture[Pot]){
        house.Beam({-156,-174,0},{-156,-174,38},19,0xad5132,8,1.35);
        house.Crown({-156,-174,45},{22,23,17},0x538537);
        for(int j=-1;j<2;j++) house.Crown({-155.+j*12,-174,63.+j*5},{7,8,7},0xffbd3d);
    }
    if(p.furniture[Hanging]) for(int j=0;j<6;j++)
        house.Beam({-135,32.+j*12,154},{-135,32.+j*12,215},8,j%3?trim:0xfce7af,4);
    if(phase==6) for(int j=0;j<3;j++)
        house.Beam({-135,-191,248.-j*4},{-135,191,248.-j*4},10,0x91512e);
    Batches.Add(key,house.Bake(this));
    Batches[key]->AddInstance(At(origin,(i%3-1)*11.+(i<4?18:158)));
}

void AGrove::SetRange(int metres){
    TInlineComponentArray<UInstancedStaticMeshComponent*> batches(this);
    for(auto* batch:batches) if(batch->ComponentHasTag(TEXT("Scenery"))){
        batch->SetCullDistances(0,metres*100);
        batch->MarkRenderStateDirty();
    }
}

void AGrove::ClearSight(V eye,V aim,bool follow){
    if(Tracking==follow && eye.Equals(PreviousEye,1) && aim.Equals(PreviousAim,1)) return;
    PreviousEye=eye;
    PreviousAim=aim;
    Tracking=follow;
    double distance=(eye-aim).Size();
    const bool clear=follow || distance<2200;
    if(!clear && !Concealed) return;
    for(auto& tree:Trees){
        V base=tree.Pose.GetLocation();
        if(!tree.Hidden && (base-(follow?aim:eye)).SizeSquared()>FMath::Square(2000.)) continue;
        double scale=tree.Pose.GetScale3D().X;
        V crown=base+V(0,0,350*scale);
        bool obstructs=clear && FMath::PointDistToSegment(crown,eye,aim)<224*scale;
        if(obstructs==tree.Hidden) continue;
        Concealed+=obstructs?1:-1;
        tree.Hidden=obstructs;
        FTransform pose=tree.Pose;
        if(obstructs) pose.AddToTranslation(V(0,0,-3000));
        tree.Mesh->UpdateInstanceTransform(tree.Index,pose,false,true);
    }
}

void AGrove::Sync(const Storm& S,double delta,V target,int rate){
    Deferred+=delta;
    if(LastTime==S.time && delta>0 && Deferred<(rate>=25?1./24:1./60)) return;
    delta=Deferred;
    Deferred=0;

    if(S.time!=LastTime){
        Blend=LastTime<0 || !rate?1:0;
        for(int i=0;i<S.size();i++) From[i]=Last[i];
        bool flood=S.rain() && S.biome==Marsh && S.intensity>=.7;
        Batches[TEXT("Flood")]->SetVisibility(flood);
        Batches[TEXT("Wind")]->SetVisibility(S.windy());
        Batches[TEXT("Puddles")]->SetVisibility(S.mud>.33);
        if(StockRevision!=S.stockRevision){
            StockRevision=S.stockRevision;
            TArray<FTransform> stock;
            for(auto& tree:S.trees) for(int j=0;j<tree.stock;j++)
                stock.Add(At(Ground(tree.pos)+V((j%3)*16,0,10+j/3*14),j*5,.75));
            auto* logs=Batches[TEXT("Stocks")];
            logs->ClearInstances();
            logs->AddInstances(stock,false);
        }
        Sun->SetIntensity(S.rain()?float(5-3.75*S.intensity):S.freeze()?2.6f:S.windy()?4.f:S.time>=S.start-120 && S.time<S.start?3.8f:7.f);
        Sun->SetLightColor(S.freeze()?FLinearColor(.51,.73,1):S.rain()?FLinearColor(.65,.82,1):FLinearColor(1,.87,.7));
        Mist->SetFogDensity(S.rain()?.046f:.009f);
        if(S.fireside){
            auto* veil=Batches[TEXT("Uncharted")];
            if(LastTime<0 || Chart!=S.explored){
                Chart=S.explored;
                veil->ClearInstances();
                TArray<FTransform> fogTiles;
                for(int y=0;y<Storm::chartWidth;++y) for(int x=0;x<Storm::chartWidth;++x){
                    auto spot=Storm::centreOfCell(x,y);
                    if(!S.revealed(spot)) fogTiles.Add(At(Ground(spot)+V(0,0,515)));
                }
                veil->AddInstances(fogTiles,false);
            }
            for(int kind:{Storm::Hare,Storm::Boar,Storm::Bear}){
                auto* animals=Batches[*FString::Printf(TEXT("Fauna%d"),kind)];
                animals->ClearInstances();
                for(auto& b:S.beasts) if(b.kind==kind && S.revealed(b.pos) && S.time>=b.awayUntil)
                    animals->AddInstance(At(Ground(b.pos),0,kind==Storm::Hare?.55:kind==Storm::Bear?1.65:1.));
            }
        }
        LastTime=S.time;
    }
    Clock+=delta;
    Blend=FMath::Min(1.,Blend+delta*rate);
    if(auto* fire=Batches.FindRef(TEXT("Fire")))
        fire->UpdateInstanceTransform(0,At(Ground({}),Clock*26,1+.07*sin(Clock*13)),false,true);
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
    TArray<FTransform> boots,loads;
    for(int i=0;i<S.size();i++){
        auto& p=S.people[i];
        V site=Ground(p.site);
        int phase=(p.work+29)/30+int(p.furniture.to_ulong())*10;
        if(phase!=Stage[i]){
            Stage[i]=phase;
            Shelter(i,phase%10,site,p);
        }
        for(int j=p.work/30;j<p.wood && phase<6;j++)
            loads.Add(At(site+V(-150,0,12+18*j)));
        auto* building=Batches.FindRef(*FString::Printf(TEXT("Hut%d"),i));
        if(building){
            V relative=GetWorld()->GetFirstPlayerController()->PlayerCameraManager->GetCameraLocation();
            bool obstruct=(target-site).Size2D()<185 && (Tracking || (relative-target).Size()<1550);
            building->SetVisibility(!obstruct);
        }
        V pos=Ground(p.pos);
        if(!S.fireside && p.task==Sleep && S.covered(i)){
            int home=S.place(i);
            pos=Ground(S.people[home].site)+FRotator(0,(home%3-1)*11.+(home<4?18:158),0).RotateVector(V(-68,home==i?-70:70,15));
        }
        if((p.task==Build || p.job.type>=100) && p.pos.distance(p.site)<.3){
            double facing=(i%3-1)*11.+(i<4?18:158);
            pos=site+FRotator(0,facing,0).RotateVector(V(-164,47,0));
            pos.Z=Height(pos.Y*.01,-pos.X*.01);
        }
        if(!S.fireside && p.partner>=0 && p.task==Carry) pos.Y+=p.source<0?55:-55;
        if(Last[i].IsZero()) Heading[i]=atan2(p.pos.y,-p.pos.x)*180/PI;
        if(p.task==Build || p.job.type>=100) Heading[i]=(i%3-1)*11.+(i<4?18:158);
        if(Last[i].IsZero() || (Last[i]-pos).Size()>450) From[i]=Last[i]=pos;
        V offset=pos-Last[i];
        bool walking=offset.Size()>3;
        if(walking) Heading[i]=offset.Rotation().Yaw;
        else if(S.fireside) Heading[i]=90+S.facing[i]*180/PI;
        Last[i]=FMath::Lerp(From[i],pos,Blend);
        bool speaking=S.hold && S.transcript.back().actor==i;
        int tone=speaking?S.transcript.back().tone:0;
        if(S.talking()){
            int other=i==S.initiator?S.listener:S.initiator;
            V look=Ground(other<0?Point{}:S.people[other].pos);
            if(S.participant(i)) Heading[i]=(look-Last[i]).Rotation().Yaw;
        }
        bool rest=p.task==Rest || (p.task==Sleep && S.covered(i));
        double swing=walking?sin(Clock*10+i)*28:0;
        FTransform root=At(Last[i]+V(0,0,rest?-46:3+fabs(swing)*.11),Heading[i]);
        if(speaking){
            double beat=sin(Clock*(tone<0?12:7));
            root.SetRotation(FRotator(tone<0?-8:3*beat,Heading[i]+(tone<0?10*beat:0),tone>0?4*beat:0).Quaternion());
            root.AddToTranslation(V(0,0,tone>0?5*fabs(beat):0));
        }
        auto* torso=Batches[*FString::Printf(TEXT("Body%d"),i)];
        auto* arms=Batches[*FString::Printf(TEXT("Arms%d"),i)];
        torso->UpdateInstanceTransform(0,root,false,true);
        for(int side:{-1,1}){
            double reach=p.load||p.task==Carry?68:p.task==Build||p.job.type>=100?64+40*sin(Clock*7):p.job.type>=0?45+20*sin(Clock*5+side):side*swing;
            if(speaking) reach=(side>0 || tone!=0)?(tone<0?86:tone>0?56:33)+18*sin(Clock*8+side):0;
            FTransform sleeve(FRotator(reach,0,0),V(0,side*30.,112));
            arms->UpdateInstanceTransform((side+1)/2,sleeve*root,false,side==1);
            boots.Add(FTransform(FRotator(rest?85:-side*swing,0,0),V(0,side*13.,65))*root);
        }
        if(p.load) loads.Add(At(Last[i]+V(0,p.load==3?55:0,105),0,p.load==3?1.:.55));
    }
    auto update=[&](FName key,TArray<FTransform>& transforms){
        auto* batch=Batches[key];
        if(batch->GetInstanceCount()==transforms.Num()){
            if(transforms.Num()) batch->BatchUpdateInstancesTransforms(0,transforms,false,true);
        } else {
            batch->ClearInstances();
            batch->AddInstances(transforms,false);
        }
    };
    update(TEXT("Boots"),boots);
    update(TEXT("Pole"),loads);
}
