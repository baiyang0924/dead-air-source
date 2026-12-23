#include "CampusLights.h"
#include "FieldScene.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SpotLightComponent.h"
#include "Engine/Scene.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace ZQ::Night
{
static FVector Site(double East, double North, double Up)
{
    return FVector(East, -North, Up) * 100.;
}

static const FLinearColor Amber(1.f,.53f,.21f);
static const FLinearColor Pearl(1.f,.77f,.54f);
static const FLinearColor Linen(1.f,.87f,.71f);

// Coordinates in the source frame (cm). The three trees have different lean,
// crown spread and branch positions. Each hanging cable starts at a twig on
// the matching CamphorAvenue*_Branch, then hangs under gravity in world space.
static const FVector Branch[3][12] = {
    {{-277,-1,499},{-234,-128,465},{-149,-246,483},{10,-304,473},{147,-256,467},{225,-103,467},
     {295,0,464},{263,141,472},{149,262,463},{3,283,505},{-139,257,486},{-248,134,453}},
    {{-290,0,490},{-238,-119,457},{-134,-235,488},{-17,-265,505},{153,-260,466},{235,-144,459},
     {273,-1,501},{243,132,474},{135,225,537},{5,289,463},{-132,245,476},{-242,139,459}},
    {{-293,-3,483},{-239,-138,446},{-151,-258,449},{-3,-239,533},{151,-246,484},{253,-144,470},
     {283,-4,468},{224,128,443},{140,238,447},{-2,256,465},{-142,242,483},{-270,161,497}}
};

struct FBuilder
{
    ACampusNightRig* Rig;
    FRandomStream Rand{32761};
    TArray<FTransform> Cable, Wire, Diodes, Meteor, Pendant;
    TMap<UMaterialInterface*, UMaterialInstanceDynamic*> Materials;
    int32 LampCount = 0, TreeCount = 0;

    explicit FBuilder(ACampusNightRig* Owner) : Rig(Owner) {}

    // Candelas and metres. Keep the light volumes tight, without adding hundreds
    // of shadow maps or using the subpixel LED meshes as stochastic GI sources.
    void Lamp(FVector P, FLinearColor Tint, float Cd, float Reach, float Cull,
              FVector Direction=FVector::ZeroVector, float Cone=63.f)
    {
        UPointLightComponent* L;
        if(Direction.IsNearlyZero()) L=NewObject<UPointLightComponent>(Rig);
        else {
            auto* Spot=NewObject<USpotLightComponent>(Rig);
            Spot->SetOuterConeAngle(Cone);
            Spot->SetInnerConeAngle(.43f*Cone);
            L=Spot;
        }
        L->SetMobility(EComponentMobility::Movable);
        L->SetupAttachment(Rig->GetRootComponent());
        L->SetRelativeLocationAndRotation(P,Direction.Rotation());
        L->SetCastShadows(false);
        L->SetIntensityUnits(ELightUnits::Candelas);
        L->SetIntensity(Cd);
        L->SetAttenuationRadius(Reach*100.f);
        L->SetSourceRadius(Reach>10.f?29.f:14.f);
        L->SetMaxDrawDistance(Cull*100.f);
        L->SetMaxDistanceFadeRange(Cull*28.f);
        L->SetIndirectLightingIntensity(.32f);
        L->SetVolumetricScatteringIntensity(.23f);
        L->SetLightColor(Tint);
        L->RegisterComponent();
        Rig->Lamps.Add(ACampusNightRig::FLamp{L,Cd});
        ++LampCount;
    }

    // Preserve the original window recess / blinds shader. Occupancy picks out
    // individual rooms. Daytime interiors have their own exposure compensation
    // baked into Glow, which must come down by several stops after sundown.
    UMaterialInstanceDynamic* Lit(UMaterialInterface* Base)
    {
        if(UMaterialInstanceDynamic** Found=Materials.Find(Base)) return *Found;
        auto& MID=Materials.Add(Base,nullptr);
        const FString Name=Base->GetName().RightChop(3);
        float Glow=0.f;
        if(!Base->GetScalarParameterValue(FMaterialParameterInfo(TEXT("Glow")),Glow)) return nullptr;
        const float DayGlow=Glow;
        FLinearColor Tint=FLinearColor::Black;
        if(Name.StartsWith(TEXT("Pane"))){
            if(Name==TEXT("PaneSky")) { Tint=Linen; Glow=63; }
            else if(Name==TEXT("PaneDeep")) { Tint=Amber; Glow=41; }
            else { Tint=FLinearColor(1.f,.685f,.378f); Glow=84; }
        }
        else if(Name==TEXT("LED")) { Glow=1360; Tint=Pearl; }
        else if(Name==TEXT("Sconce")) { Glow=370; Tint=Amber; }
        else if(Name==TEXT("DialOpal")) { Glow=109; Tint=Pearl; }
        else if(Name==TEXT("ReadingLamp") || Name==TEXT("Fluorescent")) { Glow=328; Tint=Linen; }
        else if(Name==TEXT("RaisedScript") || Name==TEXT("Calligraphy")) { Glow=147; Tint=FLinearColor(1,.50f,.134f); }
        else if(Name==TEXT("LibrarySky")) { Glow=24; Tint=Pearl; }
        else if(Glow>0.f) Glow=FMath::Min(Glow*.022f,55.f);
        else return nullptr;
        MID=UMaterialInstanceDynamic::Create(Base,Rig);
        MID->SetScalarParameterValue(TEXT("Glow"),Glow);
        Rig->Levels.Add(ACampusNightRig::FLightLevel{MID,DayGlow,Glow,
            (Name.StartsWith(TEXT("Pane"))||Name==TEXT("LibrarySky")||Name==TEXT("ReadingLamp")||Name==TEXT("Fluorescent"))?Tint:FLinearColor::Black});
        if(Tint!=FLinearColor::Black) MID->SetVectorParameterValue(TEXT("Pigment"),Tint);
        if(Name.StartsWith(TEXT("Pane"))) MID->SetScalarParameterValue(TEXT("Occupancy"),1.f);
        return MID;
    }

    static void Strand(TArray<FTransform>& Set, FVector A, FVector B, double Width)
    {
        const FVector D=B-A;
        Set.Emplace(FRotationMatrix::MakeFromZ(D).ToQuat(),.5*(A+B),
                    FVector(Width,Width,D.Size()+.12)*.01);
    }

    void Tree(const FTransform& Pose, int32 Variety)
    {
        const FVector Root=Pose.GetLocation();
        if(Root.Y>-2350 || Root.Y<-14800) return;
        ++TreeCount;
        // A shallow spiral at the first fork with individually brighter diodes.
        const double Phase=Rand.FRandRange(0.f,6.28f);
        const double Width=Variety==0?19.4:21.2;
        const double North[]={-6.65,3.4,-1.3};
        FVector Last=Root;
        for(int32 i=0;i<=96;i++){
            const double T=i/96.;
            const double Angle=Phase+T*UE_DOUBLE_PI*12.;
            const double Radius=Width*(1.078-.14*T+.09*FMath::Abs(2*T-1));
            FVector P(2+4*FMath::Sin(2.35*T)+Radius*FMath::Cos(Angle),
                      -FMath::Lerp(4.,North[Variety],T)-Radius*FMath::Sin(Angle),39+184*T);
            P=Pose.TransformPosition(P);
            if(i) Strand(Wire,Last,P,1.09);
            if(i%2==0) Diodes.Emplace(FQuat::Identity,P,FVector(.023,.023,.025));
            Last=P;
        }
        for(int32 j=0;j<12;j++){
            if(Rand.FRand()<.17f) continue;
            const FVector Anchor=Pose.TransformPosition(Branch[Variety][j]*FVector(1,-1,1));
            const double Available=Anchor.Z-235.;
            if(Available<42.) continue;
            const double Length=FMath::Min(Available*.88,double(Rand.FRandRange(43,106)));
            const double Drop=FMath::Min(Available-Length,double(Rand.FRandRange(18,67)));
            const FVector Start=Anchor-FVector(0,0,Drop);
            const FVector End=Start-FVector(0,0,Length);
            Strand(Cable,Anchor,Start,.45);
            Strand(j%3==0?Pendant:Meteor,End,Start,2.46);
            Diodes.Emplace(FQuat::Identity,End,FVector(.029,.029,.037));
        }
        FVector Offset(65.,0.,180.);
        if(FMath::Abs(Root.X)>2100.) Offset.X*=-1.;
        if(Root.X<0.) Offset.X*=-1.;
        Lamp(Root+Offset,Amber,118,5.2f,91);
    }

    void Strings()
    {
        auto* Glow=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Promenade/Finishes/M_CampusGlow.M_CampusGlow"));
        auto* Cube=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
        if(!Glow||!Cube) return;
        auto Batch=[&](TArray<FTransform>& Set,FLinearColor Color,float Nits,float Moving,int32 Range){
            if(Set.IsEmpty())return;
            auto* C=NewObject<UInstancedStaticMeshComponent>(Rig);
            C->SetMobility(EComponentMobility::Movable);
            C->SetupAttachment(Rig->GetRootComponent());
            C->SetStaticMesh(Cube);
            C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            C->SetCanEverAffectNavigation(false);
            C->SetCastShadow(false);
            C->bAffectDistanceFieldLighting=false;
            C->bAffectDynamicIndirectLighting=false;
            C->InstancingRandomSeed=2371;
            C->SetCullDistances(Range*75,Range*100);
            auto* M=UMaterialInstanceDynamic::Create(Glow,Rig);
            M->SetVectorParameterValue(TEXT("Glow"),Color*Nits);
            Rig->Tubes.Add(ACampusNightRig::FStringLights{M,Color*Nits});
            M->SetScalarParameterValue(TEXT("Meteor"),Moving);
            C->SetMaterial(0,M);
            Rig->Strands.Add(ACampusNightRig::FStrands{C,Set});
            C->AddInstances(Set,false,false,false);
            C->RegisterComponent();
        };
        Batch(Cable,Linen,.18f,0,42);
        Batch(Wire,Amber,193.f,0,127);
        Batch(Diodes,Amber,1550.f,0,147);
        Batch(Pendant,Pearl,390.f,0,177);
        Batch(Meteor,FLinearColor(1.f,.65f,.33f),524.f,1,177);
    }

    void Grounds(UInstancedStaticMeshComponent* C, const FString& Name)
    {
        const bool Ave=Name.StartsWith(TEXT("SM_CamphorAvenue")) && Name.EndsWith(TEXT("_Branch"));
        const bool Path=Name==TEXT("SM_Lighting_Path"), Road=Name==TEXT("SM_Lighting_Carriageway");
        const bool Track=Name==TEXT("SM_Athletics_SolarLamp");
        if(!Ave&&!Path&&!Road&&!Track&&Name!=TEXT("SM_Lighting_Campus")) return;
        for(int32 i=0;i<C->GetInstanceCount();++i){
            FTransform T;
            if(!C->GetInstanceTransform(i,T,true)) continue;
            // Offsets at the diffusers in furnish.py and sports.py, including
            // the rotation of the luminaire toward the centre of its road.
            ACampusNightRig::FAttachment Ref{C,i,Rig->Lamps.Num(),
                {Cable.Num(),Wire.Num(),Diodes.Num(),Pendant.Num(),Meteor.Num()},{}};
            if(Ave) Tree(T,Name.Contains(TEXT("0_"))?0:Name.Contains(TEXT("1_"))?1:2);
            else if(Path) Lamp(T.TransformPosition(FVector(0,0,393)),Amber,419,8.9f,128);
            else if(Road) Lamp(T.TransformPosition(FVector(0,294,1047)),Pearl,6910,24,209,FVector::DownVector,61);
            else if(Track) Lamp(T.TransformPosition(FVector(0,109,535)),Linen,2300,14,175,FVector::DownVector);
            else Lamp(T.TransformPosition(FVector(0,141,584)),Pearl,2760,15.5f,165,FVector::DownVector,67);
            if(Ref.Lamp<Rig->Lamps.Num()){
                Ref.Last[0]=Cable.Num();Ref.Last[1]=Wire.Num();Ref.Last[2]=Diodes.Num();
                Ref.Last[3]=Pendant.Num();Ref.Last[4]=Meteor.Num();
                Rig->Attachments.Add(Ref);
            }
        }
    }

    void Facades()
    {
        // Narrow grazers for the two inscribed gate faces and the stone piers.
        for(double Side : {-1.,1.}){
            for(double X : {-8.43,8.43})
                Lamp(Site(X,Side*5.6,.39),Amber,1880,12,247,Site(0,-Side*1.9,6.3),29);
            for(double X : {-6.,0.,6.})
                Lamp(Site(X,Side*8.6,8.2),Pearl,1390,11,247,Site(0,-Side*4.8,3.8),41);
            Lamp(Site(13.23*Side,0,6.84),Pearl,2090,13,210,FVector::DownVector);
            Lamp(Site(2.7*Side,0,7.87),Pearl,3520,17,210,FVector::DownVector);
            Lamp(Site(1.51*Side,20.64,.32),Linen,367,5.2f,117,Site(-Side*.46,2.1,.97),48);
        }
        // Clock shaft, octagonal lantern and spire. Keep the hands unlit so
        // the moving dial remains readable against its opal backing.
        const FVector Tower=Site(-32.4,202.74,0);
        for(int32 j=0;j<4;j++){
            const FVector Out=FRotator(0,90.*j,0).Vector();
            Lamp(Tower+Out*981+FVector(0,0,1830),Amber,15200,30,590,
                 FVector(0,0,15)-Out*4,27);
            Lamp(Tower+Out*1032+FVector(0,0,4130),Pearl,3340,16,590,
                 FVector(0,0,5.5)-Out*5.9,43);
            Lamp(Tower+Out*729+FVector(0,0,5290),Amber,1820,14,590,
                 FVector(0,0,3)-Out*4,49);
        }
        for(double X : {-11.73,-3.92,3.92,11.73})
            Lamp(Site(X,187.84,.58),Amber,3420,15,345,Site(0,2.34,9),21);
        for(double X : {-7.81,0.,7.81})
            Lamp(Site(X,191.24,11.62),Pearl,5150,19,283,FVector::DownVector,45);
        Lamp(Site(0,178,9),Pearl,10200,24,341,Site(0,11,6),55);
        for(double Y : {-10.3,-5.48,-1.83,1.83,5.48,10.3})
            Lamp(Site(151.45,231.51+Y,5.43),Amber,2220,14,287,Site(2.1,0,7),20);
        for(double Y : {-7.,0.,7.})
            Lamp(Site(142,231.51+Y,10),Pearl,6870,22,284,Site(9,0,8),43);
    }

    void Build()
    {
        auto* Root=NewObject<USceneComponent>(Rig);
        Rig->SetRootComponent(Root);
        Root->RegisterComponent();
        for(TActorIterator<AActor> It(Rig->GetWorld());It;++It){
            auto* C=Cast<UStaticMeshComponent>(It->GetRootComponent());
            if(!C || !C->GetStaticMesh() || It->ActorHasTag(TEXT("SkyDome"))) continue;
            UStaticMesh* Mesh=C->GetStaticMesh();
            if(auto* Instances=Cast<UInstancedStaticMeshComponent>(C)) Grounds(Instances,Mesh->GetName());
            for(int32 i=0;i<Mesh->GetStaticMaterials().Num();++i){
                auto* M=Mesh->GetMaterial(i);
                if(!M) continue;
                if(auto* Replacement=Lit(M)){
                    auto& Swap=Rig->Finishes.AddDefaulted_GetRef();
                    Swap.Mesh=C; Swap.Slot=i; Swap.Lit=Replacement;
                }
            }
        }
        Facades();
        Strings();
        UE_LOG(LogTemp,Display,TEXT("ZQ night: %d lamps, %d decorated trees, %d tubes, %d material slots"),
               LampCount,TreeCount,Meteor.Num()+Pendant.Num(),Rig->Finishes.Num());
    }
};
}

void ACampusNightRig::SetFixture(UStaticMeshComponent* Component,int32 Index,bool Enabled){
    for(const auto& Ref:Attachments)if(Ref.Source==Component&&Ref.Instance==Index){
        if(auto* L=Lamps[Ref.Lamp].Source.Get())L->SetHiddenInGame(!Enabled);
        if(Strands.Num()==5)for(int I=0;I<5;I++){
            auto& Set=Strands[I];
            for(int J=Ref.First[I];J<Ref.Last[I];J++){
                auto Pose=Set.Original[J];
                if(!Enabled)Pose.SetScale3D(FVector::ZeroVector);
                Set.Batch->UpdateInstanceTransform(J,Pose,false,J==Ref.Last[I]-1,true);
            }
        }
        return;
    }
}

void ACampusNightRig::WindowLight(bool Winter,FFieldScene* Game){
    for(const auto& L:Levels)if(L.Window!=FLinearColor::Black){
        auto* M=L.Finish.Get();
        if(!M)continue;
        const auto Tint=Winter?L.Window*FLinearColor(1.36f,.777f,.441f):L.Window;
        M->SetVectorParameterValue(TEXT("Pigment"),Tint);
        if(Game)if(auto* Mask=Game->Masked.FindRef(M))Mask->SetVectorParameterValue(TEXT("Pigment"),Tint);
    }
}

void ACampusNightRig::Illuminate(bool Enabled,FFieldScene* Game)
{
    for(auto& Swap : Finishes){
        auto* C=Swap.Mesh.Get();
        if(!C) continue;
        if(Enabled){
            if(Game)Swap.Original=Game->SetOverlay(C,Swap.Slot,Swap.Lit.Get());
            else{
                Swap.Original=C->GetMaterial(Swap.Slot);
                C->SetMaterial(Swap.Slot,Swap.Lit.Get());
            }
        }
        else {
            if(Game)Game->SetOverlay(C,Swap.Slot,Swap.Original.Get(),Swap.Lit.Get());
            else if(C->GetMaterial(Swap.Slot)==Swap.Lit.Get()) C->SetMaterial(Swap.Slot,Swap.Original.Get());
            Swap.Original=nullptr;
        }
    }
    GetRootComponent()->SetVisibility(Enabled,true);
    SetActorHiddenInGame(!Enabled);
}

ACampusNightRig* ZQ::PrepareCampusLights(UWorld* World){
    if(!World)return nullptr;
    for(TActorIterator<ACampusNightRig> It(World);It;++It)return *It;
    auto* Rig=World->SpawnActor<ACampusNightRig>();
    if(Rig){
        Night::FBuilder Builder(Rig);
        Builder.Build();
        Rig->GetRootComponent()->SetVisibility(false,true);
        Rig->SetActorHiddenInGame(true);
        Rig->Step=0;
    }
    return Rig;
}
void ACampusNightRig::Fade(float Amount,FFieldScene& Game){
    int32 Next=FMath::RoundToInt(FMath::Clamp(Amount,0.f,1.f)*80);
    if(Next==Step)return;
    Step=Next;
    if(Next==0){Illuminate(false,&Game);return;}
    const float Alpha=float(Next)/80.f;
    if(IsHidden())Illuminate(true,&Game);
    for(const auto& Lamp:Lamps)if(auto* L=Lamp.Source.Get())L->SetIntensity(Lamp.Full*Alpha);
    for(const auto& Line:Tubes)if(auto* M=Line.Finish.Get())M->SetVectorParameterValue(TEXT("Glow"),Line.Full*Alpha);
    for(const auto& Level:Levels)if(auto* M=Level.Finish.Get()){
        float Day=FMath::Log2(Level.Day+1.f),Night=FMath::Log2(Level.Night+1.f);
        float Glow=FMath::Exp2(FMath::Lerp(Day,Night,Alpha))-1.f;
        M->SetScalarParameterValue(TEXT("Glow"),Glow);
        if(auto* Mask=Game.Masked.FindRef(M))Mask->SetScalarParameterValue(TEXT("Glow"),Glow);
    }
}

void ZQ::SetCampusLights(UWorld* World, bool Enabled)
{
    if(!World) return;
    for(TActorIterator<ACampusNightRig> It(World);It;++It){
        const bool Active=!It->IsHidden();
        if(Active!=Enabled) It->Illuminate(Enabled);
        return;
    }
    if(!Enabled) return;
    if(auto* Rig=World->SpawnActor<ACampusNightRig>()){
        Night::FBuilder Builder(Rig);
        Builder.Build();
        Rig->Illuminate(true);
    }
}
