#include "FieldScene.h"
#include "ResidenceScene.h"
#include "Engine/World.h"
#include "Engine/StaticMesh.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/Texture2D.h"
#include "Components/PoseableMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Misc/FileHelper.h"

UStaticMesh* FFieldScene::Model(const FString& Name){
    if(Name.IsEmpty())return nullptr;
    if(auto** Known=Library.Find(Name))return *Known;
    UStaticMesh* M=Asset<UStaticMesh>(TEXT("Models/"),Name);
    Library.Add(Name,M);
    return M;
}
UStaticMeshComponent* FFieldScene::NewMesh(bool FP,bool Shadow){
    auto* C=Make<UStaticMeshComponent>();
    C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    C->SetGenerateOverlapEvents(false);
    C->SetAffectDistanceFieldLighting(false);
    C->SetReceivesDecals(false);
    C->SetCastShadow(!FP&&Shadow);
    C->SetVisibility(false);
    if(FP){
        C->SetFirstPersonPrimitiveType(EFirstPersonPrimitiveType::FirstPerson);
        C->SetBoundsScale(3.f);
    }
    return C;
}
void FFieldScene::SetMesh(UStaticMeshComponent*& C,const FString& Name,bool FP){
    if(Name.IsEmpty()){
        if(C)C->SetVisibility(false);return;
    }
    if(!C)C=NewMesh(FP);
    UStaticMesh* Desired=Model(Name);
    if(C->GetStaticMesh()!=Desired){
        C->EmptyOverrideMaterials();
        C->SetStaticMesh(Desired);
        if(Desired&&FP)C->PrestreamTextures(4.f,true);
    }
    C->SetVisibility(Desired!=nullptr);
}
void FFieldScene::Init(){
    TArray<FString> Lines;
    auto Read=[&](const TCHAR* Name){Lines.Reset();return FFileHelper::LoadFileToStringArray(Lines,*shore::Data(Name));};
    if(Read(TEXT("models.list")))for(const auto& N:Lines)Model(N.TrimStartAndEnd());
    // Resolve family parts once. The cosmetic variants share the same
    // animated hand markers while using separate body and magazine models.
    static_assert(UE_ARRAY_COUNT(shore::Guns)==tf::GUNS);
    for(int I=0;I<tf::GUNS;++I){
        const TCHAR* Names[] = {TEXT("Body"),TEXT("Mag"),TEXT("Action"),TEXT("Pull")};
        for(int J=0;J<4;++J){
            FString Override=FString::Printf(TEXT("W_%02d_%s"),I,Names[J]);
            FString Standard=FString::Printf(TEXT("W_%s_%s"),shore::Guns[I],Names[J]);
            auto& Piece=Firearms[I][J];
            Piece=Library.Contains(Override)?Override:Library.Contains(Standard)?Standard:FString();
            if(J==0&&Piece.IsEmpty())Missing.Add(Standard);
        }
    }
    if(Read(TEXT("weapons.tsv")))for(const FString& Line:Lines){
        TArray<FString> Cols;Line.ParseIntoArray(Cols,TEXT("\t"),false);
        if(Cols.Num()!=13){Missing.Add(TEXT("weapons.tsv version"));continue;}
        auto Triple=[&](int I){return FVector(FCString::Atod(*Cols[I]),FCString::Atod(*Cols[I+1]),FCString::Atod(*Cols[I+2]));};
        Specs.Add(Cols[0],shore::Firearm{Triple(1),Triple(4),Triple(7),Triple(10)});
    }
    if(Read(TEXT("mounts.tsv")))for(const FString& Line:Lines){
        TArray<FString> Cols;Line.ParseIntoArray(Cols,TEXT("\t"),false);
        if(Cols.Num()!=5)continue;
        for(int I=0;I<tf::DRIVE_KINDS;++I)if(Cols[0]==shore::Vehicle[I]){
            Mounts[I].Emplace(FCString::Atod(*Cols[2]),FCString::Atod(*Cols[3]),FCString::Atod(*Cols[4]));
        }
    }
    Ranger=Asset<USkeletalMesh>(TEXT("Models/"),TEXT("SK_Ranger"));
    Warden=Asset<USkeletalMesh>(TEXT("Models/"),TEXT("SK_Warden"));
    LoadClips();
    Plan=Asset<UTexture2D>(TEXT("Textures/"),TEXT("T_Campus"));
    for(int K=0;K<3;++K)Sprites[K]=Asset<UTexture2D>(TEXT("Textures/"),FString::Printf(TEXT("T_FX%d"),K));
    Scorch=Asset<UMaterialInterface>(TEXT(""),TEXT("M_Scorch"));
    Dust=Asset<UMaterialInterface>(TEXT(""),TEXT("M_Sprite"));
    Additive=Asset<UMaterialInterface>(TEXT(""),TEXT("M_Fire"));
    Quad=Keep(LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Plane.Plane")));
    InitMask();InitWeather();InitShelter();InitFixtures();InitTrails();InitFinale();
    P.Residence=MakeShared<FResidenceScene>(P);
    if(!P.Residence->Init(&S.world,Damage))Missing.Add(TEXT("Residence"));
    UE_LOG(LogTemp,Display,TEXT("Tidefront scene loaded %d static models, %d motions, %d missing."),Library.Num(),Clips.Num(),Missing.Num());
}
void FFieldScene::Reset(){
    Time=0;Frame=0;KickAt=-1;SwitchAt=0;Run=Recoil=Shake=0;
    HandKey=-1;
    if(Cockpit)Cockpit->SetVisibility(false);
    for(auto& It:Soldiers){
        if(It.Pack)It.Pack->SetVisibility(false);
        if(It.Body)It.Body->SetVisibility(false);
        for(auto* C:It.Firearm)if(C)C->SetVisibility(false);
        It.Visible=false;It.Pose=-1;It.Gun=-1;It.NextTime=It.Updated=It.Volley=0;
    }
    for(auto& R:Rides){
        for(auto* C:R.Pieces)if(C)C->SetVisibility(false);
        R.Model=-1;R.Rotor=R.Angle=R.Smoke=R.Spool=R.Wash=0;
    }
    for(auto* C:Hands)if(C)C->SetVisibility(false);
    for(auto* C:Items)if(C)C->SetVisibility(false);
    for(auto& F:Fragments){if(F.Shape)F.Shape->SetVisibility(false);F.Life=0;}
    for(auto& F:FX){if(F.Plane)F.Plane->SetVisibility(false);F.Life=0;}
    for(auto& F:Sparks){if(F.Light)F.Light->SetVisibility(false);F.Life=0;}
    ResetTrails();ResetAir();ClearScorch();ClearFinale();ResetFixtures();ResetMask();
    if(P.Residence)P.Residence->Reset();
}
void FFieldScene::FrameUpdate(float DT){
    Time+=DT;++Frame;
    UpdateMask();MoveFixtures(DT);
    if(P.Residence)P.Residence->Update(DT,G.Camera);
    if(G.ShowKit||DisplayKey>=0)Inspection();
    if(!DT){
        // A paused screening still permits changing the observer. Reproject
        // the volume against the new depth buffer at the same world tick.
        if(G.Chapter)RenderFinale(0.f);
        return;
    }
    for(const auto& Q:S.players)Animate(Soldiers[Q.id],Q,DT);
    for(int I=0;I<tf::MAX_VEH;++I)Drive(Rides[I],S.vehicles[I],DT);
    Weapon(DT);AirSupport(DT);RenderFinale(DT);
    Effects(DT);RenderTrails(DT);
}
void FFieldScene::Drive(shore::Motor& Motor,const tf::Vehicle& V,float DT){
    using namespace shore;
    const auto& Self=G.Me();
    if(!V.valid||!V.live()&&V.wreck<=0||(!G.Chase&&Self.vehicle==V.id)||
       FVector::DistSquared(G.Camera,Pos(V.p))>FMath::Square(50000.)){
        for(auto* C:Motor.Pieces)if(C&&C->IsVisible())C->SetVisibility(false);
        return;
    }
    const int Type=int(V.kind);
    if(Type<0||Type>=tf::DRIVE_KINDS||Mounts[Type].Num()<3)return;
    const auto& Joints=Mounts[Type];
    if(Motor.Model!=Type){
        Motor.Model=Type;Motor.Damage=0;Motor.Wash=Motor.Spool=0;
        while(Motor.Pieces.Num()<Joints.Num())Motor.Pieces.Add(NewMesh());
        for(int I=0;I<Motor.Pieces.Num();++I){
            auto*& C=Motor.Pieces[I];C->EmptyOverrideMaterials();
            if(I<Joints.Num())SetMesh(C,FString::Printf(TEXT("V_%s_%d"),Vehicle[Type],I));
            else C->SetVisibility(false);
        }
    }
    bool Wreck=!V.live();
    if(Wreck!=(Motor.Damage>0)){
        Motor.Damage=Wreck?1.f:0.f;
        for(auto* C:Motor.Pieces){
            C->EmptyOverrideMaterials();
            if(Wreck)for(int K=0;K<C->GetNumMaterials();++K){
                auto* M=C->CreateDynamicMaterialInstance(K);
                if(M)M->SetVectorParameterValue(TEXT("Tint"),FLinearColor(.092f,.073f,.065f));
            }
        }
    }
    FRotator Hull=Rot(V.yaw,V.pitch);Hull.Roll=V.roll/tf::DEG;
    const FTransform Base(Hull,Pos(V.p));
    const FQuat Turn=FRotator(0,tf::angleDelta(V.yaw,V.turret)/tf::DEG,0).Quaternion();
    const FQuat Lift=FRotator(V.tilt/tf::DEG,0,0).Quaternion();
    if(!Wreck){
        if(V.rotor()){
            Motor.Spool=tf::approach(Motor.Spool,V.empty()?0.f:1.f,DT*(V.empty()?.45f:1.26f));
            Motor.Rotor=FMath::Fmod(Motor.Rotor+DT*Motor.Spool*1480.f,360.f);
        }
        Motor.Angle=FMath::Fmod(Motor.Angle+(DT*V.speed/-.48f)/tf::DEG,360.f);
    }
    for(int K=0;K<Joints.Num();++K){
        auto* C=Motor.Pieces[K];
        C->SetVisibility(true);
        FVector Offset=Joints[K];FQuat Delta=FQuat::Identity;
        if(V.rotor()){
            if(K==1)Delta=FRotator(0,Motor.Rotor,0).Quaternion();
            if(K==2)Delta=(V.kind==tf::Drive::Gunship?FRotator(0,-Motor.Rotor,0):FRotator(Motor.Rotor*3,0,0)).Quaternion();
        }else if(V.jet()){
            if(K>0){
                float T=tf::smooth(2.f,13.f,V.p.y-S.world.ground(V.p));
                if(T>.985f){C->SetVisibility(false);continue;}
                Offset.Z+=T*44.f;
                Delta=FRotator((K==1?-1:1)*81.f*T,0,0).Quaternion();
            }
        }else{
            if(K==1)Delta=Turn;
            if(K==2){
                Delta=Turn*Lift;
                Offset=Joints[1]+Turn.RotateVector(Joints[2]-Joints[1])-Delta.GetForwardVector()*(V.recoil*17.);
            }
            if(K>=3){
                const float Steering=Offset.X>0?FMath::Clamp(S.input[FMath::Clamp(V.occup[0],0,63)].strafe*19.f,-22.f,22.f):0.f;
                Delta=FRotator(Motor.Angle,V.occup[0]<0?0:Steering,0).Quaternion();
            }
        }
        C->SetWorldTransform(FTransform(Delta,Offset)*Base);
    }
    Motor.Wash-=DT;
    if(!Wreck&&Motor.Wash<=0&&FVector::DistSquared(G.Camera,Pos(V.p))<FMath::Square(8300.)){
        const float Clearance=V.p.y-S.world.ground(V.p);
        if(V.rotor()&&Motor.Spool>.58f&&Clearance<8.5f){
            const float Force=Motor.Spool*tf::sat(1.f-Clearance/8.5f);
            const float Axis=float(Frame)*1.754f+V.id;
            for(float Side:{-1.f,1.f}){
                auto Radial=tf::forward(Axis)*Side;
                auto Source=V.p+Radial*2.25f;
                Source.y=S.world.ground(Source)+.18f;
                Sprite(Source,Radial*(3.52f+Force*3.f)+tf::UP*.87f,1,3.1f,.88f,
                       1.23f+WaterWeight*.38f+SnowWeight*.77f,.49f*Force);
            }
            Motor.Wash=.093f;
        }
        if(!V.air()&&FMath::Abs(V.speed)>4.5f&&Clearance<.45f){
            float Spray=tf::sat((FMath::Abs(V.speed)-4.5f)/10.f);
            const auto Fwd=tf::forward(V.yaw)*(V.speed>=0?1.f:-1.f);
            for(float Side:{-1.f,1.f}){
                auto Out=tf::right(V.yaw)*Side;
                auto Source=V.p-Fwd*(V.dims().z*.71f)+Out*(V.dims().x*.91f);
                Source.y=S.world.ground(Source)+.18f;
                Sprite(Source,Out*1.19f-Fwd*.75f+tf::UP*(.26f+.48f*Spray),1,1.39f,.64f,
                    1.02f+.59f*WaterWeight+.72f*SnowWeight,Spray*(.21f+.29f*WaterWeight+.52f*SnowWeight));
            }
            Motor.Wash=.091f;
        }
    }
    Motor.Smoke-=DT;
    if(Motor.Smoke<=0&&(Wreck||V.hp<V.maxHp()*.36f||V.smoke>0)){
        Motor.Smoke=Wreck?.23f:.39f;
        const auto Location=V.center()-tf::forward(V.yaw)*.84f+tf::UP*.7f;
        Sprite(Location,{.18f,1.75f,.04f},1,3.6f,3.45f,.44f);
        if(Wreck||V.hp<.18f*V.maxHp())Sprite(Location,{.11f,1.f,.12f},2,2.7f,1.22f,1.2f);
    }
}
