#include "FieldKit.h"
#include "Materials/MaterialExpressionPerInstanceRandom.h"
#include "Materials/MaterialExpressionCameraPositionWS.h"
#include "Materials/MaterialExpressionPixelDepth.h"
#include "Materials/MaterialExpressionPixelNormalWS.h"
#include "Materials/MaterialExpressionTextureObjectParameter.h"
#include "Materials/MaterialExpressionSceneDepth.h"
#include "Materials/MaterialExpressionWorldPosition.h"
#include "Materials/MaterialExpressionCameraVectorWS.h"
#include "Materials/MaterialExpressionReflectionVectorWS.h"
#include "Materials/MaterialExpressionVertexColor.h"
#include "Engine/StaticMesh.h"
#include "Engine/SkeletalMesh.h"
#include "Animation/Skeleton.h"
#include "ReferenceSkeleton.h"
#include "MeshDescription.h"
#include "StaticMeshAttributes.h"
#include "StaticToSkeletalMeshConverter.h"
#include "SkeletalMeshAttributes.h"
#include "BoneWeights.h"
#include "SkinWeightsAttributesRef.h"
#include "Materials/MaterialInstanceConstant.h"
#include "Materials/MaterialExpressionTextureCoordinate.h"
#include "Materials/MaterialExpressionDepthFade.h"
#include "Materials/MaterialExpressionLinearInterpolate.h"
#include "Materials/MaterialExpressionComponentMask.h"
#include "AssetCompilingManager.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Misc/FileHelper.h"
namespace FieldKit {
using Dict=TSharedPtr<FJsonObject>;
using TexMap=TMap<FString,UTexture2D*>;
using MatMap=TMap<FString,UMaterialInterface*>;
static UMaterial* NewSurface(FString Name){
    auto* M=NewObject<UMaterial>(Pkg(Name),FName(*Name),RF_Public|RF_Standalone);
    M->PreEditChange(nullptr);
    M->SetUsageByFlag(MATUSAGE_InstancedStaticMeshes,true);
    return M;
}
void BakeParticles(UTexture2D* DefaultSheet){
    const bool Isolated=DefaultSheet==nullptr;
    if(!DefaultSheet)DefaultSheet=LoadObject<UTexture2D>(nullptr,TEXT("/Game/Field/Textures/T_FX0.T_FX0"));
    if(!DefaultSheet)UE_LOG(LogTemp,Fatal,TEXT("Missing field particle source"));
    for(int Mode=0;Mode<3;Mode++){
        if(Mode==1&&Isolated)continue;
        auto* M=NewSurface(Mode==0?TEXT("M_Sprite"):Mode==1?TEXT("M_Ember"):TEXT("M_Fire"));
        M->SetShadingModel(MSM_Unlit);M->TwoSided=true;
        auto* D=M->GetEditorOnlyData();
        Graph G{M};
        auto* Colour=G.Colour(TEXT("Tint"),FLinearColor(1,.65f,.34f,1),-1410,-480);
        auto* Bright=G.Number(TEXT("Intensity"),50000,-1420,-250);
        auto* Light=G.Mul(Colour,Bright,-1050,-461);
        if(Mode==1)D->EmissiveColor.Connect(0,Light);
        else{
            // Fire and soot share the depth buffer. An opaque pocket of flame
            // absorbs the light behind it instead of turning an entire stack
            // of overlapping flame sheets white.
            M->BlendMode=BLEND_Translucent;
            M->TranslucencyPass=MTP_BeforeDOF;
            M->bEnableResponsiveAA=Mode==2;
            M->bDisableDepthTest=false;
            auto* UV=G.New<UMaterialExpressionTextureCoordinate>(-1700,150);
            auto* Frame=G.Colour(TEXT("Frame"),FLinearColor(0,0,1,1),-1700,350);
            auto* Tile=G.Colour(TEXT("Tile"),FLinearColor(1,1,0,0),-1700,550);
            auto* Coords=G.Code(TEXT("Current cell"),TEXT("return Frame.xy+clamp(UV,.007,.993)*Tile.xy;"),CMOT_Float2,-1350,56,
                {{TEXT("UV"),UV},{TEXT("Frame"),Frame},{TEXT("Tile"),Tile}});
            auto* Next=G.Code(TEXT("Next cell, wrap X and clamp final index"),TEXT(
                "float2 count=round(rcp(Tile.xy));\n"
                "float2 cell=round(Frame.xy*count);\n"
                "float idx=min(dot(cell,float2(1.,count.x))+1.,count.x*count.y-1.);\n"
                "return (float2(fmod(idx,count.x),floor(idx/count.x))+clamp(UV,.007,.993))*Tile.xy;"),CMOT_Float2,-1350,390,
                {{TEXT("UV"),UV},{TEXT("Frame"),Frame},{TEXT("Tile"),Tile}});
            auto* Mix=G.New<UMaterialExpressionComponentMask>(-1040,792);Mix->Input.Connect(0,Frame);
            Mix->B=1;Mix->R=Mix->G=Mix->A=0;
            auto* First=G.Pic(TEXT("Sprite"),DefaultSheet,SAMPLERTYPE_Color,-1030,10,Coords);
            auto* Last=G.Pic(TEXT("Sprite"),DefaultSheet,SAMPLERTYPE_Color,-1030,424,Next);
            auto Blend=[&](int Channel,int Y){
                auto* T=G.New<UMaterialExpressionLinearInterpolate>(-718,Y);
                T->A.Connect(Channel,First);T->B.Connect(Channel,Last);T->Alpha.Connect(0,Mix);
                return T;
            };
            auto* RGB=Blend(0,-200);
            auto* Alpha=Blend(4,296);
            // Reduce the glow of cooler soot. Keep the hot, bright core.
            auto* Value=G.Code(TEXT("Flame temperature"),Mode==2?TEXT(
                "float hot=smoothstep(.055,.69,c.r);\n"
                "return c*lerp(.094,1.26,hot);"):TEXT(
                "return (.064+.84*c)*float3(1.,.995,1.);"),CMOT_Float3,-525,-169,{{TEXT("c"),RGB}});
            D->EmissiveColor.Connect(0,G.Mul(Light,Value,-340,-410));
            auto* Density=G.Mul(Alpha,G.Number(TEXT("Opacity"),1,-771,591),-489,310);
            auto* Fade=G.New<UMaterialExpressionDepthFade>(-276,260);
            Fade->InOpacity.Connect(0,Density);
            Fade->FadeDistance.Connect(0,G.Number(TEXT("Softness"),96.f,-517,660));
            D->Opacity.Connect(0,Fade);
        }
        M->PostEditChange();Save(M);
    }
}
static void Materials(const Dict& Data,TexMap& Textures,MatMap& Out){
    auto* M=NewSurface(TEXT("M_Field"));
    M->SetUsageByFlag(MATUSAGE_SkeletalMesh,true);
    M->TwoSided=true;
    auto* D=M->GetEditorOnlyData();Graph G{M};
    auto Values=Data->GetObjectField(TEXT("materials"));
    auto& Example=Values->Values.CreateConstIterator().Value()->AsArray();
    auto* Albedo=G.Pic(TEXT("Weave"),Textures.FindChecked(Example[0]->AsString()),SAMPLERTYPE_Color,-1220,-690);
    auto* Normal=G.Pic(TEXT("Grain"),Textures.FindChecked(Example[1]->AsString()),SAMPLERTYPE_Normal,-1210,-120);
    auto* Masks=G.Pic(TEXT("ORM"),Textures.FindChecked(Example[2]->AsString()),SAMPLERTYPE_Masks,-1220,340);
    auto* Colour=G.Colour(TEXT("Tint"),FLinearColor::White,-720,-735);
    D->BaseColor.Connect(0,G.Mul(Albedo,Colour,-410,-600));
    D->Normal.Connect(0,Normal);
    D->Metallic.Connect(3,Masks);D->Roughness.Connect(2,Masks);D->AmbientOcclusion.Connect(1,Masks);
    D->EmissiveColor.Connect(0,G.Mul(Albedo,G.Number(TEXT("Luminance"),0,-785,-186),-475,-178));
    M->PostEditChange();Save(M);
    for(auto& Pair:Values->Values){
        auto& A=Pair.Value->AsArray();
        auto* MI=NewObject<UMaterialInstanceConstant>(Pkg(TEXT("Materials/")+FString(*Pair.Key)),FName(*FString(*Pair.Key)),RF_Public|RF_Standalone);
        MI->SetParentEditorOnly(M,false);
        const TCHAR* Names[]={TEXT("Weave"),TEXT("Grain"),TEXT("ORM")};
        for(int N=0;N<3;N++)MI->SetTextureParameterValueEditorOnly(FMaterialParameterInfo(Names[N]),Textures.FindChecked(A[N]->AsString()));
        MI->PostEditChange();Save(MI);Out.Add(FString(*Pair.Key),MI);
    }
}
static void BuildMesh(const FString& Name,const Dict& Spec,const MatMap& Mats){
    const auto& Bones=Spec->GetArrayField(TEXT("bones"));const bool Rig=Bones.Num()>0;
    const int Verts=Spec->GetIntegerField(TEXT("vertices")),Tris=Spec->GetIntegerField(TEXT("faces"));
    TArray<uint8> Buffer;
    FString InputFile=Name;
    Spec->TryGetStringField(TEXT("interchange"),InputFile);
    if(!FFileHelper::LoadFileToArray(Buffer,*(Root()/TEXT("bake")/(InputFile+TEXT(".tri")))))UE_LOG(LogTemp,Fatal,TEXT("Missing mesh %s"),*Name);
    const bool Residence=Name.StartsWith(TEXT("Home_"))||Name.StartsWith(TEXT("Noel_"))||Spec->HasField(TEXT("shell"));
    const int Stride=(Rig||Residence)?16:8;
    if(Buffer.Num()!=Verts*Stride*4+Tris*16)UE_LOG(LogTemp,Fatal,TEXT("Bad mesh size"));
    FMeshDescription MD;
    if(Rig)FSkeletalMeshAttributes(MD).Register();else FStaticMeshAttributes(MD).Register();
    FStaticMeshAttributes Attr(MD);
    auto Points=Attr.GetVertexPositions();auto UV=Attr.GetVertexInstanceUVs();UV.SetNumChannels(Residence?3:1);
    auto Tint=Attr.GetVertexInstanceColors();
    auto Normals=Attr.GetVertexInstanceNormals();
    auto Slots=Attr.GetPolygonGroupMaterialSlotNames();
    TArray<FPolygonGroupID> Groups;
    TArray<UMaterialInterface*> Table;
    for(auto& Value:Spec->GetArrayField(TEXT("materials"))){
        const FString Label=Value->AsString();Table.Add(Mats.FindChecked(Label));
        FPolygonGroupID Id=MD.CreatePolygonGroup();Slots[Id]=FName(*Label);Groups.Add(Id);
    }
    MD.ReserveNewVertices(Verts);MD.ReserveNewVertexInstances(Tris*3);MD.ReserveNewTriangles(Tris);
    const float* Data=reinterpret_cast<const float*>(Buffer.GetData());
    for(int I=0;I<Verts;I++){
        const float* P=Data+I*Stride;
        auto Id=MD.CreateVertex();Points[Id]=FVector3f(P[0],P[1],P[2]);
    }
    if(Rig){
        FSkeletalMeshAttributes Att(MD);
        auto Weights=Att.GetVertexSkinWeights();
        for(int I=0;I<Verts;I++){
            auto* P=Data+I*Stride;
            TArray<UE::AnimationCore::FBoneWeight,TInlineAllocator<4>> W;
            for(int K=0;K<4;K++)if(P[K+12]>.0001f)W.Emplace(uint16(P[K+8]),P[K+12]);
            if(W.IsEmpty())W.Emplace(uint16(0),1.f);
            Weights.Set(FVertexID(I),MakeArrayView(W));
        }
    }
    const uint32* Rows=reinterpret_cast<const uint32*>(Data+Verts*Stride);
    for(int I=0;I<Tris;I++){
        const uint32* T=Rows+4*I;
        if(T[0]==T[1]||T[0]==T[2]||T[1]==T[2])continue;
        FVertexInstanceID IDs[3];
        for(int K=0;K<3;K++){
            auto V=FVertexID(int(T[K]));
            IDs[K]=MD.CreateVertexInstance(V);
            const float* P=Data+int(T[K])*Stride;
            Normals[IDs[K]]=FVector3f(P[3],P[4],P[5]).GetSafeNormal();
            UV.Set(IDs[K],0,FVector2f(P[6],P[7]));
            if(Residence){
                // MeshBuilder encodes linear vertex colours as sRGB. Keep
                // exterior data unaltered and decode the authored interior.
                if(Spec->HasField(TEXT("shell")))Tint[IDs[K]]=FVector4f(P[8],P[9],P[10],P[11]);
                else Tint[IDs[K]]=FVector4f(FMath::Pow(P[8],2.2f),FMath::Pow(P[9],2.2f),FMath::Pow(P[10],2.2f),P[11]);
                UV.Set(IDs[K],1,FVector2f(P[12],P[13]));
                UV.Set(IDs[K],2,FVector2f(P[14],P[15]));
            }
        }
        MD.CreateTriangle(Groups[int(T[3])],MakeArrayView(IDs));
    }
    auto* Package=Pkg(TEXT("Models/")+Name);
    if(Rig){
        FString RigKey=Name==TEXT("SK_Warden")?TEXT("S_Warden"):TEXT("S_Ranger");
        auto* Skeleton=NewObject<USkeleton>(Pkg(TEXT("Models/")+RigKey),FName(*RigKey),RF_Public|RF_Standalone);
        FReferenceSkeleton Rest;
        {
            FReferenceSkeletonModifier Edit(Rest,Skeleton);
            for(auto& Bone:Bones){
                auto& B=Bone->AsArray();FString Label=B[0]->AsString();
                Edit.Add(FMeshBoneInfo(FName(*Label),Label,int32(B[1]->AsNumber())),
                    FTransform(FVector(B[2]->AsNumber(),B[3]->AsNumber(),B[4]->AsNumber())));
            }
        }
        auto* Body=NewObject<USkeletalMesh>(Package,FName(*Name),RF_Public|RF_Standalone);
        TArray<FSkeletalMaterial> Assigned;
        for(auto* V:Table)Assigned.Emplace(V,true,false,V->GetFName(),V->GetFName());
        FStaticToSkeletalMeshConverter::FInitializationParams Opt;Opt.Materials=Assigned;
        Opt.bRecomputeNormals=false;Opt.bRecomputeTangents=true;
        TArray<const FMeshDescription*> LODs;LODs.Add(&MD);
        if(!FStaticToSkeletalMeshConverter::InitializeSkeletalMeshFromMeshDescriptions(Body,LODs,Rest,Opt))
            UE_LOG(LogTemp,Fatal,TEXT("Failed to import rig"));
        Body->SetSkeleton(Skeleton);Skeleton->MergeAllBonesToBoneTree(Body);Skeleton->SetPreviewMesh(Body);
        FAssetCompilingManager::Get().FinishAllCompilation();
        Save(Skeleton);Save(Body);
    }else{
        auto* Mesh=NewObject<UStaticMesh>(Package,FName(*Name),RF_Public|RF_Standalone);
        Mesh->InitResources();auto& B=Mesh->AddSourceModel().BuildSettings;
        B.bRecomputeNormals=false;B.bRecomputeTangents=true;B.bUseMikkTSpace=true;
        B.bBuildReversedIndexBuffer=false;B.bUseFullPrecisionUVs=true;B.bGenerateLightmapUVs=false;
        B.DistanceFieldResolutionScale=0;Mesh->SetLightMapCoordinateIndex(0);
        Mesh->GetNaniteSettings().bEnabled=false;
        if(Residence){
            B.DistanceFieldResolutionScale=Spec->GetNumberField(TEXT("sdf"));
            B.bUseMikkTSpace=false;B.bUseHighPrecisionTangentBasis=true;
            B.bRemoveDegenerates=true;
        }
        for(auto* V:Table)Mesh->GetStaticMaterials().Add(FStaticMaterial(V,V->GetFName(),V->GetFName()));
        Mesh->CreateMeshDescription(0,MoveTemp(MD));Mesh->CommitMeshDescription(0);
        TArray<FText> Notes;
        Mesh->Build(true,&Notes);
        FAssetCompilingManager::Get().FinishAllCompilation();
        Save(Mesh);Mesh->ClearMeshDescriptions();
    }
}
#include "FieldResidence.inl"
#include "NoelSnow.inl"
#include "FieldNoel.inl"
#include "FieldCurtain.inl"
#include "FieldHero.inl"
// Import only the new meshes, with the existing two-sided PBR master.
void BakeHangar(){
    FString Text;Dict Spec;
    if(!FFileHelper::LoadFileToString(Text,*(Root()/TEXT("bake/hangar.json")))||
       !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text),Spec))UE_LOG(LogTemp,Fatal,TEXT("Run Tools/hangar.py first"));
    TexMap Textures;MatMap Mats;
    auto* Master=LoadObject<UMaterial>(nullptr,TEXT("/Game/Field/M_Field.M_Field"));
    if(!Master)UE_LOG(LogTemp,Fatal,TEXT("Build the field materials first"));
    for(auto& Entry:Spec->GetObjectField(TEXT("textures"))->Values){
        const FString Key(*Entry.Key);
        if(!Key.StartsWith(TEXT("T_Air_")))continue;
        auto* T=Picture(TEXT("Textures/")+Key,Root()/TEXT("bake")/(Key+TEXT(".png")),Entry.Value->AsString());
        Textures.Add(Key,T);
    }
    for(auto& Entry:Spec->GetObjectField(TEXT("materials"))->Values){
        const FString Key(*Entry.Key);
        if(!Key.StartsWith(TEXT("I_Air_"))){
            FString Path=TEXT("/Game/Field/Materials/")+Key+TEXT(".")+Key;
            auto* Existing=LoadObject<UMaterialInterface>(nullptr,*Path);
            if(!Existing)UE_LOG(LogTemp,Fatal,TEXT("Unknown detail finish %s"),*Key);
            Mats.Add(Key,Existing);
            continue;
        }
        const auto& Channels=Entry.Value->AsArray();
        auto* MI=NewObject<UMaterialInstanceConstant>(Pkg(TEXT("Materials/")+Key),FName(*Key),RF_Public|RF_Standalone);
        MI->SetParentEditorOnly(Master,false);
        const TCHAR* Names[]={TEXT("Weave"),TEXT("Grain"),TEXT("ORM")};
        for(int N=0;N<3;++N)MI->SetTextureParameterValueEditorOnly(FMaterialParameterInfo(Names[N]),Textures.FindChecked(Channels[N]->AsString()));
        MI->PostEditChange();Save(MI);Mats.Add(Key,MI);
    }
    for(auto& Entry:Spec->GetObjectField(TEXT("models"))->Values){
        const FString Key(*Entry.Key);
        UE_LOG(LogTemp,Display,TEXT("New flight model %s"),*Key);
        BuildMesh(Key,Entry.Value->AsObject(),Mats);
    }
}
void BakeActors(){
    FString Text;Dict Spec;
    if(!FFileHelper::LoadFileToString(Text,*(Root()/TEXT("bake/field.json")))||
       !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text),Spec))UE_LOG(LogTemp,Fatal,TEXT("Build the interchange art first"));
    TexMap Textures;MatMap Mats;
    for(auto& V:Spec->GetObjectField(TEXT("textures"))->Values){
        auto* T=Picture(TEXT("Textures/")+FString(*V.Key),Root()/TEXT("bake")/(FString(*V.Key)+TEXT(".png")),V.Value->AsString());
        Textures.Add(FString(*V.Key),T);
    }
    BakeParticles(Textures.FindChecked(TEXT("T_FX0")));Materials(Spec,Textures,Mats);
    for(auto& Pair:Spec->GetObjectField(TEXT("models"))->Values){
        UE_LOG(LogTemp,Display,TEXT("Import %s"),*FString(*Pair.Key));
        BuildMesh(FString(*Pair.Key),Pair.Value->AsObject(),Mats);
    }
    UE_LOG(LogTemp,Display,TEXT("Field art complete."));
}
}
