#include "Promenade.h"
#include "NoelCampus.h"
#include "FieldScene.h"
#include "Places.h"
#include "CampusLights.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/PackageName.h"

namespace
{
UMaterialInterface* FindFinish(const FString& Name)
{
    const FString Package=TEXT("/Game/Promenade/Finishes/")+Name;
    if(!FPackageName::DoesPackageExist(Package))return nullptr;
    return LoadObject<UMaterialInterface>(nullptr,*(Package+TEXT(".")+Name));
}

bool InteriorDetail(const FString& Name)
{
    // Closed rooms share several paving finishes with the courtyards.
    // Keep outer shells (including Hall_14 etc.) and their actual roofs.
    static const TCHAR* Prefixes[]={
        TEXT("Gym_"),TEXT("Market_"),TEXT("Commons35_"),TEXT("Festival_"),TEXT("Stacks"),
        TEXT("Library_Study"),TEXT("Library_Ceramic"),TEXT("Library_Chair"),TEXT("Library_Desk")
    };
    for(const TCHAR* Prefix:Prefixes)if(Name.StartsWith(Prefix))return true;
    if(Name.StartsWith(TEXT("Lecture10_")))return Name!=TEXT("Lecture10_Facade")&&Name!=TEXT("Lecture10_Hall");
    if(Name.StartsWith(TEXT("Plaza40_")))return Name!=TEXT("Plaza40_RoofSystems");
    if(Name.StartsWith(TEXT("Refectory13_")))return Name!=TEXT("Refectory13_Reveal")&&Name!=TEXT("Refectory13_Doorways");
    return false;
}

UInstancedStaticMeshComponent* CreatePrecipitation(APromenadePawn* Pawn,bool Ice)
{
    auto* Finish=FindFinish(Ice?TEXT("M_Flurry"):TEXT("M_Shower"));
    UStaticMesh* Plane=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Plane.Plane"));
    if(!Finish||!Plane){
        UE_LOG(LogTemp,Error,TEXT("Missing precipitation asset. Run CampusBake -MaterialsOnly."));
        return nullptr;
    }
    auto* C=NewObject<UInstancedStaticMeshComponent>(Pawn);
    C->SetupAttachment(Pawn->Stand);
    C->SetAbsolute(false,true,true);
    C->SetMobility(EComponentMobility::Movable);
    C->SetStaticMesh(Plane);
    C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    C->SetCanEverAffectNavigation(false);
    C->SetCastShadow(false);
    C->bAffectDistanceFieldLighting=false;
    C->bAffectDynamicIndirectLighting=false;
    C->bVisibleInRealTimeSkyCaptures=false;
    C->SetMaterial(0,Finish);
    C->InstancingRandomSeed=Ice?1057:8091;
    FRandomStream Rand(C->InstancingRandomSeed);
    TArray<FTransform> Batch;
    const int32 Count=Ice?29200:46800;
    Batch.Reserve(Count);
    // The material places each particle in a repeating volume, in world
    // coordinates. The geometry only supplies a random orientation and size.
    for(int32 J=0;J<Count;++J){
        const FVector Up=Ice?Rand.VRand():FVector(-.087,-.059,1.).GetSafeNormal();
        const FVector Across=FRotator(0,Rand.FRandRange(0.f,360.f),0).Vector();
        const FQuat Pose=FRotationMatrix::MakeFromYX(Up,Across).ToQuat();
        const float W=Ice?Rand.FRandRange(.011f,.041f):Rand.FRandRange(.005f,.0115f);
        const float H=Ice?W*Rand.FRandRange(.79f,1.24f):Rand.FRandRange(.075f,.169f);
        Batch.Emplace(Pose,FVector::ZeroVector,FVector(W,H,1.f));
    }
    C->AddInstances(Batch,false,false,false);
    C->RegisterComponent();
    return C;
}
}

void APromenadePawn::ChangeWeather(int32 Previous)
{
    if(Tide&&Tide->Scene){
        auto& Field=*Tide->Scene;
        if(!Field.Staging)Field.ApplyFront(Light,Light,1.f);
        return;
    }
    if(Previous==ZQ::Moonlight)ZQ::SetCampusLights(GetWorld(),false);
    const bool Ice=Light==ZQ::Snow||(Christmas&&Light==ZQ::Moonlight);
    const bool Rain=Light==ZQ::Rain;
    const bool Clearing=Light==ZQ::AfterRain;
    if(Ice&&!Snowfall)Snowfall=CreatePrecipitation(this,true);
    if(Rain&&!Rainfall)Rainfall=CreatePrecipitation(this,false);
    if(Snowfall){
        Snowfall->SetVisibility(Ice);
        if(Christmas&&Ice&&Noel&&Noel->Snow){
            Snowfall->SetMaterial(0,Noel->Snow);
            Noel->SnowLight(Light==ZQ::Moonlight?0.f:1.f);
        }
    }
    if(Rainfall)Rainfall->SetVisibility(Rain);

    // Only these slots had a weather override. Passing null restores the
    // static mesh's own material without retaining hundreds of redundant MIDs.
    for(const auto& Slot:DressedSurfaces)
        if(auto* Part=Slot.Part.Get())Part->SetMaterial(Slot.Index,nullptr);
    DressedSurfaces.Reset();
    if(Ice||Rain||Clearing){
        const FString Prefix=Ice?TEXT("MI_Snow_"):TEXT("MI_Rain_");
        for(TActorIterator<AActor> It(GetWorld());It;++It){
            auto* Part=Cast<UStaticMeshComponent>(It->GetRootComponent());
            if(!Part||It->ActorHasTag(TEXT("SkyDome")))continue;
            UStaticMesh* Mesh=Part->GetStaticMesh();
            if(!Mesh||InteriorDetail(Mesh->GetName().RightChop(3)))continue;
            for(int32 Index=0;Index<Mesh->GetStaticMaterials().Num();++Index){
                UMaterialInterface* Original=Mesh->GetMaterial(Index);
                if(!Original)continue;
                const FString Name=Prefix+Original->GetName().RightChop(3);
                const FName Key(*(Clearing?TEXT("Drying_")+Name:Christmas&&Ice?TEXT("Yule_")+Name:Name));
                if(!WeatherMaterials.Contains(Key)){
                    UMaterialInterface* Finish=FindFinish(Name);
                    if(Christmas&&Ice&&Finish){
                        float Load=0.f;
                        if(Finish->GetScalarParameterValue(FMaterialParameterInfo(TEXT("Snow load")),Load)){
                            auto* Powder=UMaterialInstanceDynamic::Create(Finish,this);
                            Powder->SetScalarParameterValue(TEXT("Snow load"),FMath::Clamp(Load*1.22f+.083f,Load,1.25f));
                            Finish=Powder;
                        }
                    }
                    if(Clearing&&Finish){
                        auto* Damp=UMaterialInstanceDynamic::Create(Finish,this);
                        Damp->SetScalarParameterValue(TEXT("Drops"),.012f);
                        float Capacity=0.f;
                        if(Finish->GetScalarParameterValue(FMaterialParameterInfo(TEXT("Pooling")),Capacity))
                            Damp->SetScalarParameterValue(TEXT("Pooling"),Capacity*.91f);
                        Finish=Damp;
                    }
                    WeatherMaterials.Add(Key,Finish);
                }
                if(UMaterialInterface* Finish=WeatherMaterials.FindRef(Key)){
                    Part->SetMaterial(Index,Finish);
                    DressedSurfaces.Add({Part,Index});
                }
            }
        }
        UE_LOG(LogTemp,Display,TEXT("ZQ weather %d: %d changed surface slots"),Light,DressedSurfaces.Num());
    }
    if(Light==ZQ::Moonlight){
        ZQ::SetCampusLights(GetWorld(),true);
        for(TActorIterator<ACampusNightRig> It(GetWorld());It;++It)It->WindowLight(Christmas);
    }
}

// Cache the exact original component/slot pairs once, before the first match.
// Precipitation instances are created off-screen and stay hidden in dry weather.
void FFieldScene::InitWeather()
{
    P.Snowfall=CreatePrecipitation(&P,true);
    P.Rainfall=CreatePrecipitation(&P,false);
    for(int I=0;I<2;++I){
        auto* C=I?P.Snowfall.Get():P.Rainfall.Get();
        if(!C)continue;
        C->SetVisibility(false);
        auto* M=Asset<UMaterial>(TEXT("Weather/"),I?TEXT("M_Flurry"):TEXT("M_Shower"));
        if(M){
            Showers[I]=Keep(UMaterialInstanceDynamic::Create(M,&P));
            C->SetMaterial(0,Showers[I]);
        }
    }
    auto* Roads=Asset<UMaterial>(TEXT("Weather/"),TEXT("M_StormRoad"));
    if(auto* M=Asset<UMaterial>(TEXT(""),TEXT("M_Front"))){
        P.Front=UMaterialInstanceDynamic::Create(M,&P);
        if(auto* Sky=P.Dome.Get()){
            auto* C=Sky->GetStaticMeshComponent();
            auto* Original=C->GetMaterial(0);
            C->SetMaterial(0,P.Front);
            C->SetMaterial(0,Original);
        }
    }
    CampusNight=ZQ::PrepareCampusLights(P.GetWorld());
    for(int K=0;K<Campus.Num();++K)SurfaceIndex.Add(Campus[K].Component,K);
    TMap<FString,UMaterialInstanceDynamic*> Types;
    for(TActorIterator<AActor> It(P.GetWorld());It;++It){
        auto* C=Cast<UStaticMeshComponent>(It->GetRootComponent());
        if(!C||It->ActorHasTag(TEXT("SkyDome")))continue;
        UStaticMesh* Mesh=C->GetStaticMesh();
        if(!Mesh||InteriorDetail(Mesh->GetName().RightChop(3)))continue;
        const int* Index=SurfaceIndex.Find(C);
        for(int I=0;I<Mesh->GetStaticMaterials().Num();++I){
            UMaterialInterface* Base=Mesh->GetMaterial(I);
            if(!Base)continue;
            auto* Existing=C->GetMaterial(I);
            for(int Kind=1;Kind<=2;++Kind){
                const FString Key=(Kind==1?TEXT("MI_Rain_"):TEXT("MI_Snow_"))+Base->GetName().RightChop(3);
                if(!Types.Contains(Key)){
                    auto* Parent=FindFinish(Key);
                    UMaterialInstanceDynamic* Dyn=nullptr;
                    if(Parent){
                        Dyn=Keep(UMaterialInstanceDynamic::Create(Kind==1&&Roads?Roads:Parent,&P));
                        if(Kind==1&&Roads)Dyn->CopyMaterialUniformParameters(Parent);
                        float Max=Kind==1?1.f:.56f;
                        Parent->GetScalarParameterValue(FMaterialParameterInfo(Kind==1?TEXT("Pooling"):TEXT("Snow load")),Max);
                        Films[Kind].Add({Dyn,Max});
                        // Register the weather PSOs with a matching vertex
                        // factory here, before the player can see this slot.
                        C->SetMaterial(I,Dyn);
                        C->SetMaterial(I,Existing==Base?nullptr:Existing);
                    }
                    Types.Add(Key,Dyn);
                }
                if(auto* F=Types.FindRef(Key))Coats[Kind].Add({C,I,Index?*Index:-1,Existing==Base?nullptr:Existing,F});
            }
        }
    }
    UE_LOG(LogTemp,Display,TEXT("Cached weather slots, wet %d snow %d"),Coats[1].Num(),Coats[2].Num());
}
void FFieldScene::Weather(int Current,int Prev,int Elapsed,int Duration)
{
    Staging=true;
    if(P.Light!=Current)P.Environment(Current);
    P.BlendSky(Prev,Elapsed,Duration);
    Staging=false;
    ApplyFront(Current,Prev,Duration>0?tf::sat(float(Elapsed)/Duration):1.f);
}
UMaterialInterface* FFieldScene::SetOverlay(UStaticMeshComponent* C,int Slot,UMaterialInterface* Desired,UMaterialInterface* Expected){
    auto* Default=C->GetStaticMesh()->GetMaterial(Slot);
    const int* Index=SurfaceIndex.Find(C);
    if(Index&&Campus[*Index].Applied&&Campus[*Index].Saved.IsValidIndex(Slot)){
        auto& Source=Campus[*Index].Saved[Slot];
        auto* Current=Source?Source:Default;
        if(Expected&&Current!=Expected)return Current;
        Source=Desired==Default?nullptr:Desired;
        C->SetMaterial(Slot,Cutout(Source?Source:Default));
        return Current;
    }
    auto* Current=C->GetMaterial(Slot);
    if(!Expected||Current==Expected)C->SetMaterial(Slot,Desired==Default?nullptr:Desired);
    return Current;
}
void FFieldScene::ApplyFront(int Current,int Prev,float Ratio)
{
    const float Full=shore::Ease(Ratio);
    auto Layer=[&](int Kind,float T){
        return FMath::Lerp(Prev==Kind?1.f:0.f,Current==Kind?1.f:0.f,T);
    };
    if(CampusNight){
        const bool Starting=CampusNight->Step<=0;
        CampusNight->Fade(Layer(ZQ::Moonlight,Full),*this);
        if(Starting&&CampusNight->Step>0)CampusNight->WindowLight(P.Christmas,this);
    }
    // Only the surface/particle channels borrow the snow preset. The night rig
    // and other players still follow the authoritative forecast.
    if(P.Christmas){
        if(P.Noel)P.Noel->SnowLight(FMath::Clamp((P.SceneEV-6.50f)/5.17f,0.f,1.f));
        if(Prev==ZQ::Moonlight)Prev=ZQ::Snow;
        if(Current==ZQ::Moonlight)Current=ZQ::Snow;
    }
    // A host can request a direct transition between snow and rain.
    // They share mesh slots, so melt/dry one before applying the other.
    auto Wet=[](int I){return I==ZQ::Rain||I==ZQ::AfterRain;};
    const bool SnowToRain=Prev==ZQ::Snow&&Wet(Current);
    const bool RainToSnow=Current==ZQ::Snow&&Wet(Prev);
    const float RainPhase=SnowToRain?tf::sat(Ratio*2.f-1.f):RainToSnow?tf::sat(Ratio*2.f):Ratio;
    const float SnowPhase=RainToSnow?tf::sat(Ratio*2.f-1.f):SnowToRain?tf::sat(Ratio*2.f):Ratio;
    const float Rain=Layer(ZQ::Rain,shore::Ease(RainPhase*(Current==ZQ::Rain?1.55f:4.5f)));
    const float Flakes=Layer(ZQ::Snow,shore::Ease(SnowPhase*(Current==ZQ::Snow?2.25f:2.8f)));
    const float Snow=Layer(ZQ::Snow,Current==ZQ::Snow?shore::Ease((SnowPhase-.05f)/.95f):shore::Ease(SnowPhase));
    const float Storm=Layer(ZQ::Rain,shore::Ease(RainPhase));
    const float Damp=Layer(ZQ::AfterRain,shore::Ease(RainPhase));
    const float Water=FMath::Min(1.f,Storm+Damp);
    const float Pools=(Storm+.91f*Damp)*Water;
    if(Rain==RainWeight&&Snow==SnowWeight&&Flakes==SnowfallWeight&&Water==WaterWeight&&Pools==PoolsWeight)return;
    RainWeight=Rain;SnowWeight=Snow;WaterWeight=Water;SnowfallWeight=Flakes;PoolsWeight=Pools;
    for(int I=0;I<2;++I){
        const float A=I?Flakes:Rain;
        if(Showers[I])Showers[I]->SetScalarParameterValue(TEXT("Intensity"),A);
        auto* C=I?P.Snowfall.Get():P.Rainfall.Get();
        if(C&&C->IsVisible()!=(A>.001f))C->SetVisibility(A>.001f);
    }
    const int NewCover=Snow>.0001f?2:Water>.0001f?1:0;
    if(Cover!=NewCover){
        // If a surface already has a cutout, update the saved, undamaged slot
        // and keep the same live damage texture on its weather variant.
        auto Set=[&](const shore::Coating& Slot,UMaterialInterface* New){
            SetOverlay(Slot.Part,Slot.Index,New);
        };
        for(const auto& E:Coats[Cover])Set(E,E.Default);
        P.DressedSurfaces.Reset();Cover=NewCover;
        for(const auto& E:Coats[Cover]){
            Set(E,E.Finish);
            P.DressedSurfaces.Add({E.Part,E.Index});
        }
    }
    for(const auto& E:Films[Cover]){
        auto Update=[&](UMaterialInstanceDynamic* M){
            if(Cover==2)M->SetScalarParameterValue(TEXT("Snow load"),FMath::Lerp(-.13f,P.Christmas?FMath::Clamp(E.Load*1.22f+.083f,E.Load,1.25f):E.Load,Snow));
            else{
                M->SetScalarParameterValue(TEXT("Pooling"),E.Load*Pools);
                M->SetScalarParameterValue(TEXT("Ground wetness"),Water);
                M->SetScalarParameterValue(TEXT("Drops"),FMath::Max(Rain,.012f*Damp));
            }
        };
        Update(E.Finish);
        if(auto* M=Masked.FindRef(E.Finish))Update(M);
    }
}

