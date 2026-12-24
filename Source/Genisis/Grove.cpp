#include "Grove.h"
#include "Facets.h"
#include "Engine/World.h"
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
    double t=atan2(y-4,x+21);
    return std::hypot((x+21)*.82,y-4)-4.5-.46*sin(3*t)-.22*cos(7*t);
}

double AGrove::Height(double x,double y){
    double hills=sin(x*.14)*65+cos(y*.16)*72+sin((x+y)*.32)*23+sin(x*.044)*310;
    double shore=Bank(x,y);
    return FMath::Lerp(FMath::Clamp(shore*52.,-105.,38.),hills,FMath::SmoothStep(1.,9.,shore));
}

V AGrove::Ground(Point p){return {-p.y*100,p.x*100,Height(p.x,p.y)};}

void AGrove::Landscape(const Storm& S){
    FRandomStream random(157);
    Shape land;
    auto vertex=[](int x,int y){
        double east=x*.01+.24*sin(x*5.31+y*2.7);
        double south=y*.01+.21*cos(y*3.13-x*1.1);
        return Ground({east,south});
    };
    for(int x=-13200;x<13200;x+=75) for(int y=-13200;y<13200;y+=75){
        V a=vertex(x,y),b=vertex(x+75,y),c=vertex(x+75,y+75),d=vertex(x,y+75);
        auto pigment=[&](V point){
            double east=point.Y*.01,south=-point.X*.01;
            double shore=Bank(east,south);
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
    auto place=[&](UInstancedStaticMeshComponent* batch,Point p,double scale){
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
    for(int j=0;j<3100;j++){
        Point a{random.FRandRange(-128,128),random.FRandRange(-128,128)};
        if(Bank(a.x,a.y)<1.5 || (fabs(a.x)<15 && fabs(a.y)<13)) continue;
        place(forest[random.RandRange(0,5)],a,random.FRandRange(.62,1.56));
        if(j%3==0) place(bushes,{a.x+1.6,a.y+1.2},1.2);
    }
    for(int j=0;j<5500;j++){
        double r=j<1900?33:124;
        Point a{random.FRandRange(-r,r),random.FRandRange(-r,r)};
        if(Bank(a.x,a.y)<.45) continue;
        bool inside=false;
        for(auto& settler:S.people) if(settler.site.distance(a)<2.4) inside=true;
        if(inside) continue;
        auto* batch=j%17==0?rocks:j%13==0?bushes:j%8==0?bloom:j%29==0?twigs:tufts;
        if(fabs(a.x)<15 && fabs(a.y-1.6*sin(.32*a.x)-.08*a.x)<1.2) continue;
        if(fabs(a.x)<15 && fabs(a.y)<13 && batch==rocks) continue;
        place(batch,a,random.FRandRange(.44,1.22));
    }
    for(int i=0;i<90;i++){
        auto a=S.trees[i].pos;
        if(Bank(a.x,a.y)>1.4) place(forest[i%6],a,.92);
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
    const int cloth[]={0xce5b34,0x317a91,0xf0ac38,0x9e4440,0x557852,0x655984,0x228575,0xd78a52};
    const int hair[]={0x4c3025,0xa84b23,0xe6b155,0x382629};
    const int skin[]={0xffc18b,0xb96e45,0xf1ad78,0x965538};
    for(int i=0;i<8;i++){
        Shape body;
        int flesh=skin[i%4],locks=hair[(i*3+i/4)%4];
        body.Beam({0,0,65},{0,0,122},31,cloth[i],7,.83);
        body.Beam({0,0,83},{0,0,91},30,0x583929,7,.98);
        body.Beam({0,0,121},{0,0,132},12,flesh);
        SculptHead(body,flesh,locks,i);
        auto* torso=body.Bake(this);
        Batches.Add(*FString::Printf(TEXT("Body%d"),i),torso);
        torso->AddInstance(FTransform::Identity);
        Shape arm;
        arm.Beam({0,0,0},{0,0,-23},10,cloth[i]);
        arm.Beam({0,0,-23},{4,0,-48},8,flesh);
        arm.Crown({5,0,-49},{9,9,10},flesh,5);
        auto* sleeves=arm.Bake(this);
        Batches.Add(*FString::Printf(TEXT("Arms%d"),i),sleeves);
        for(int side=0;side<2;side++) sleeves->AddInstance(FTransform::Identity);
    }
    Shape leg;
    leg.Beam({0,0,0},{0,0,-51},11,0x423c39);
    leg.Beam({0,0,-46},{0,0,-64},12,0x72442c);
    leg.Beam({0,0,-60},{15,0,-60},9,0x583922);
    Batches.Add(TEXT("Boots"),leg.Bake(this));
    Shape pole;
    pole.Beam({0,-100,0},{0,100,0},9,0x865030,7);
    for(int side:{-1,1}) pole.Beam({0,99.*side,0},{0,101.*side,0},8,0xe3b577);
    Batches.Add(TEXT("Pole"),pole.Bake(this));
    Shape timber;
    timber.Beam({0,-100,0},{0,100,0},8,0x925439,7);
    Batches.Add(TEXT("Stocks"),timber.Bake(this,10000));
    for(auto& tree:S.trees) for(int j=0;j<tree.stock;j++)
        Batches[TEXT("Stocks")]->AddInstance(At(Ground(tree.pos)+V((j%3)*16,0,10+j/3*14),j*5,.75));
    Shape rain;
    FRandomStream random(32);
    for(int j=0;j<1450;j++){
        V a(random.FRandRange(-2600,2600),random.FRandRange(-2600,2600),random.FRandRange(0,2000));
        rain.Beam(a,a+V(-13,4,58),1.35,0xb6d6ee,3);
    }
    Batches.Add(TEXT("Rain"),rain.Bake(this));
}

void AGrove::Shelter(int i,int phase,V origin){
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
            house.Beam({-135,y,229},{142,y,66},16,j%2?0xc27b37:0xdb9d4c,5);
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
    if(phase==6) for(int j=0;j<3;j++)
        house.Beam({-135,-191,248.-j*4},{-135,191,248.-j*4},10,0x91512e);
    Batches.Add(key,house.Bake(this));
    Batches[key]->AddInstance(At(origin,(i%3-1)*11.+(i<4?18:158)));
}

void AGrove::ClearSight(V eye,V aim){
    if(eye.Equals(PreviousEye,1)) return;
    PreviousEye=eye;
    double distance=(eye-aim).Size();
    for(auto& tree:Trees){
        V base=tree.Pose.GetLocation();
        if(!tree.Hidden && (base-eye).SizeSquared()>FMath::Square(2000.)) continue;
        double scale=tree.Pose.GetScale3D().X;
        V crown=base+V(0,0,350*scale);
        bool obstructs=distance<2200 && FMath::PointDistToSegment(crown,eye,aim)<224*scale;
        if(obstructs==tree.Hidden) continue;
        tree.Hidden=obstructs;
        FTransform pose=tree.Pose;
        if(obstructs) pose.AddToTranslation(V(0,0,-3000));
        tree.Mesh->UpdateInstanceTransform(tree.Index,pose,false,true);
    }
}

void AGrove::Sync(const Storm& S,double delta,V target){

    if(S.time!=LastTime){
        TArray<FTransform> stock;
        for(auto& tree:S.trees) for(int j=0;j<tree.stock;j++)
            stock.Add(At(Ground(tree.pos)+V((j%3)*16,0,10+j/3*14),j*5,.75));
        auto* logs=Batches[TEXT("Stocks")];
        if(logs->GetInstanceCount()!=stock.Num()){
            logs->ClearInstances();
            logs->AddInstances(stock,false);
        }
        Sun->SetIntensity(S.rain()?1.25f:S.time>=S.start-120 && S.time<S.start?3.8f:7.f);
        Mist->SetFogDensity(S.rain()?.046f:.009f);
        LastTime=S.time;
    }
    Clock+=delta;
    auto* drops=Batches[TEXT("Rain")];
    drops->SetCastShadow(false);
    drops->SetVisibility(S.rain());
    if(S.rain()){
        drops->ClearInstances();
        for(int j=0;j<2;j++) drops->AddInstance(At(target+V(0,0,2000*j-fmod(Clock*970,2000.))));
    }
    TArray<FTransform> boots,loads;
    for(int i=0;i<8;i++){
        auto& p=S.people[i];
        V site=Ground(p.site);
        int phase=(p.work+29)/30;
        if(phase!=Stage[i]){
            Stage[i]=phase;
            Shelter(i,phase,site);
        }
        for(int j=p.work/30;j<p.wood && phase<6;j++)
            loads.Add(At(site+V(-150,0,12+18*j)));
        V pos=Ground(p.pos);
        if(p.task==Sleep && S.covered(i)){
            int home=S.place(i);
            pos=Ground(S.people[home].site)+FRotator(0,(home%3-1)*11.+(home<4?18:158),0).RotateVector(V(-68,home==i?-70:70,15));
        }
        if(p.task==Build && p.pos.distance(p.site)<.3){
            double facing=(i%3-1)*11.+(i<4?18:158);
            pos=site+FRotator(0,facing,0).RotateVector(V(-164,47,0));
            pos.Z=Height(pos.Y*.01,-pos.X*.01);
        }
        if(p.partner>=0 && p.task==Carry) pos.Y+=p.source<0?55:-55;
        if(Last[i].IsZero()) Heading[i]=atan2(p.pos.y,-p.pos.x)*180/PI;
        if(p.task==Build) Heading[i]=(i%3-1)*11.+(i<4?18:158);
        if(Last[i].IsZero() || (Last[i]-pos).Size()>450) Last[i]=pos;
        V offset=pos-Last[i];
        bool walking=offset.Size()>3;
        if(walking) Heading[i]=offset.Rotation().Yaw;
        Last[i]=FMath::VInterpTo(Last[i],pos,delta,9);
        bool rest=p.task==Rest || (p.task==Sleep && S.covered(i));
        double swing=walking?sin(Clock*10+i)*28:0;
        FTransform root=At(Last[i]+V(0,0,rest?-46:3+fabs(swing)*.11),Heading[i]);
        auto* torso=Batches[*FString::Printf(TEXT("Body%d"),i)];
        auto* arms=Batches[*FString::Printf(TEXT("Arms%d"),i)];
        torso->UpdateInstanceTransform(0,root,false,true);
        for(int side:{-1,1}){
            double reach=p.load||p.task==Carry?68:p.task==Build?64+40*sin(Clock*7):side*swing;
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
