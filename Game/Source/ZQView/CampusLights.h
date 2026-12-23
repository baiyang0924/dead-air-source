#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CampusLights.generated.h"

class UMaterialInterface;
class UStaticMeshComponent;
class UInstancedStaticMeshComponent;
class UPointLightComponent;
struct FFieldScene;

USTRUCT()
struct FCampusLampFinish
{
    GENERATED_BODY()
    UPROPERTY(Transient) TWeakObjectPtr<UStaticMeshComponent> Mesh;
    UPROPERTY(Transient) TObjectPtr<UMaterialInterface> Original;
    UPROPERTY(Transient) TObjectPtr<UMaterialInterface> Lit;
    int32 Slot = 0;
};

// The installation belongs to the current world. No changes to the saved level,
// no global references across PIE sessions, and no per-frame game thread work.
UCLASS(Transient, NotPlaceable)
class ACampusNightRig : public AActor
{
    GENERATED_BODY()
public:
    UPROPERTY(Transient) TArray<FCampusLampFinish> Finishes;
    struct FLamp {TWeakObjectPtr<UPointLightComponent> Source;float Full;};
    struct FLightLevel {TWeakObjectPtr<UMaterialInstanceDynamic> Finish;float Day,Night; FLinearColor Window=FLinearColor::Black;};
    struct FStringLights {TWeakObjectPtr<UMaterialInstanceDynamic> Finish;FLinearColor Full;};
    // A street lamp or illuminated tree is one breakable, including its light sources.
    struct FAttachment {
        UInstancedStaticMeshComponent* Source;
        int32 Instance,Lamp,First[5],Last[5];
    };
    struct FStrands {
        UInstancedStaticMeshComponent* Batch;
        TArray<FTransform> Original;
    };
    TArray<FAttachment> Attachments;
    TArray<FStrands> Strands;
    void SetFixture(UStaticMeshComponent* Component,int32 Index,bool Enabled);
    TArray<FLamp> Lamps;
    TArray<FLightLevel> Levels;
    TArray<FStringLights> Tubes;
    int32 Step=-1;
    void WindowLight(bool Winter,FFieldScene* Game=nullptr);
    void Illuminate(bool Enabled,FFieldScene* Game=nullptr);
    void Fade(float Amount,FFieldScene& Game);
};

namespace ZQ
{
    ACampusNightRig* PrepareCampusLights(UWorld* World);
    void SetCampusLights(UWorld* World, bool Enabled);
}
