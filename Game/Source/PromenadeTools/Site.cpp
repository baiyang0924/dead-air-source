#include "BuildKit.h"
#include "EditorViews.h"
#include "Engine/World.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/DirectionalLight.h"
#include "Engine/SkyLight.h"
#include "Engine/ExponentialHeightFog.h"
#include "Engine/PostProcessVolume.h"
#include "Materials/MaterialInterface.h"
#include "Components/SkyLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/VolumetricCloudComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/PlayerStart.h"
#include "GameFramework/WorldSettings.h"
#include "FileHelpers.h"
#include "AssetCompilingManager.h"
#include "Misc/PackageName.h"

namespace ZQBake
{
static void Label(AActor* Actor,const FString& Caption,const FString& Folder=TEXT("00 · Environment"))
{
    Actor->SetActorLabel(Caption,false);
    Actor->SetFolderPath(FName(*Folder));
}
static void Lighting(UWorld* W)
{
    auto* Sun=W->SpawnActor<ADirectionalLight>();
    Label(Sun,TEXT("Daylight"));
    auto* D=CastChecked<UDirectionalLightComponent>(Sun->GetLightComponent());
    D->SetMobility(EComponentMobility::Movable);
    Sun->SetActorLocationAndRotation(FVector(0,0,17000),FRotator(-42,-52,0));
    D->SetIntensity(78500.f);
    D->SetLightSourceAngle(.97f);
    D->SetLightColor(FLinearColor(1.f,.938f,.84f));
    D->SetAtmosphereSunLight(true);
    D->SetDynamicShadowDistanceMovableLight(42000);
    D->SetDynamicShadowCascades(4);
    D->bCastCloudShadows=false;
    // A broad low-intensity bounce from the eastern clouds at sunset.
    auto* Fill=W->SpawnActor<ADirectionalLight>();
    Fill->Tags.Add(TEXT("EveningBounce"));
    Label(Fill,TEXT("Cloud bounce"));
    Fill->SetActorLocationAndRotation(FVector(0,600,18100),FRotator(-21.f,169.f,0.));
    auto* Bounce=CastChecked<UDirectionalLightComponent>(Fill->GetLightComponent());
    Bounce->SetMobility(EComponentMobility::Movable);
    Bounce->SetCastShadows(false);
    Bounce->SetAtmosphereSunLight(false);
    Bounce->SetLightSourceAngle(13.f);
    Bounce->SetSpecularScale(.076f);
    Bounce->SetVolumetricScatteringIntensity(0.f);
    Bounce->SetLightColor(FLinearColor(1.f,.684f,.523f));
    Bounce->SetIntensity(0.f);
    auto* Sky=W->SpawnActor<ASkyAtmosphere>(); Label(Sky,TEXT("Atmosphere"));
    auto* SkyLight=W->SpawnActor<ASkyLight>();
    Label(SkyLight,TEXT("Skylight"));auto* S=SkyLight->GetLightComponent();
    S->SetMobility(EComponentMobility::Movable);
    SkyLight->SetActorLocation(FVector(0,-3050,4000));
    S->SetIntensity(1.12f);S->SetRealTimeCaptureEnabled(true);
    S->SetLowerHemisphereColor(FLinearColor(.12f,.13f,.105f));
    auto* Fog=W->SpawnActor<AExponentialHeightFog>();
    Label(Fog,TEXT("Estuary haze"));
    auto* F=Fog->GetComponent();
    F->SetMobility(EComponentMobility::Movable);
    F->SetFogDensity(.011f);F->SetFogHeightFalloff(.051f);F->SetStartDistance(2100.f);
    F->SetFogInscatteringColor(FLinearColor(5630,6620,8040));F->SetFogMaxOpacity(.978f);
    F->SetVolumetricFog(true);F->SetVolumetricFogDistance(18000);
    auto* Post=W->SpawnActor<APostProcessVolume>();Label(Post,TEXT("Photographic response"));
    Post->bUnbound=true; Post->BlendWeight=1.f;
    auto& P=Post->Settings;
    #define TUNE(Field,Value) P.bOverride_##Field=true; P.Field=Value
    TUNE(AutoExposureMethod,AEM_Histogram);
    TUNE(AutoExposureMinBrightness,13.45f);TUNE(AutoExposureMaxBrightness,14.35f);
    TUNE(AutoExposureBias,.1f);TUNE(AutoExposureSpeedUp,3.5f);TUNE(AutoExposureSpeedDown,2.f);
    TUNE(BloomIntensity,.275f);TUNE(BloomThreshold,-1.f);
    TUNE(VignetteIntensity,.26f);TUNE(MotionBlurAmount,0.f);
    TUNE(LensFlareIntensity,0.f);TUNE(SceneFringeIntensity,0.f);
    TUNE(LocalExposureHighlightContrastScale,.88f);TUNE(LocalExposureShadowContrastScale,.85f);
    TUNE(AmbientOcclusionIntensity,.73f);
    TUNE(ColorSaturation,FVector4(1.f,1.f,1.f,1.04f));
    TUNE(WhiteTemp,6400.f);
    TUNE(LumenSceneDetail,1.25f);
    TUNE(LumenSceneViewDistance,33000.f);
    TUNE(LumenFinalGatherQuality,1.1f);
    TUNE(LumenReflectionQuality,1.25f);
    #undef TUNE
    auto* Start=W->SpawnActor<APlayerStart>(FVector(0,2450,105),FRotator(6,-90,0));
    if(Start)Label(Start,TEXT("South forecourt"));
}

void FKit::Scene()
{
    UWorld* W=UEditorLoadingAndSavingUtils::NewBlankMap(false);
    if(!W)UE_LOG(LogTemp,Fatal,TEXT("ZQ cannot create map"));
    Lighting(W);
    for(const auto& V:Spec->GetArrayField(TEXT("meshes"))){
        const auto O=V->AsObject();
        const FString Name=S(O,TEXT("name")),Folder=S(O,TEXT("group"),TEXT("01 · Architecture"));
        UStaticMesh* Mesh=Meshes.FindChecked(Name);
        const auto& Rows=O->GetArrayField(TEXT("placements"));
        if(Rows.IsEmpty())continue;
        TArray<FTransform> Locations;
        Locations.Reserve(Rows.Num());
        for(auto& Item:Rows){
            auto& R=Item->AsArray();
            const FVector Pos(R[0]->AsNumber()*100,-R[1]->AsNumber()*100,R[2]->AsNumber()*100);
            const FRotator Rot(0,-R[3]->AsNumber(),0);
            const FVector Scale(R[4]->AsNumber(),R[5]->AsNumber(),R[6]->AsNumber());
            Locations.Emplace(Rot,Pos,Scale);
        }
        Placed+=Locations.Num();
        const bool Solid=B(O,TEXT("solid"),true);
        const bool Shadow=B(O,TEXT("shadow"),true);
        const int32 MaxDist=FMath::RoundToInt(N(O,TEXT("cull"))*100);
        auto Config=[&](UStaticMeshComponent* C){
            C->SetMobility(EComponentMobility::Static);
            C->SetStaticMesh(Mesh);
            if(Name.StartsWith(TEXT("Avenue_Welcome"))||Name==TEXT("Avenue_HangingLines")||Name.StartsWith(TEXT("Intake_")))
                C->GetOwner()->Tags.AddUnique(TEXT("ZQWelcome"));
            if(Name.StartsWith(TEXT("Lawn_Bentgrass")))C->SetDefaultCustomPrimitiveDataFloat(0,1.f);
            C->SetCastShadow(Shadow);
            if(B(O,TEXT("foliage")))C->SetWorldPositionOffsetDisableDistance(9700);
            C->SetCollisionProfileName(Solid?TEXT("BlockAll"):TEXT("NoCollision"));
            C->SetCanEverAffectNavigation(false);
            if(!Solid) C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            if(MaxDist>0)C->SetCullDistance(MaxDist);
            C->bAffectDistanceFieldLighting=N(O,TEXT("sdf"),1.f)>0.f;
            C->bAffectDynamicIndirectLighting=B(O,TEXT("gi"),true);
        };
        if(Locations.Num()<=12&&!B(O,TEXT("foliage"))){
            int k=0;
            for(auto& Transform:Locations){
                auto* A=W->SpawnActor<AStaticMeshActor>(AStaticMeshActor::StaticClass(),Transform);
                auto* C=A->GetStaticMeshComponent();
                C->UnregisterComponent();Config(C);C->RegisterComponent();
                if(Name==TEXT("Clock_Hour")||Name==TEXT("Clock_Minute")){
                    C->SetMobility(EComponentMobility::Movable);
                    A->Tags.Add(FName(*Name));
                }
                if(Name==TEXT("Heavens")){
                    C->SetMobility(EComponentMobility::Movable);
                    A->Tags.Add(TEXT("SkyDome"));
                    A->SetActorRotation(FRotator(0,-176.2f,0));
                }
                Label(A,Locations.Num()>1?FString::Printf(TEXT("%s  %02d"),*Name,++k):Name,Folder);
            }
        }else{
            auto* A=W->SpawnActor<AActor>();
            auto* C=NewObject<UInstancedStaticMeshComponent>(A,*Name,RF_Transactional);
            A->SetRootComponent(C);A->AddInstanceComponent(C);Config(C);
            if(MaxDist>0)C->SetCullDistances(int(MaxDist*.87f),MaxDist);
            C->AddInstances(Locations,false,false,false);
            C->RegisterComponent();
            Label(A,FString::Printf(TEXT("%s  × %d"),*Name,Locations.Num()),Folder);
        }
    }
    FAssetCompilingManager::Get().FinishAllCompilation();
    ZQStudio::SetBookmarks(W);
    W->MarkPackageDirty();
    const FString Path=TEXT("/Game/Zhongqiao");
    UE_LOG(LogTemp,Display,TEXT("ZQ saving map %s"),*Path);
    if(!UEditorLoadingAndSavingUtils::SaveMap(W,Path))UE_LOG(LogTemp,Fatal,TEXT("ZQ could not save map"));
}
}

