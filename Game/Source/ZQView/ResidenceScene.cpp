#include "ResidenceScene.h"
#include "FieldScene.h"
#include "Camera/CameraComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/FileHelper.h"

namespace {
using namespace tf::home;
UStaticMesh* Module(const FString& Name){
    FString Key=TEXT("Home_")+Name;
    FString Path=TEXT("/Game/Field/Models/")+Key+TEXT(".")+Key;
    return LoadObject<UStaticMesh>(nullptr,*Path);
}
FTransform At(const House& H,tf::V Base,int Side=1,float Rise=1,float Depth=1){
    return FTransform(FRotator(0,Side>0?0.:180.,0),shore::Pos(Base),FVector(H.width,Depth,H.rise*Rise));
}
void Populate(UInstancedStaticMeshComponent* Component,const TArray<FTransform>& Batch){
    if(!Component)return;
    if(Component->GetInstanceCount()==Batch.Num()){
        if(!Batch.IsEmpty())Component->BatchUpdateInstancesTransforms(0,Batch,true,true,true);
    }else{
        Component->ClearInstances();
        if(!Batch.IsEmpty())Component->AddInstances(Batch,false,true,false);
    }
}
}
UInstancedStaticMeshComponent* FResidenceScene::Layer(const TCHAR* Name,int FarMeters,bool Shadow){
    auto* M=Module(Name);
    if(!M){UE_LOG(LogTemp,Error,TEXT("Missing residence module %s"),Name);Ready=false;return nullptr;}
    auto* C=NewObject<UInstancedStaticMeshComponent>(&P);
    P.FieldAssets.Add(C);
    C->SetMobility(EComponentMobility::Movable);
    C->SetAbsolute(true,true,true);
    C->SetCanEverAffectNavigation(false);
    C->SetWorldTransform(FTransform::Identity);
    C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    C->SetGenerateOverlapEvents(false);
    C->SetStaticMesh(M);
    for(int Slot=0;Slot<M->GetStaticMaterials().Num();Slot++){
        const FString Key=M->GetMaterial(Slot)->GetName();
        C->SetMaterial(Slot,Key==TEXT("M_HomeGlass")?Glass:Key==TEXT("M_HomeMirror")?Silver:Finish);
    }
    C->SetCastShadow(Shadow);
    C->SetAffectDistanceFieldLighting(Shadow&&FarMeters>=89);
    C->SetCullDistances((FarMeters-8)*100,FarMeters*100);
    C->RegisterComponent();
    return C;
}
bool FResidenceScene::Init(tf::World* Shared,UTexture2D* Atlas){
    using namespace tf::home;
    if(Ready)return true;
    if(!Shared){
        TArray<uint8> Geometry,Grove;
        if(!FFileHelper::LoadFileToArray(Geometry,*shore::Data(TEXT("atlas.tfq")))||
           !FFileHelper::LoadFileToArray(Grove,*shore::Data(TEXT("grove.tfq")))||
           !tf::World::installAtlas(Geometry.GetData(),Geometry.Num(),Grove.GetData(),Grove.Num()))return false;
        Walk=MakeUnique<tf::World>();tf::World::unloadAtlas();
        Shared=Walk.Get();
    }
    World=Shared;
    auto Material=[&](const TCHAR* Name)->UMaterialInstanceDynamic*{
        FString Path=FString::Printf(TEXT("/Game/Field/%s.%s"),Name,Name);
        auto* Base=LoadObject<UMaterialInterface>(nullptr,*Path);
        if(!Base)return nullptr;
        auto* M=UMaterialInstanceDynamic::Create(Base,&P);
        if(Atlas)M->SetTextureParameterValue(TEXT("FieldAtlas"),Atlas);
        P.FieldAssets.Add(M);return M;
    };
    Finish=Material(TEXT("M_Home"));Glass=Material(TEXT("M_HomeGlass"));
    Silver=Material(TEXT("M_HomeMirror"));
    if(!Finish||!Glass||!Silver||World->cellCount-World->masonry!=rooms)return false;
    Ready=true;
    auto* Deck=Layer(TEXT("Deck"),185);
    auto* Landing=Layer(TEXT("Stair"),115);
    auto* Cap=Layer(TEXT("StairCap"),115);
    auto* Lobby=Layer(TEXT("Lobby"),115);
    auto* Commons=Layer(TEXT("Commons"),115);
    auto* Utility=Layer(TEXT("Utility"),136,false);
    // These trims sit on top of a solid wall or slab. Shadow the main
    // structure and furniture, avoiding a second caster for every window.
    Hall=Layer(TEXT("Hall"),85,false);
    Balconies=Layer(TEXT("Reveal"),152,false);
    Far=Layer(TEXT("Distant"),173,false);
    Full=Layer(TEXT("Suite"),89);
    Detail=Layer(TEXT("Personal"),24,false);
    Mirrors=Layer(TEXT("Mirror"),24,false);
    Locks=Layer(TEXT("Lock"),80);
    if(!Ready)return false;
    // Only game instances are rebound. Slots and transforms remain the
    // original ones so rain, the snow variants and fracture masks still work.
    for(FString Key:{TEXT("Stonework"),TEXT("Street"),TEXT("Garden")}){
        UStaticMesh* New=Module(Key);
        if(!New)return false;
        FString Original=TEXT("SM_Residence_East_")+Key;
        for(TActorIterator<AActor> It(P.GetWorld());It;++It){
            auto* C=Cast<UStaticMeshComponent>(It->GetRootComponent());
            if(!C||!C->GetStaticMesh()||C->GetStaticMesh()->GetName()!=Original)continue;
            const tf::V A=shore::From(C->GetComponentLocation());
            const int Index=find(A,.3f);
            if(Index<0||(A-houses[Index].at(0,0,0)).len()>.06f)return false;
            const FTransform Saved=C->GetComponentTransform();
            C->UnregisterComponent();
            C->SetStaticMesh(New);
            C->RegisterComponent();
            if(!Saved.Equals(C->GetComponentTransform(),.0001)||C->GetStaticMesh()!=New)return false;
            WallCount++;
        }
    }
    // A single reflected view of the occupied bathroom serves both wings.
    // Only the interior meshes are in the capture so the mirror cannot
    // sample itself and there is no second outdoor render.
    Reflection=NewObject<USceneCaptureComponent2D>(&P);
    P.FieldAssets.Add(Reflection);
    Reflection->SetMobility(EComponentMobility::Movable);
    Reflection->SetAbsolute(true,true,true);
    Reflection->bCaptureEveryFrame=Reflection->bCaptureOnMovement=false;
    Reflection->CaptureSource=SCS_SceneColorHDR;
    Reflection->bOverride_CustomNearClippingPlane=true;
    Reflection->MaxViewDistanceOverride=710;
    Reflection->PrimitiveRenderMode=ESceneCapturePrimitiveRenderMode::PRM_UseShowOnlyList;
    for(auto* Piece:{Full,Detail,Locks,Deck,Hall})Reflection->ShowOnlyComponent(Piece);
    Reflection->ShowFlags.SetFog(false);
    Reflection->ShowFlags.SetAtmosphere(false);
    Reflection->ShowFlags.SetMotionBlur(false);
    Reflection->ShowFlags.SetTemporalAA(false);
    Reflection->ShowFlags.SetDynamicShadows(false);
    Reflection->RegisterComponent();
    TArray<FTransform> Lower,Common,Slabs,Runs,Tops,Risers,Outer;
    for(const auto& B:houses){
        Lower.Add(At(B,B.at(0,0,levels[0])));
        Common.Add(At(B,B.at(0,0,levels[1])));
        for(int K=0;K<storeys;K++){
            const float Ratio=(levels[K+1]-levels[K])/height;
            if(K>0)Slabs.Add(At(B,B.at(0,0,levels[K]),1,Ratio));
            for(int J:{3,14}){
                auto M=At(B,B.at(axis(J),0,levels[K]),1,Ratio);
                if(K+1<storeys)Runs.Add(M);
                else Tops.Add(M);
            }
            if(K<2)continue;
            for(int Sign:{-1,1})for(int J=0;J<18;J++){
                if(Sign==1&&(J==3||J==14))continue;
                if(!room(Sign,J))Risers.Add(At(B,B.at(Sign*axis(J),Sign*hall,levels[K]),Sign));
            }
        }
    }
    each([&](Suite R,int Index){
        All.Add(R);Open.Add(0.f);
        const float Length=(R.slot>=7&&R.slot<=10)?1.f:.406f;
        Outer.Add(At(R.house(),R.point(0,9.225f-hall),R.side,1,Length));
    });
    Populate(Deck,Slabs);Populate(Landing,Runs);Populate(Cap,Tops);
    Populate(Lobby,Lower);Populate(Commons,Common);Populate(Utility,Risers);
    Populate(Balconies,Outer);
    for(auto*& Light:Lamps){
        Light=NewObject<UPointLightComponent>(&P);P.FieldAssets.Add(Light);
        Light->SetMobility(EComponentMobility::Movable);
        Light->SetAbsolute(true,true,true);Light->SetCastShadows(false);
        Light->SetIntensityUnits(ELightUnits::Candelas);
        Light->SetVolumetricScatteringIntensity(0);
        Light->SetSourceRadius(13.f);Light->SetSpecularScale(.36f);
        Light->SetVisibility(false);Light->RegisterComponent();
    }
    Ready=WallCount==towerCount*3&&All.Num()==rooms;
    UE_LOG(LogTemp,Display,TEXT("Residence add-on active %d shells %d doors %d levels %d"),
        int(Ready),WallCount,All.Num(),storeys);
    Update(.02f,P.GetActorLocation());
    return Ready;
}
void FResidenceScene::Reset(){
    if(!Ready)return;
    for(float& F:Open)F=0;
    Last={0,-999,0};
    for(auto* Lamp:Lamps)Lamp->SetVisibility(false);
}
FTransform FResidenceScene::Door(int Id)const{
    auto& R=All[Id];
    const auto& B=R.house();
    auto T=At(B,R.hinge(),R.side);
    float V=Open[Id];
    const float Angle=V*V*(3.f-2.f*V)*90.f;
    T.SetRotation(FRotator(0,(R.side==1?0.:180.)-Angle,0).Quaternion());
    if(!World->parts[World->masonry+Id].live())T.SetScale3D(FVector(.00001));
    return T;
}

void FResidenceScene::Refresh(tf::V Eye){
    using namespace tf::home;
    const int Owner=find(Eye,1.38f);
    const int Floor=Owner<0?-1:story(houses[Owner],Eye.y);
    const int Key=Owner<0?-1:Owner*storeys+Floor;
    const float Moved=(Eye-Last).len2();
    if(Key==FloorKey){
        if(Moved<1.36f)return;
        if(Key<0&&Visible.IsEmpty()&&find(Eye,24)<0&&Moved<40000.f)return;
    }
    FloorKey=Key;Last=Eye;
    TArray<FTransform> Walls,Close,Props,Corridors;
    // Preserve the current swing for doors that stay visible across an LOD change.
    TBitArray<> Previous(false,rooms);
    for(int Id:Visible)Previous[Id]=true;
    Walls.Reserve(rooms);Visible.Reset();Leaves.Reset();
    for(int Id=0;Id<All.Num();Id++){
        auto& R=All[Id];
        auto& B=R.house();
        const tf::V Gap=Eye-R.center();
        auto Instance=At(B,R.point(),R.side);
        const bool Along=R.tower==Owner&&R.floor==Floor;
        if(Along||(Gap.len2()<17.f*17.f&&FMath::Abs(Gap.y)<4.35f)){
            Visible.Add(Id);
            Close.Add(Instance);
            if(Gap.len2()<11.5f*11.5f)Props.Add(Instance);
            if(!Previous[Id])Open[Id]=World->parts[World->masonry+Id].state.open?1.f:0.f;
            Leaves.Add(Door(Id));
        }else Walls.Add(Instance);
    }
    if(Owner>=0){
        auto& B=houses[Owner];
        for(int K=2;K<storeys;K++)
            if(FMath::Abs(Eye.y-(levels[K]+1.48f)*B.rise)<4.65f)
                Corridors.Add(At(B,B.at(0,0,levels[K])));
    }
    RoomCount=Close.Num()+Walls.Num();
    Populate(Far,Walls);Populate(Full,Close);Populate(Detail,Props);Populate(Mirrors,Props);
    Populate(Locks,Leaves);Populate(Hall,Corridors);
}
void FResidenceScene::Reflect(tf::V Eye,int Focus){
    using namespace tf::home;
    bool Active=false;
    if(Focus>=0){
        const auto& R=All[Focus];
        const auto& B=R.house();
        const float X=(Eye.x-B.x)*R.side/B.width-axis(R.slot);
        const float Y=(Eye.z-B.z)*R.side-hall;
        const float Z=Eye.y/B.rise-levels[R.floor];
        constexpr float Plane=.163f;
        const float Depth=Y-Plane;
        const auto Look=(shore::Pos(R.point(.964f,Plane,1.622f))-shore::Pos(Eye)).GetSafeNormal();
        Active=X>-.41f&&X<1.77f&&Depth>.26f&&Depth<2.26f&&Z<2.53f&&
            FVector::DotProduct(P.Aim.Vector(),Look)>-.07;
        if(Active&&(!Reflecting||(Reflected-Eye).len2()>1.e-5f||MirrorRevision!=World->revision)){
            MirrorRevision=World->revision;
            if(!Reflection->TextureTarget){
                UTextureRenderTarget2D* Target=NewObject<UTextureRenderTarget2D>(&P);
                P.FieldAssets.Add(Target);
                const int Side=P.Quality==2?1280:P.Quality==1?960:640;
                Target->InitCustomFormat(Side,Side,PF_FloatRGBA,true);
                Target->UpdateResourceImmediate(true);
                Silver->SetTextureParameterValue(TEXT("MirrorView"),Target);
                Reflection->TextureTarget=Target;
            }
            Reflected=Eye;
            float Half=FMath::Max((FMath::Abs(.964f-X)+.505f)*B.width,(FMath::Abs(Z-1.622f)+.543f)*B.rise);
            float Span=FMath::Clamp(Half/Depth,.38f,6.f);
            Reflection->FOVAngle=2.f*FMath::RadiansToDegrees(FMath::Atan(Span));
            Reflection->CustomNearClippingPlane=Depth*100.f+.32f;
            Reflection->SetWorldLocationAndRotation(shore::Pos(R.point(X,Plane-Depth,Z)),FRotator(0,-90*R.side,0));
            Silver->SetScalarParameterValue(TEXT("MirrorSpan"),Span);
            Reflection->CaptureScene();
        }
    }
    if(Reflecting!=Active){
        Silver->SetScalarParameterValue(TEXT("MirrorOn"),Active?1.f:0.f);
        Reflecting=Active;
    }
}
void FResidenceScene::Illuminate(tf::V Eye){
    using namespace tf::home;
    const float Scale=FMath::Exp2(P.SceneEV-13.06f);
    if(FMath::Abs(Exposure-P.SceneEV)>.006f){
        Exposure=P.SceneEV;
        Finish->SetScalarParameterValue(TEXT("Bounce"),Scale*446.f);
        Finish->SetScalarParameterValue(TEXT("Power"),Scale);
        Silver->SetScalarParameterValue(TEXT("Power"),Scale);
        Reflected={0,-999,0};
    }
    int Used=0,Focus=-1;
    auto Light=[&](tf::V AtPoint,float Power,float Radius,FColor Tint){
        if(Used>=UE_ARRAY_COUNT(Lamps))return;
        if(P.Tide&&P.Tide->Scene&&P.Tide->Scene->Holes){
            const int I=FMath::FloorToInt((AtPoint.x+32.f-atlas::OFFX)/atlas::SIDE);
            const int J=FMath::FloorToInt((AtPoint.z+256.f-atlas::OFFN)/atlas::SIDE);
            const int K=FMath::FloorToInt((AtPoint.y-atlas::OFFH)/atlas::SIDE);
            const int Index=atlas::pixel(I+J*atlas::W+K*atlas::W*atlas::H);
            const auto& Values=P.Tide->Scene->Texels;
            if(Values.IsValidIndex(Index)&&Values[Index]<122)return;
        }
        auto* L=Lamps[Used++];
        L->SetWorldLocation(shore::Pos(AtPoint));L->SetAttenuationRadius(Radius*100.f);
        L->SetLightColor(FLinearColor::FromSRGBColor(Tint));
        L->SetIntensity(Power*Scale);L->SetVisibility(true);
    };
    int Owner=find(Eye,.07f);
    if(Owner>=0){
        const auto& B=houses[Owner];
        const int Floor=story(B,Eye.y);
        const float Z=levels[Floor];
        if(Eye.y<(Z+height)*B.rise){
            const FColor Warm(255,194,127),Pearl(255,222,184);
            if(FMath::Abs(Eye.z-B.z)<4.12f||Floor<2){
                const int Index=FMath::RoundToInt((Eye.x-B.x)/(2.4f*B.width));
                for(int K=FMath::Max(-13,Index-4);K<=FMath::Min(13,Index+4);K++)
                    Light(B.at(K*2.4f,0,Z+2.55f),5050,4.17f,Warm);
            }
            float Distance=99999.f;
            for(int Id:Visible){
                auto& R=All[Id];
                if(R.tower!=Owner||R.floor!=Floor)continue;
                const float D=(Eye-R.center()).len2();
                if(D<Distance){Distance=D;Focus=Id;}
            }
            if(Focus>=0){
                const auto& R=All[Focus];
                Light(R.point(doorX,1.5f,2.74f),3400,3.35f,Pearl);
                Light(R.point(.89f,1.13f,2.32f),1820,2.57f,Pearl);
                Light(R.point(0,4.59f,2.76f),4250,3.3f,Pearl);
                Light(R.point(.028f,6.82f,2.56f),5250,3.57f,FColor(218,234,255));
                // Downlights under the four existing shelves. Short ranges
                // confine the softer pool of light to the work surface.
                if(FMath::Abs(Eye.z-B.z)>3.42f){
                    for(int Side:{-1,1})for(int Row:{0,1})
                        Light(R.point(1.374f*Side,3.528f+2.125f*Row+(Row?-.209f:.209f),1.136f),
                            245.f,.641f,FColor(255,231,197));
                }
            }
        }
    }
    for(int I=Used;I<UE_ARRAY_COUNT(Lamps);++I)if(Lamps[I]->IsVisible())Lamps[I]->SetVisibility(false);
    Reflect(Eye,Focus);
}
void FResidenceScene::Update(float DT,FVector Eye){
    if(!Ready)return;
    const tf::V Center=shore::From(Eye);
    Refresh(Center);
    Illuminate(Center);
    bool Changed=false;
    for(int I=0;I<Visible.Num();I++){
        const int Id=Visible[I];
        auto& Leaf=World->parts[World->masonry+Id];
        const float Value=Leaf.state.open?1.f:0.f;
        Open[Id]=tf::approach(Open[Id],Value,DT*2.9f);
        const FTransform Pose=Door(Id);
        if(!Leaves[I].Equals(Pose,.00001)){Leaves[I]=Pose;Changed=true;}
    }
    if(Changed)Populate(Locks,Leaves);
}
void FResidenceScene::Shortcut(){
    if(!Ready||!Walk)return;
    const auto R=ModelRoom();
    const auto Base=R.point(tf::home::doorX,-tf::home::hall);
    const auto Eye=shore::Pos(Base+tf::UP*1.67f);
    P.ChangeScreen(0);
    P.GoTo(Eye,shore::Pos(R.point(tf::home::doorX,1.f,1.26f)),90,false);
    P.LastCheckpoint=Eye;Velocity=0.f;
    P.HintUntil=0;
    P.Toast(P.EnteredResidence?TEXT("智慧宿舍    E 开关门    F6 回门口    T 天气    F10 游戏首页"):
                              TEXT("智慧宿舍    E 开关门    F6 回到门口    T 切换天气"),6.8f);
    Update(.02f,Eye);
}
bool FResidenceScene::Step(FVector& Pos,FVector WalkBy,float DT){
    if(!Ready||!Walk)return false;
    const auto Here=shore::From(P.GetActorLocation());
    if(tf::home::find(Here,1.65f)<0){Velocity=0;return false;}
    tf::Body Body;
    Body.p=Here-tf::UP*1.67f;
    const float Ground=World->floorAt(Body.p,tf::BODY,Body.p.y+.342f);
    if(Body.p.y-Ground<.345f){Body.p.y=Ground;Velocity=0;}
    const auto Delta=shore::From(P.GetActorLocation()+WalkBy)-Here;
    const int Count=FMath::Max(1,FMath::CeilToInt(Delta.len()/.09f));
    for(int I=0;I<Count;I++){
        tf::walkAxis(*World,Body,0,Delta.x/Count);
        tf::walkAxis(*World,Body,2,Delta.z/Count);
    }
    const float Base=World->floorAt(Body.p,tf::BODY,Body.p.y+.03f);
    Velocity=FMath::Max(-21.f,Velocity-DT*16.f);
    Body.p.y=FMath::Max(Base,Body.p.y+Velocity*DT);
    if(Body.p.y<=Base+.001f)Velocity=0.f;
    Pos=shore::Pos(Body.p+tf::UP*1.67f);
    return true;
}
void FResidenceScene::Interact(){
    if(!Ready||!Walk)return;
    const auto Eye=shore::From(P.GetActorLocation());
    const FVector Forward=P.Aim.Vector();
    int Id=World->doorNear(Eye,{float(Forward.X),float(Forward.Z),float(-Forward.Y)});
    if(Id<0)return;
    auto& Leaf=World->parts[Id];
    if(Leaf.state.open&&Leaf.overlap({Eye-tf::UP*.77f,{tf::BODY,1.f,tf::BODY}})){
        P.Toast(TEXT("请先离开门口"));return;
    }
    World->openDoor(Id,!Leaf.state.open);World->effects.clear();
}
