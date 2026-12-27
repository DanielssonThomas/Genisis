#pragma once
#include "MeshDescriptionBuilder.h"
#include "StaticMeshAttributes.h"
#include "Engine/StaticMesh.h"
#include "StaticMeshResources.h"
#include "Components/InstancedStaticMeshComponent.h"

// Coordinates are centimetres. Each triangle has independent corners for flat normals.
namespace Meadow {
using V=FVector;
struct Shape {
    FMeshDescription Mesh;
    // Curved sections share an analytic shading frame across adjacent triangles.
    template<class Surface>
    void Sweep(int sides,int rows,int color,Surface point){
        TArray<FVertexInstanceID> rings;
        rings.Reserve((rows+1)*sides);
        FLinearColor tint=FLinearColor::FromSRGBColor(FColor(color>>16,color>>8,color,255));
        constexpr double h=.001;
        for(int j=0;j<=rows;j++) for(int i=0;i<sides;i++){
            double a=2*PI*i/sides,t=double(j)/rows;
            V p=point(a,t);
            V tangent=(point(a+h,t)-point(a-h,t)).GetSafeNormal();
            V along=point(a,FMath::Min(1.,t+h))-point(a,FMath::Max(0.,t-h));
            V n=(tangent^along).GetSafeNormal();
            auto id=Builder.AppendInstance(Builder.AppendVertex(p));
            Builder.SetInstanceTangentSpace(id,n,tangent,1);
            Builder.SetInstanceColor(id,FVector4f(tint.R,tint.G,tint.B,1));
            Builder.SetInstanceUV(id,FVector2D(p.X,p.Y)*.01);
            rings.Add(id);
        }
        for(int j=0;j<rows;j++) for(int i=0;i<sides;i++){
            int a=j*sides+i,b=j*sides+(i+1)%sides;
            Builder.AppendTriangle(rings[a],rings[b+sides],rings[b],Group);
            Builder.AppendTriangle(rings[a],rings[a+sides],rings[b+sides],Group);
        }
    }
    void Oval(V center,V radius,int color,int sides=20){
        Sweep(sides,sides/2,color,[&](double a,double t){
            double lat=(t-.5)*(PI-.002);
            return center+radius*V(cos(a)*cos(lat),sin(a)*cos(lat),sin(lat));
        });
    }
    FMeshDescriptionBuilder Builder;
    FPolygonGroupID Group;
    Shape(){
        FStaticMeshAttributes(Mesh).Register();
        Builder.SetMeshDescription(&Mesh);
        Builder.SetNumUVLayers(1);
        Group=Builder.AppendPolygonGroup(TEXT("Meadow"));
    }
    void Face(V a,V b,V c,int rgb,double light=1,int second=-1,int third=-1){
        V n=((b-a)^(c-a)).GetSafeNormal();
        V tangent=(b-a).GetSafeNormal();
        auto corner=[&](V point,int color){
            FLinearColor tint=FLinearColor::FromSRGBColor(FColor(color>>16,color>>8,color,255))*light;
            auto id=Builder.AppendInstance(Builder.AppendVertex(point));
            Builder.SetInstanceTangentSpace(id,n,tangent,1);
            Builder.SetInstanceColor(id,FVector4f(tint.R,tint.G,tint.B,1));
            Builder.SetInstanceUV(id,FVector2D(point.X,point.Y)*.01);
            return id;
        };
        Builder.AppendTriangle(corner(a,rgb),corner(c,third<0?rgb:third),corner(b,second<0?rgb:second),Group);
    }
    void Quad(V a,V b,V c,V d,int color){
        Face(a,b,c,color);
        Face(a,c,d,color);
    }
    // Chamfered cross section, with the wide face aligned to the roof or floor.
    void Board(V a,V b,double w,double h,int color){
        V axis=(b-a).GetSafeNormal(),across=(V::UpVector^axis).GetSafeNormal(),up=axis^across;
        double e=FMath::Min(1.6,h*.4);
        FVector2D outline[]={{-w+e,-h},{w-e,-h},{w,-h+e},{w,h-e},{w-e,h},{-w+e,h},{-w,h-e},{-w,-h+e}};
        auto offset=[&](int i){return across*outline[i].X+up*outline[i].Y;};
        for(int i=0;i<8;i++){
            V s=offset(i),t=offset((i+1)%8);
            Face(a,a+t,a+s,color,.78);
            Face(b,b+s,b+t,color,.78);
            Quad(a+s,a+t,b+t,b+s,color);
        }
    }
    int BeamSides=0;
    void Beam(V a,V b,double r,int color,int sides=6,double taper=1){
        if(sides>=5) sides=FMath::Max(sides,BeamSides);
        V u,v;
        (b-a).GetSafeNormal().FindBestAxisVectors(u,v);
        if(((u^v)|(b-a))<0) v=-v;
        auto ring=[&](int i){double t=2*PI*i/sides+.785398;return (u*cos(t)+v*sin(t))*r;};
        for(int i=0;i<sides;i++){
            V s=ring(i),t=ring(i+1);
            Face(a,a+t,a+s,color);
            Face(a+s,a+t,b+s*taper,color);
            if(taper>0){
                Face(b,b+s*taper,b+t*taper,color,1.13);
                Face(a+t,b+t*taper,b+s*taper,color);
            }
        }
    }
    void Crown(V center,V radius,int color,int count=7){
        auto ring=[&](int i,bool high){
            double t=2*PI*(i+(high?.37:0))/count;
            return center+radius*V(cos(t)*(high?.84:1),sin(t)*(high?.84:1),high?.46:-.32);
        };
        for(int i=0;i<count;i++){
            V a=ring(i,false),b=ring(i+1,false),c=ring(i+1,true),d=ring(i,true);
            Face(center-V(0,0,radius.Z),b,a,color,.78);
            Face(a,b,c,color,.94);
            Face(a,c,d,color);
            Face(d,c,center+V(0,0,radius.Z),color,1.12);
        }
    }
    UInstancedStaticMeshComponent* Bake(AActor* actor,int cull=0,const TCHAR* surface=TEXT("/Game/Art/Meadow.Meadow"),const Shape* distant=nullptr){
        auto* batch=NewObject<UInstancedStaticMeshComponent>(actor);
        auto* mesh=NewObject<UStaticMesh>(batch);
        auto* mat=LoadObject<UMaterialInterface>(nullptr,surface);
        mesh->GetStaticMaterials().Add(FStaticMaterial(mat,TEXT("Meadow")));
        // Facets use planar UVs at one unit per metre, even without editor build data.
        mesh->GetStaticMaterials()[0].UVChannelData=FMeshUVChannelInfo(100.f);
        UStaticMesh::FBuildMeshDescriptionsParams params;
        params.bBuildSimpleCollision=false;
        params.bFastBuild=true;
        params.bAllowCpuAccess=false;
        TArray<const FMeshDescription*> levels{&Mesh};
        if(distant) levels.Add(&distant->Mesh);
        mesh->BuildFromMeshDescriptions(levels,params);
        if(distant) mesh->GetRenderData()->ScreenSize[1].Default=.065f;
        batch->SetStaticMesh(mesh);
        batch->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        batch->SetupAttachment(actor->GetRootComponent());
        if(cull>0){
            batch->ComponentTags.Add(TEXT("Scenery"));
            batch->SetCullDistances(0,50000);
        }
        batch->RegisterComponent();
        return batch;
    }
};
inline FTransform At(V pos,double yaw=0,double size=1){
    return FTransform(FRotator(0,yaw,0),pos,V(size));
}
}
