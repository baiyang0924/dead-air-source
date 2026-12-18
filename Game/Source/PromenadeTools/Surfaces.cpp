#include "BuildKit.h"
#include "MeshDescription.h"
#include "StaticMeshAttributes.h"
#include "Engine/StaticMesh.h"
#include "PhysicsEngine/BodySetup.h"
#include "AssetCompilingManager.h"
#include "Materials/MaterialInterface.h"
#include "Misc/FileHelper.h"
#include "Serialization/MemoryReader.h"
#include "UObject/Package.h"
#include "UObject/UObjectGlobals.h"

namespace ZQBake
{
// Blender (east, north, up; metres) -> Unreal (east, south, up; centimetres).
// Winding is preserved when changing handedness. Blender UV origin is lower left.
struct FCornerRecord
{
    uint32 Point;
    float NX,NY,NZ,U,V;
    uint8 R,G,B,A;
};
struct FFaceRecord
{
    uint32 Material;
    FCornerRecord C[3];
};
static_assert(sizeof(FFaceRecord)==88);
void FKit::ImportMeshes()
{
    int64 Triangles=0;
    int Count=0;
    for(auto& Val:Spec->GetArrayField(TEXT("meshes"))){
        const FJson Obj=Val->AsObject();
        const FString Name=S(Obj,TEXT("name"));
        const FString Hash=TEXT("B11-")+S(Obj,TEXT("hash"));
        const FString Path=Asset(TEXT("Geometry/SM_")+Name);
        bool Enabled=B(Obj,TEXT("nanite"),true), Foliage=B(Obj,TEXT("foliage"));
        UStaticMesh* Mesh=nullptr;
        if(!FreshMeshes&&CanLoad(Path,Hash)) Mesh=LoadObject<UStaticMesh>(nullptr,*WithSuffix(Path));
        if(Mesh){ Hold(Mesh);Meshes.Add(Name,Mesh);Reused++;continue; }
        UPackage* P=CreatePackage(*Path);P->FullyLoad();
        Mesh=NewObject<UStaticMesh>(P,*Leaf(Path),RF_Public|RF_Standalone);
        Mesh->InitResources();
        FStaticMeshSourceModel& SM=Mesh->AddSourceModel();
        SM.BuildSettings.bRecomputeNormals=false;
        SM.BuildSettings.bRecomputeTangents=true;
        SM.BuildSettings.bUseMikkTSpace=true;
        SM.BuildSettings.bGenerateLightmapUVs=false;
        SM.BuildSettings.bUseFullPrecisionUVs=true;
        SM.BuildSettings.bUseHighPrecisionTangentBasis=false;
        SM.BuildSettings.bRemoveDegenerates=true;
        SM.BuildSettings.bBuildReversedIndexBuffer=false;
        SM.BuildSettings.DistanceFieldResolutionScale=N(Obj,TEXT("sdf"),1.f);
        Mesh->SetLightMapCoordinateIndex(0);
        Mesh->SetLightMapResolution(64);
        FMeshNaniteSettings& NS=Mesh->GetNaniteSettings();
        NS.bEnabled=Enabled;
        NS.bExplicitTangents=!Foliage;
        NS.ShapePreservation=Foliage?ENaniteShapePreservation::PreserveArea:ENaniteShapePreservation::None;
        NS.FallbackTarget=ENaniteFallbackTarget::RelativeError;
        NS.FallbackRelativeError=N(Obj,TEXT("fallback"),Foliage?4:.4);
        NS.PositionPrecision=int(N(Obj,TEXT("precision"),Foliage?2:4));
        Mesh->CreateBodySetup();
        UBodySetup* BS=Mesh->GetBodySetup();
        BS->CollisionTraceFlag=CTF_UseComplexAsSimple;
        BS->bDoubleSidedGeometry=true;
        if(!B(Obj,TEXT("solid"),true))BS->CollisionTraceFlag=CTF_UseSimpleAsComplex;
        TArray<uint8> Buf;
        if(!FFileHelper::LoadFileToArray(Buf,*(GeometryDir/(Name+TEXT(".zqb"))))) UE_LOG(LogTemp,Fatal,TEXT("ZQ Missing geometry %s"),*Name);
        FMemoryReader R(Buf,true);
        uint32 Magic=0,NumVerts=0,NumTris=0;
        R<<Magic<<NumVerts<<NumTris;
        if(Magic!=0x3442515a||NumTris==0||NumVerts==0||Buf.Num()!=12LL+NumVerts*12LL+NumTris*sizeof(FFaceRecord))
            UE_LOG(LogTemp,Fatal,TEXT("ZQ bad geometry %s"),*Name);
        Triangles+=NumTris;
        UE_LOG(LogTemp,Display,TEXT("ZQ mesh %s: %u verts %u tris"),*Name,NumVerts,NumTris);
        FMeshDescription Desc;
        FStaticMeshAttributes Attr(Desc);
        Attr.Register();
        auto Points=Attr.GetVertexPositions();
        auto Normal=Attr.GetVertexInstanceNormals();
        auto UV=Attr.GetVertexInstanceUVs();
        auto Tint=Attr.GetVertexInstanceColors();
        auto Names=Attr.GetPolygonGroupMaterialSlotNames();
        UV.SetNumChannels(1);
        Desc.ReserveNewVertices(NumVerts);Desc.ReserveNewVertexInstances(NumTris*3);
        Desc.ReserveNewTriangles(NumTris);
        Desc.ReserveNewEdges(NumTris*2);
        Desc.ReserveNewPolygons(NumTris);
        TArray<FPolygonGroupID> Groups;
        for(const auto& Item:Obj->GetArrayField(TEXT("slots"))){
            const FString Slot=Item->AsString();
            if(!Materials.Contains(Slot)) UE_LOG(LogTemp,Fatal,TEXT("ZQ undefined material %s on %s"),*Slot,*Name);
            FName SlotName(*Slot);
            Mesh->GetStaticMaterials().Add(FStaticMaterial(Materials.FindChecked(Slot),SlotName,SlotName));
            auto PG=Desc.CreatePolygonGroup();Names[PG]=SlotName;Groups.Add(PG);
        }
        for(uint32 I=0;I<NumVerts;I++){
            float X,Y,Z;R<<X<<Y<<Z;
            const FVertexID Point=Desc.CreateVertex();
            Points[Point]=FVector3f(X*100,-Y*100,Z*100);
        }
        const FFaceRecord* Tris=reinterpret_cast<const FFaceRecord*>(Buf.GetData()+R.Tell());
        FVertexInstanceID IDs[3];
        for(uint32 I=0;I<NumTris;I++){
            const FFaceRecord& Face=Tris[I];
            for(int K=0;K<3;K++){
                const FCornerRecord& Pt=Face.C[K];
                auto VI=Desc.CreateVertexInstance(FVertexID(Pt.Point));
                Normal[VI]=FVector3f(Pt.NX,-Pt.NY,Pt.NZ).GetSafeNormal();
                UV.Set(VI,0,FVector2f(Pt.U,1-Pt.V));
                Tint[VI]=FVector4f(Pt.R/255.f,Pt.G/255.f,Pt.B/255.f,Pt.A/255.f);
                IDs[K]=VI;
            }
            Desc.CreateTriangle(Groups[Face.Material],MakeArrayView(IDs));
        }
        Buf.Empty();
        Mesh->CreateMeshDescription(0,MoveTemp(Desc));
        Mesh->CommitMeshDescription(0);
        TArray<FText> BuildNotes;
        Mesh->Build(true,&BuildNotes);
        FAssetCompilingManager::Get().FinishAllCompilation();
        for(const FText& Note:BuildNotes)UE_LOG(LogTemp,Display,TEXT("ZQ note: %s"),*Note.ToString());
        Persist(Mesh,Hash);
        Mesh->ClearMeshDescriptions();
        Meshes.Add(Name,Mesh);
        if(++Count%12==0)CollectGarbage(RF_NoFlags);
    }
    UE_LOG(LogTemp,Display,TEXT("ZQ new mesh triangles %lld"),Triangles);
}
}

