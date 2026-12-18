#include "CoreMinimal.h"
#include "Engine/StaticMesh.h"
#include "StaticMeshAttributes.h"
#include "MeshDescription.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInterface.h"
#include "GameFramework/Actor.h"

void AddCampusPlates(AActor* Owner)
{
    auto* Mat=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Promenade/Finishes/M_Enamel.M_Enamel"));
    if(!Mat)return;
    FMeshDescription D;
    FStaticMeshAttributes At(D);At.Register();
    auto UV=At.GetVertexInstanceUVs();UV.SetNumChannels(1);
    auto G=D.CreatePolygonGroup();
    At.GetPolygonGroupMaterialSlotNames()[G]=FName(TEXT("Plaque"));
    auto Quad=[&](float L,float T,float R,float B,float Depth,FColor Color){
        TArray<FVertexInstanceID> Points;
        for(auto P:{FVector2f(L,T),FVector2f(R,T),FVector2f(R,B),FVector2f(L,B)}){
            auto V=D.CreateVertex();
            At.GetVertexPositions()[V]=FVector3f((P.X-320)/6.4f,Depth,(77-P.Y)/6.4f);
            auto I=D.CreateVertexInstance(V);
            At.GetVertexInstanceNormals()[I]=FVector3f(0,1,0);
            At.GetVertexInstanceTangents()[I]=FVector3f(1,0,0);
            At.GetVertexInstanceBinormalSigns()[I]=1;
            At.GetVertexInstanceColors()[I]=FVector4f(FLinearColor::FromSRGBColor(Color));
            UV.Set(I,0,P/640.f);Points.Add(I);
        }
        D.CreatePolygon(G,Points);
        Swap(Points[1],Points[3]);D.CreatePolygon(G,Points);
    };
    const FColor Brass(213,176,104),Green(22,53,49);
    Quad(0,0,640,154,0,Brass);Quad(5,5,635,149,.16f,Green);
    Quad(23,82,617,84,.26f,Brass);
    #include "Foundry.inl"
    for(auto& R:Runs)Quad(R[0],R[2],R[1],R[2]+1,.38f,FColor(255,235,184));
    auto* Mesh=NewObject<UStaticMesh>(Owner);
    Mesh->GetStaticMaterials().Add(FStaticMaterial(Mat,FName(TEXT("Plaque"))));
    UStaticMesh::FBuildMeshDescriptionsParams Options;
    Options.bFastBuild=true;Options.bBuildSimpleCollision=false;
    Mesh->BuildFromMeshDescriptions({&D},Options);
    auto Plate=[&](double X,double Y,double Z,double Width){
        auto* Part=NewObject<UStaticMeshComponent>(Owner);
        Part->SetStaticMesh(Mesh);Part->SetMaterial(0,Mat);Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Part->SetCastShadow(false);
        Part->SetWorldLocation(FVector(X*100,-Y*100,Z*100));
        Part->SetWorldScale3D(FVector(Width));Part->SetCullDistance(3800);
        Part->RegisterComponent();
    };
    Plate(8.431,-3.713,1.71,1.48);
    Plate(1.34,22.31,.787,.83);
    for(auto XY:{FVector2D(-29.873,14.01),FVector2D(29.671,13.51),FVector2D(29.7,85.69),FVector2D(-28.896,95),FVector2D(-30.61,175.234),FVector2D(36.73,176.26),FVector2D(111.49,186.97),FVector2D(98.67,240.76),FVector2D(-131.05,186.81),FVector2D(-118.03,262.8),FVector2D(186.17,116.2),FVector2D(282.23,178.64),FVector2D(-225.21,50.76),FVector2D(155.21,288.467)})
        Plate(XY.X,XY.Y-.096,1.855,.89);
}
