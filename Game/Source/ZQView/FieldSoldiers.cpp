#include "FieldScene.h"
#include "Engine/SkeletalMesh.h"
#include "Components/PoseableMeshComponent.h"
#include "Serialization/MemoryReader.h"
#include "Misc/FileHelper.h"

void FFieldScene::LoadClips(){
    TArray<uint8> Bytes;
    if(!Ranger||!FFileHelper::LoadFileToArray(Bytes,*shore::Data(TEXT("ranger.anim"))))return;
    FMemoryReader In(Bytes);
    uint32 Signature,Bones,Count;
    In<<Signature<<Bones<<Count;
    const auto& Skeleton=Ranger->GetRefSkeleton();
    if(Signature!=0x31475154||Skeleton.GetNum()!=int32(Bones)||Bones!=66||Count!=26){
        UE_LOG(LogTemp,Error,TEXT("Ranger rig mismatch %d / %u"),Skeleton.GetNum(),Bones);return;
    }
    for(int J=0;J<int(Bones);++J)Parents.Add(Skeleton.GetParentIndex(J));
    for(uint32 K=0;K<Count;++K){
        auto& Motion=Clips.AddDefaulted_GetRef();
        ANSICHAR Tag[33]={};In.Serialize(Tag,32);
        Motion.Name=FName(UTF8_TO_TCHAR(Tag));In<<Motion.Count<<Motion.Length;
        if(Motion.Count<2||Motion.Count>512||Motion.Length<=0){Clips.Reset();return;}
        Motion.Key.Reserve(int32(Motion.Count*Bones));
        for(uint32 N=0;N<Motion.Count*Bones;++N){
            float Values[7]={};In.Serialize(Values,sizeof Values);
            FQuat Q(Values[3],Values[4],Values[5],Values[6]);Q.Normalize();
            Motion.Key.Emplace(Q,FVector(Values[0],Values[1],Values[2]));
        }
    }
    if(In.IsError())Clips.Reset();
    if(Clips.Num()==26)BuildHands();
}
void FFieldScene::BuildHands(){
    // Align each palm to the authored grip, then curl the phalanges around
    // the fore-end and pistol grip. Compute each local rotation just once.
    const auto& Rest=Ranger->GetRefSkeleton().GetRefBonePose();
    auto WristFrame=[](FVector Across,FVector Knuckles){return FRotationMatrix::MakeFromXY(Across,Knuckles).ToQuat();};
    auto V=[&](int J){return Rest[J].GetLocation();};
    Grips[11]=WristFrame({1,.06,-.29},{.3,-.12,1})*WristFrame(V(16),V(28)-V(24)).Inverse();
    Grips[35]=WristFrame({.36,.92,.08},{.95,-.25,0})*WristFrame(V(44),V(40)-V(52)).Inverse();
    auto Curl=[&](int Wrist,int Start,FVector A,FVector B,FVector C,FQuat* Shape=nullptr){
        if(!Shape)Shape=Grips+Wrist;
        FQuat Delta=Shape[0];
        const FVector Dirs[3]={A,B,C};
        for(int K=0;K<3;++K){
            FVector Link=V(Start+K+1);
            if(Link.Size()>12.||Link.Size()<.3)Link=V(Start+K);
            const auto World=FQuat::FindBetweenNormals(Delta.RotateVector(Link.GetSafeNormal()),Dirs[K].GetSafeNormal())*Delta;
            Shape[Start+K-Wrist]=(Delta.Inverse()*World).GetNormalized();
            Delta=World;
        }
        Shape[Start+3-Wrist]=FQuat::Identity;
    };
    for(int J:{20,24})Curl(11,J,{.97,-.22,.05},{-.19,-1,.09},{-1,-.12,.05});
    Curl(11,16,{.97,-.19,-.135},{-.19,-1,-.03},{-1,-.21,.05});
    // Lowered rifles have a straight index finger on the outside of the
    // receiver. Keep its three links clear of the opposite side on raise.
    Curl(11,28,{1,.17,.56},{1,.04,.25},{1,-.04,.04});
    for(int K=0;K<4;++K)RestingIndex[K]=Grips[28+K];
    Curl(11,28,{1,.06,.03},{.76,-.66,.09},{-.38,-1,-.03});
    Curl(11,12,{.75,-.66,.09},{1,-.15,-.1},{1,.2,-.18});
    for(int J:{40,44,48,52})Curl(35,J,{.12,.51,.85},{.01,-.12,1},{0,-.89,.54});
    Curl(35,36,{.48,-.09,1},{.55,.17,.82},{.26,.86,.21});
    // The radio is cupped by an open hand. These axes are local to the
    // head, so the palm stays on the earpiece when the actor nods.
    Earpiece[0]=WristFrame({-.47,.19,.89},{-.89,.01,-.47})*WristFrame(V(44),V(40)-V(52)).Inverse();
    Curl(35,36,{-.86,.3,.21},{-.85,.39,.18},{-.74,.62,.23},Earpiece);
    for(int J:{40,44,48,52}){
        double Bend=-.5+.042*(J-40);
        Curl(35,J,{Bend,.17,1},{Bend-.09,.27,1},{Bend-.19,.51,1},Earpiece);
    }
}
namespace {
    // The animation tracks supply a natural elbow plane. Fit the forearm
    // to the grip location on each weapon without scaling either bone.
    void TwoBone(FTransform* CS,FTransform* LS,int Upper,FVector To,float Alpha,float Radio=0.f){
        auto A=CS[Upper].GetLocation(),B=CS[Upper+1].GetLocation(),C=CS[Upper+2].GetLocation();
        To=FMath::Lerp(C,To,double(Alpha));
        const FVector Dir=(To-A).GetSafeNormal();
        const double La=(B-A).Size(),Lb=(C-B).Size();
        const double D=FMath::Clamp(double((To-A).Size()),FMath::Abs(La-Lb)+.1,La+Lb-.02);
        // Keep bent elbows to the outside instead of folding across the torso.
        FVector Guide=FMath::Lerp((B-A).GetSafeNormal(),FVector(-.31,Upper==9?.94:-.71,-1.04),.74);
        if(Radio>0.f)Guide=FMath::Lerp(Guide,FVector(.24,-.42,-1.21),double(Radio));
        FVector Side=Guide-Dir*(Guide|Dir);
        if(!Side.Normalize())return;
        const double Run=(La*La-Lb*Lb+D*D)/(2*D);
        const FVector Elbow=A+Dir*Run+Side*FMath::Sqrt(FMath::Max(0.,La*La-Run*Run));
        auto X=FQuat::FindBetweenVectors(B-A,Elbow-A);
        auto Y=FQuat::FindBetweenVectors(C-B,A+Dir*D-Elbow);
        auto Old=CS[Upper].GetRotation();
        auto Parent=Old*LS[Upper].GetRotation().Inverse();
        LS[Upper].SetRotation((Parent.Inverse()*X*Old).GetNormalized());
        LS[Upper+1].SetRotation(((X*Old).Inverse()*Y*CS[Upper+1].GetRotation()).GetNormalized());
        CS[Upper].SetRotation((X*Old).GetNormalized());
        CS[Upper+1]=LS[Upper+1]*CS[Upper];
        CS[Upper+2]=LS[Upper+2]*CS[Upper+1];
    }
    bool MovingPose(int Clip){
        return Clip==1||Clip==2||Clip==3||Clip==5||Clip==9||Clip==17||Clip==18||Clip==19||Clip==21;
    }
}
void FFieldScene::Animate(shore::Trooper& Man,const tf::Player& Q,float DT){
    using namespace shore;
    if(Clips.Num()!=26||!Ranger)return;
    const float Distance=float(FVector::Distance(G.Camera,Pos(Q.p))*.01);
    const bool Show=Q.active&&Q.id!=S.localId&&Q.vehicle<0&&(Q.alive()||Q.dead>tf::RESPAWN_WAIT-.72f)&&Distance<290.f;
    if(!Show){
        if(Man.Visible){
            Man.Body->SetVisibility(false);
            if(Man.Pack)Man.Pack->SetVisibility(false);
            for(auto* C:Man.Firearm)if(C)C->SetVisibility(false);
            Man.Visible=false;Man.Gun=Man.Pose=-1;
        }
        return;
    }
    if(!Man.Body){
        auto* C=Make<UPoseableMeshComponent>();
        C->SetReceivesDecals(false);
        C->SetSkinnedAssetAndUpdate(Warden&&Distance<32.f?Warden:Ranger,true);
        C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        C->SetGenerateOverlapEvents(false);
        C->SetBoundsScale(1.32f);
        C->VisibilityBasedAnimTickOption=EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
        Man.Body=C;
    }
    auto* C=Man.Body;
    // Hysteresis keeps the close-up mesh from flickering at the LOD boundary.
    const bool Detailed=Warden&&(Distance<29.f||(C->GetSkinnedAsset()==Warden&&Distance<35.f));
    auto* BodyMesh=Detailed?Warden:Ranger;
    const bool Replace=C->GetSkinnedAsset()!=BodyMesh;
    if(Replace)C->SetSkinnedAssetAndUpdate(BodyMesh,true);
    if(Replace||Man.Team!=Q.team){
        Man.Team=Q.team;C->EmptyOverrideMaterials();
        for(int I=0;I<C->GetNumMaterials();++I){
            auto* M=C->CreateDynamicMaterialInstance(I);
            if(!M)continue;
            FLinearColor Tone=Q.team?FLinearColor(1.25f,.99f,.72f):FLinearColor(.78f,.92f,1.07f);
            if(I==4)Tone=Q.team?FLinearColor(1.43f,1.05f,.72f):FLinearColor(.58f,.74f,.84f);
            if(I==3||I==6)Tone=Q.team?FLinearColor(1.22f,.94f,.66f):FLinearColor(.65f,.83f,.87f);
            if(I==2||I==4)Tone*=.83f+.18f*tf::noise(Q.id*609+42);
            M->SetVectorParameterValue(TEXT("Tint"),Tone);
        }
    }
    if(!Man.Visible){C->SetVisibility(true);Man.Visible=true;Man.Yaw=Q.yaw;Man.Pitch=Q.pitch;}
    const bool Ads=Q.aim||Q.fired||Time<Man.Volley;
    Man.Yaw=tf::angleLerp(Man.Yaw,Q.yaw,FMath::Min(1.f,DT*22.f));
    Man.Pitch=FMath::Lerp(Man.Pitch,Q.pitch,FMath::Min(1.f,DT*22.f));
    const float Speed=Q.vel.flat();
    const bool Moving=Speed>.42f;
    int Pose;
    if(!Q.alive())Pose=14;
    else if(Q.slide>0)Pose=7;
    else if(!Q.grounded)Pose=6;
    else if(Q.height<.97f)Pose=Moving?9:8;
    else if(Q.load>0)Pose=11;
    else if(Q.throwable()&&Q.commitTime>0)Pose=12;
    else if(Q.height<1.46f)Pose=Ads?(Moving?5:4):(Moving?21:20);
    else if(Speed>6.2f)Pose=Ads?3:19;
    else if(Speed>3.7f)Pose=Ads?2:17;
    else Pose=Ads?(Moving?1:0):(Moving?18:16);
    const int WeaponID=Q.carrying()?(Q.launcher()?19:Q.satchel()?20:Q.detonator()?21:Q.console()?22:18):Q.gun();
    const int Support=WeaponID<16?Q.kit.grip:0;
    int WeaponKey=WeaponID+(Q.kit.scope+Q.kit.muzzle*3+Support*9+Q.kit.mag*27)*24;
    bool Change=WeaponKey!=Man.Gun;
    const auto& Clip=Clips[Pose];
    FTransform Base(Rot(Man.Yaw),Pos(Q.p));
    C->SetWorldTransform(Base);
    const bool ShowPack=Q.alive()&&Distance<72.f;
    if(!ShowPack&&Man.Pack&&Man.Pack->IsVisible())Man.Pack->SetVisibility(false);
    if(Distance>95.f&&Time<Man.NextTime&&Man.Pose==Pose&&!Change){
        if(Man.Firearm[0]&&Man.Firearm[0]->IsVisible()){
            FVector Move=Base.GetLocation()-Man.Previous;
            for(auto* Part:Man.Firearm)if(Part)Part->AddWorldOffset(Move);
        }
        Man.Previous=Base.GetLocation();return;
    }
    Man.Previous=Base.GetLocation();
    float Delta=FMath::Clamp(Time-Man.Updated,.0001f,.2f);
    Man.Updated=Time;Man.NextTime=Time+(Distance>160?.095f:Distance>95?.054f:0.f);
    bool Cut=Man.Pose<0;
    if(Man.Pose!=Pose){
        if(!MovingPose(Pose)||!MovingPose(Man.Pose))Man.Position=MovingPose(Pose)?tf::noise(Q.id):0.f;
        Man.Pose=Pose;
    }
    float Rate=MovingPose(Pose)?FMath::Clamp(Speed/(Speed>6.2f?7.6f:Speed>3.7f?5.f:2.34f),.55f,1.6f):1.f;
    if(MovingPose(Pose)&&tf::dot(tf::forward(Q.yaw),Q.vel)<-.9f)Rate=-Rate;
    const bool Settle=Pose==0||Pose==4||Pose==8||Pose==16||Pose==20;
    // Preserve foot and shoulder contact. The source loops include pivots.
    if(Settle)Man.Position=.165f;
    else Man.Position+=Delta*Rate/Clip.Length;
    if(Pose==11)Man.Position=tf::sat(1-Q.load/Q.kit.reloadTime(Q.slot));
    else if(Pose==14){
        // Start the fall at incapacitation. Hold its grounded final pose through
        // rescue and removal. Never replay the standing prefix when skipping.
        const float Fallen=tf::sat((tf::RESCUE_TIME+tf::RESPAWN_WAIT-Q.dead)*1.04f);
        Man.Position=FMath::Min(.999f,.08f+Fallen*.92f);
    }
    else Man.Position-=FMath::FloorToFloat(Man.Position);
    float T=Man.Position*(Clip.Count-1);
    int I=FMath::Clamp(int(T),0,int(Clip.Count)-2);
    auto& Bone=C->BoneSpaceTransforms;
    if(Bone.Num()!=66)return;
    const auto* A=Clip.Key.GetData()+I*66;
    const float Weight=Cut?1.f:1-FMath::Exp(-Delta*(Pose==14?29.f:18.f));
    FTransform Global[66];
    if(Man.BasePose.Num()!=66)Man.BasePose.SetNum(66);
    // In the supplied clips the wide ready stance leaves one sole above
    // the floor. Share a single balanced contact pose between low and high
    // ready. Borrow only the pelvis and legs, never the flinch or its clock.
    constexpr int ContactKey=4;
    const auto& Contact=Clips[22];
    const bool Plant=(Pose==0||Pose==16)&&Contact.Count>ContactKey&&Contact.Name==TEXT("hit");
    for(int J=0;J<66;++J){
        FTransform Local;
        if(Plant&&(J==1||J>=56)){
            Local=Contact.Key[ContactKey*66+J];
            if(J==1)Local.AddToTranslation(FVector(0,0,-.49));
        }else Local.Blend(A[J],A[J+66],T-I);
        if(J==2||J==3||J==4){
            float Pitch=Q.alive()&&Q.height>.98f?FMath::Clamp(Man.Pitch/tf::DEG,-46.f,51.f):0.f;
            auto Angles=FRotator(Pitch*.24f,0,Q.lean*-9.f).Quaternion();
            Local.SetRotation((Angles*Local.GetRotation()).GetNormalized());
        }
        if(Cut)Man.BasePose[J]=Local;
        else Man.BasePose[J].BlendWith(Local,Weight);
        Bone[J]=Man.BasePose[J];
        Global[J]=Parents[J]>=0?Bone[J]*Global[Parents[J]]:Bone[J];
    }
    const float Lift=Ads?1.f:0.f;
    Man.AimWeight=Cut?Lift:tf::approach(Man.AimWeight,Lift,Delta*6.2f);
    const float Ready=shore::Ease(Man.AimWeight);
    const bool LivePose=Q.alive()&&Pose!=7&&Pose!=9&&Pose!=12;
    if(LivePose){
        auto Eye=FRotator(FMath::Clamp(Man.Pitch/tf::DEG,-46.f,49.f)+(Pose==11?-22.f:Pose==19?-8.f:-3.f),-2,Ready*6.5f);
        if(G.FilmEye&&Q.id==1){Eye.Yaw+=G.FilmHead;Eye.Roll-=5.5*G.FilmRadio;}
        auto Rotation=FQuat::Slerp(Global[6].GetRotation(),Eye.Quaternion(),.93);
        Bone[6].SetRotation((Global[5].GetRotation().Inverse()*Rotation).GetNormalized());
        Global[6]=Bone[6]*Global[5];
    }
    float Lower=FMath::Lerp(Pose==19?-38.f:Q.height<1?-2.f:-19.f,.35f,Ready);
    if(Pose==11)Lower=16;
    const auto RH=Global[11].GetTranslation();
    FVector Grip=RH+FVector(5.6,-3.2,-3.1);
    if(Pose==9||Pose==8)Grip=RH+FVector(2,-2,1);
    FRotator Aim(FMath::Clamp(Man.Pitch/tf::DEG,-51.f,53.f)+Lower+(Time<Man.Volley?1.15f:0.f),Ads?-3.f:-8.f,Pose==11?35.f:0.f);
    if(LivePose&&Pose!=11&&(WeaponID<18||WeaponID==19)){
        FVector Shoulder=Global[9].GetLocation();
        FVector High=Global[6].GetLocation()+Aim.RotateVector(FVector(Q.slot?21:11.8,6.1,Q.slot?1.4:-1.15));
        FVector Low=Shoulder+Aim.RotateVector(FVector(27,-8,-7.8));
        Grip=FMath::Lerp(Low,High,double(Ready));
        if(Pose==8)Grip.Z=FMath::Max(Grip.Z,24.);
        if(WeaponID==19){
            Grip.Z-=7+14*Ease(Q.raiseTime/Q.raiseDuration());
            Aim.Roll-=22.f*tf::smooth(.1f,.6f,Q.recovery);
        }
    }
    FTransform Relative(Aim,Grip);
    FString Name=Guns[Q.gun()];
    const auto Spec=Specs.FindRef(Name);
    if(LivePose&&Pose!=11&&(WeaponID<18||WeaponID==19)){
        auto AttachHand=[&](int Hand,FVector Offset){
            TwoBone(Global,Bone.GetData(),Hand-2,Relative.TransformPosition(Offset),1.f);
            FQuat Fit=Global[Hand-1].GetRotation().Inverse()*Relative.GetRotation()*Grips[Hand];
            Bone[Hand].SetRotation(Fit.GetNormalized());
            for(int J=Hand+1;J<=Hand+20;++J)Bone[J].SetRotation(Grips[J]);
        };
        FVector Hold=WeaponID==19?FVector(29,0,0):Q.slot?FVector(5,0,-3):Spec.LH;
        Hold+=shore::Firearm::Palm(Support);
        Hold.X=FMath::Min(Hold.X,30.);
        const bool LongGrip=WeaponID<16;
        AttachHand(11,LongGrip?FVector(-9.18,2.32,-.39):FVector(-8.2,2.2,1.2));
        if(LongGrip)for(int K=0;K<4;++K){
            Bone[28+K].SetRotation(FQuat::Slerp(RestingIndex[K],Grips[28+K],double(Ready)));
        }
        AttachHand(35,Hold+FVector(-5.1,-9.65,-3.1));
        if(G.FilmEye&&Q.id==1&&G.FilmRadio>0){
            const FVector Palm=Hold+FVector(-5.1,-9.65,-3.1);
            const FVector Target=Global[6].TransformPosition(FVector(7.85,-18.64,-6.31));
            const FVector Arc=FVector(7,-13,5)*FMath::Sin(PI*G.FilmRadio);
            TwoBone(Global,Bone.GetData(),33,FMath::Lerp(Relative.TransformPosition(Palm),Target,double(G.FilmRadio))+Arc,1.f,G.FilmRadio);
            FQuat Hand=FQuat::Slerp(Relative.GetRotation()*Grips[35],Global[6].GetRotation()*Earpiece[0],G.FilmRadio);
            Bone[35].SetRotation((Global[34].GetRotation().Inverse()*Hand).GetNormalized());
            for(int K=1;K<=20;++K)Bone[35+K].SetRotation(FQuat::Slerp(Grips[35+K],Earpiece[K],G.FilmRadio));
        }
    }
    C->MarkRefreshTransformDirty();
    if(ShowPack){
        if(!Man.Pack||Man.PackKey!=Q.kit.role+4*Q.team){
            Man.PackKey=Q.kit.role+4*Q.team;
            SetMesh(Man.Pack,FString::Printf(TEXT("Kit_%d"),int(Q.kit.role)));
            Man.Pack->EmptyOverrideMaterials();
            const auto Tone=Q.team?FLinearColor(1.12f,.97f,.77f):FLinearColor(.62f,.79f,.85f);
            for(int Slot=0;Slot<Man.Pack->GetNumMaterials();++Slot)
                if(auto* Mat=Man.Pack->CreateDynamicMaterialInstance(Slot))Mat->SetVectorParameterValue(TEXT("Tint"),Tone);
        }
        Man.Pack->SetVisibility(true);
        Man.Pack->SetWorldTransform(Global[4]*Base);
    }
    if(Change){
        Man.Gun=WeaponKey;
        SetMesh(Man.Firearm[0],WeaponID==22?TEXT("W_Pointer"):WeaponID==21?TEXT("W_Trigger"):
            WeaponID==20?TEXT("W_Satchel"):WeaponID==19?TEXT("W_Launcher"):WeaponID==18?TEXT("W_Grenade"):Firearms[WeaponID][0]);
        SetMesh(Man.Firearm[1],WeaponID==21?FString(TEXT("W_Switch")):WeaponID==19?FString(TEXT("W_TubeRing")):
            WeaponID<18?Magazine(WeaponID,Q.kit.mag):FString());
        SetMesh(Man.Firearm[2],WeaponID<18?Firearms[WeaponID][2]:FString());
        bool Rifle=WeaponID<16;
        SetMesh(Man.Firearm[3],!Rifle?FString():OpticName(WeaponID,Q.kit.scope));
        SetMesh(Man.Firearm[4],!Rifle?FString():TipName(Q.kit.muzzle));
        SetMesh(Man.Firearm[5],shore::Firearm::Handle(Support));
    }
    const auto GripPose=Relative*Base;
    const bool HasGun=Q.alive()&&Distance<175&&!(Q.throwable()&&Q.recovery>0);
    for(int J=0;J<3;++J)if(auto* Part=Man.Firearm[J]){
        bool Active=J==0||(J==1&&(WeaponID==19||WeaponID==21))||(WeaponID<18&&!Firearms[WeaponID][J].IsEmpty());
        Part->SetVisibility(HasGun&&Active);
        if(HasGun&&Active){
            auto Fit=GripPose;
            if(J==1&&WeaponID<16&&Q.kit.mag==1)Fit.SetScale3D(FVector(1,1,1.24));
            Part->SetWorldTransform(Fit);
        }
    }
    if(auto* Optic=Man.Firearm[3]){
        Optic->SetVisibility(HasGun&&WeaponID<16&&Distance<45);
        if(Optic->IsVisible())Optic->SetWorldTransform(FTransform(Glass(Q.gun(),Q.kit.scope,Spec))*GripPose);
    }
    if(auto* Handle=Man.Firearm[5]){
        Handle->SetVisibility(HasGun&&Support!=0&&Distance<44);
        if(Handle->IsVisible())Handle->SetWorldTransform(FTransform(Spec.Support)*GripPose);
    }
    FVector Port=WeaponID==19?FVector(90,0,11):Spec.Port;
    if(auto* Pipe=Man.Firearm[4]){
        Pipe->SetVisibility(HasGun&&WeaponID<16&&Q.kit.muzzle>0&&Distance<57);
        if(Pipe->IsVisible()){
            const double L=Q.kit.muzzle==2?16.4:6.7;
            Pipe->SetWorldTransform(FTransform(Port+FVector(.45*L,0,0))*GripPose);
            Port.X+=L;
        }
    }
    Man.Muzzle=GripPose.TransformPosition(Port);
}
