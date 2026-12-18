// Alternate, editor-only film photography. Neither layers nor weather change any saved actor.
#include "Promenade.h"
#include "Engine/World.h"
#include "Engine/StaticMesh.h"
#include "Engine/ExponentialHeightFog.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/PostProcessVolume.h"
#include "EngineUtils.h"
#include "Camera/CameraComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"

namespace CineArt
{
    UMaterialInterface* Finish(const FString& Name)
    {
        const FString Path=TEXT("/Game/Promenade/Finishes/")+Name+TEXT(".")+Name;
        UMaterialInterface* M=LoadObject<UMaterialInterface>(nullptr,*Path);
        if(!M)UE_LOG(LogTemp,Fatal,TEXT("Film finish absent %s"),*Path);
        return M;
    }
    const TMap<FString,int>& Parts()
    {
        static const TMap<FString,int> Classes{
#include "BuildingPasses.inl"
        };
        return Classes;
    }
    static bool Waterbed(const FString& S)
    {
        static const TSet<FString> Set{TEXT("Street"),TEXT("Asphalt"),TEXT("Pavers"),TEXT("Flagstone"),TEXT("SlatePavers"),TEXT("Path"),TEXT("Stripe"),TEXT("Marker"),TEXT("Step"),TEXT("ConcreteEdge"),TEXT("PitchLine")};
        return Set.Contains(S);
    }
}
void APromenadePawn::FollowShower()
{
    if(!RainCloud||!RainCloud->IsVisible())return;
    const FVector Pos=GetActorLocation();
    const FRotator Rot(0,Aim.Yaw,0);
    RainCloud->SetWorldLocationAndRotation(Pos,Rot);
}
void APromenadePawn::Dress(const FZQView& V)
{
    const int Stage=V.Layer,Sun=V.Light;
    const bool Wet=Stage==5||Stage==6;
    const bool Shower=Stage==5;
    const bool Reset=ActiveLayer!=Stage || V.Level!=RainLevel;
    RainLevel=V.Level;
    const bool SkyChange=Sun!=Light;
    const bool Clay=Stage==1||Stage==2||Stage==3||Stage==7||Stage==8||Stage==9||Stage==11;
    const bool District=Stage==7;
    const bool Azure=Stage==8;
    const bool Tower=Stage==9;
    if(Reset || SkyChange){
        Environment(Sun);
        for(TActorIterator<APostProcessVolume> I(GetWorld());I;++I){
            auto& P=I->Settings;
            P.LumenReflectionQuality=Wet?3.75f:1.72f;
            P.LumenFinalGatherQuality=Wet?1.78f:1.48f;
            P.AmbientOcclusionIntensity=Clay?1.4f:.71f;
            P.LumenSceneDetail=Wet?2.84f:1.42f;
            P.VignetteIntensity=Clay?.18f:.24f;
            if(Wet&&Sun==3){
                P.AutoExposureMinBrightness=10.78f;
                P.AutoExposureMaxBrightness=11.63f;
                P.WhiteTemp=5880;
                P.BloomIntensity=.331f;
                P.ColorSaturation=FVector4(1.,1.,1.,.84);
            }
        }
        if(Wet&&Sun==3)for(TActorIterator<AExponentialHeightFog> I(GetWorld());I;++I){
            auto* F=I->GetComponent();F->SetFogDensity(Shower?.041f:.026f);
            F->SetStartDistance(654.f);
            F->SetFogHeightFalloff(.091f);
            F->SetFogInscatteringColor(FLinearColor(823,1040,1265));
        }
        else for(TActorIterator<AExponentialHeightFog> I(GetWorld());I;++I)I->GetComponent()->SetStartDistance(2100.f);
    }
    if(Reset){
        int Count=0,Special=0;
        using namespace CineArt;
        UMaterialInterface* Pale=Clay?Finish(TEXT("M_ModelPlaster")):nullptr;
        UMaterialInterface* Pane=Clay?Finish(TEXT("M_PanePlaster")):nullptr;
        UMaterialInterface* Cyan=Azure?Finish(TEXT("M_BluePrint")):nullptr;
        TMap<FName,UMaterialInterface*> WetLut;
        for(TActorIterator<AActor> It(GetWorld());It;++It){
            UStaticMeshComponent* C=Cast<UStaticMeshComponent>(It->GetRootComponent());
            if(!C||!C->GetStaticMesh()||It->ActorHasTag(TEXT("SkyDome")))continue;
            UStaticMesh* Mesh=C->GetStaticMesh();
            const FString Name=Mesh->GetName().RightChop(3);
            const int* Found=Parts().Find(Name);
            if(!Found)continue;
            const int Part=*Found;
            bool Visible=true;
            if(Stage==1)Visible=Part<=1;
            if(Stage==2)Visible=Part<=2;
            if(Stage==3||Stage==8)Visible=Part<=3;
            if(Stage==4)Visible=Part<=4;
            if(District)Visible=Part==0||Name.StartsWith(TEXT("Gate_"));
            if(Tower)Visible=Part==0||Name.StartsWith(TEXT("Tower_"))||Name.StartsWith(TEXT("Clock_"))||Name.StartsWith(TEXT("Forum_"));
            if(Part==5&&Stage==11)Visible=false;
            It->SetActorHiddenInGame(!Visible); Count++;
            if(!Visible)continue;
            for(int i=0;i<Mesh->GetStaticMaterials().Num();i++){
                UMaterialInterface* Old=Mesh->GetMaterial(i);
                if(!Old)continue;
                const FString M=Old->GetName().RightChop(3);
                UMaterialInterface* Next=Old;
                if(Clay){
                    const bool Glass=M.StartsWith(TEXT("Pane"))||M.Contains(TEXT("Glass"))||M.Contains(TEXT("Crystal"))||M.Contains(TEXT("ShadowTrim"))||M==TEXT("Hydro");
                    const bool Trim=Glass||M.StartsWith(TEXT("Dial"))||M==TEXT("CopperGold")||M==TEXT("RaisedScript")||M==TEXT("Gasket");
                    Next=Azure?(Trim||Part<=1?Pale:Cyan):Trim?Pane:Pale;
                }
                if(Wet && Waterbed(M) && (Part==0||Part==1||Name.StartsWith(TEXT("Streets"))||Name.StartsWith(TEXT("Plaza_"))||Name.StartsWith(TEXT("Entry_"))||Name.Contains(TEXT("GardenRing")))){
                    FName Key(*M);
                    if(!WetLut.Contains(Key)){
                        auto* Material=Finish(TEXT("MI_Rain_")+M);
                        auto* Dyn=UMaterialInstanceDynamic::Create(Material,this);
                        Dyn->SetScalarParameterValue(TEXT("Drops"),Shower?RainLevel:.035f);
                        WetLut.Add(Key,Dyn);
                    }
                    Next=WetLut[Key];Special++;
                }
                if(C->GetMaterial(i)!=Next) C->SetMaterial(i,Next);
            }
        }
        ActiveLayer=Stage;
        UE_LOG(LogTemp,Display,TEXT("ZQ STAGE %d assigned %d actors / %d wet slots"),Stage,Count,Special);
    }
    if(Shower && !RainCloud){
        RainCloud=NewObject<UInstancedStaticMeshComponent>(this,TEXT("PassingRain"));
        RainCloud->SetMobility(EComponentMobility::Movable);
        UStaticMesh* Mesh=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Plane.Plane"));
        RainCloud->SetStaticMesh(Mesh);
        RainCloud->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        RainCloud->SetCanEverAffectNavigation(false);
        RainCloud->SetCastShadow(false);
        RainCloud->bAffectDistanceFieldLighting=false;
        RainCloud->bAffectDynamicIndirectLighting=false;
        RainCloud->SetBoundsScale(3.75f);
        RainCloud->InstancingRandomSeed=40055;
        RainLens=UMaterialInstanceDynamic::Create(CineArt::Finish(TEXT("M_FallingRain")),this);
        RainCloud->SetMaterial(0,RainLens);
        RainCloud->SetupAttachment(Stand);
        RainCloud->SetAbsolute(true,true,true);
        FRandomStream Stream(4823);
        TArray<FTransform> Sheet;
        for(int j=0;j<21920;++j){
            const float X=j<3110?Stream.FRandRange(.6f,6.1f):Stream.FRandRange(1.75f,21.8f);
            const float Y=Stream.FRandRange(-1.f,1.f)*(j<3110?5.52f:17.41f);
            const float Z=Stream.FRandRange(-3.1f,3.3f);
            const float Def=1.f+2.4f*FMath::Exp(-X*1.2f);
            const FVector Size(Def*Stream.FRandRange(.0035f,.009f),Stream.FRandRange(.077f,.172f),1.);
            const FVector Axis(-.053f,Stream.FRandRange(-.126f,-.072f),1.f);
            const auto Facing=FRotationMatrix::MakeFromYX(Axis,FVector::RightVector).ToQuat();
            Sheet.Emplace(Facing,FVector(X*100.,Y*100.,Z*100.),Size);
        }
        RainCloud->AddInstances(Sheet,false,false,false);
        RainCloud->RegisterComponent();RainCloud->SetAbsolute(true,true,true);
    }
    if(RainCloud) RainCloud->SetVisibility(Shower);
    if(Shower && RainLens){
        RainLens->SetScalarParameterValue(TEXT("Shine"),3750.f*RainLevel);
        RainLens->SetScalarParameterValue(TEXT("DropAlpha"),.66f);
    }
    FollowShower();
}

