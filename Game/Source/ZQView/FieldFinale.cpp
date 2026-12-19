#include "FieldScene.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture.h"
#include "Components/PointLightComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Math/RotationMatrix.h"
#include "Misc/FileHelper.h"

// All scene time comes from the shared round. Re-entering the view, skipping a
// frame or joining late samples the existing fall without replaying the flash.
struct FArchitecturalPiece {
    UStaticMeshComponent* Mesh=nullptr;
    FVector Origin{},Pivot{};
    int Label=0,Side=0,Role=0,Batch=-1;
    FVector Size=FVector::OneVector;
    float Cue=0;
    bool Landed=false,Airborne=false;
};
struct FPanelDraw {
    UInstancedStaticMeshComponent* Instances=nullptr;
    TArray<FTransform> Transforms;
};
struct FFacadeFlare {
    UStaticMeshComponent* Plane=nullptr;
    UMaterialInstanceDynamic* Flow=nullptr;
};
struct FFinaleStage {
    FFacadeFlare Flames[16];
    TArray<FArchitecturalPiece> Walls;
    TArray<FPanelDraw> Panels;
    UStaticMeshComponent* Capsule=nullptr;
    UStaticMeshComponent* Plane=nullptr;
    UMaterialInstanceDynamic* Pillar=nullptr;
    UPointLightComponent* Key=nullptr;
    UInstancedStaticMeshComponent* Flying[6]={};
    UInstancedStaticMeshComponent* Heaps=nullptr;
    TArray<FTransform> X[6];
    TArray<int32> Begun,Embers;
    int Prepared=0,Prev=-1;
    UMaterialInstanceDynamic* Core=nullptr;
    int Count()const{
        int N=Heaps->GetInstanceCount();
        for(const auto& B:Walls)N+=B.Mesh&&B.Mesh->IsVisible()?1:0;
        for(const auto& Batch:Panels)N+=Batch.Instances->GetInstanceCount();
        for(auto* C:Flying)N+=C->GetInstanceCount();
        return N;
    }
    void Clear(){
        for(auto& B:Walls){if(B.Mesh)B.Mesh->SetVisibility(false);B.Landed=B.Airborne=false;}
        for(auto& Batch:Panels){Batch.Instances->ClearInstances();Batch.Transforms.Reset();}
        for(auto& L:Flames)if(L.Plane)L.Plane->SetVisibility(false);
        for(auto* C:Flying)C->ClearInstances();
        Heaps->ClearInstances();Begun.Init(-1,Begun.Num());Embers.Init(-1,Begun.Num());
        Key->SetVisibility(false);Plane->SetVisibility(false);Capsule->SetVisibility(false);
        Prepared=0;Prev=-1;
    }
};
bool FFieldScene::VolumeVisible()const{return Finale&&Finale->Plane->IsVisible();}
int FFieldScene::StagePieces()const{return Finale?Finale->Count():0;}
void FFieldScene::ClearFinale(){if(Finale)Finale->Clear();}
void FFieldScene::InitFinale(){
    Finale=MakeShared<FFinaleStage>();
    auto& F=*Finale;
    F.Begun.Init(-1,int32(S.world.ruins.size()));F.Embers.Init(-1,F.Begun.Num());
    TArray<FString> Rows;
    TMap<FString,int32> Indices;
    if(FFileHelper::LoadFileToStringArray(Rows,*shore::Data(TEXT("breakaway.tsv")))){
        for(const FString& Row:Rows){
            TArray<FString> Col;Row.ParseIntoArray(Col,TEXT("\t"),false);
            if(Col.Num()!=11||!Col[0].StartsWith(TEXT("Break_")))continue;
            auto& B=F.Walls.AddDefaulted_GetRef();
            B.Label=FCString::Atoi(*Col[1]);B.Side=FCString::Atoi(*Col[5]);
            B.Cue=FCString::Atof(*Col[6]);B.Role=FCString::Atoi(*Col[7]);
            B.Origin=B.Pivot=FVector(FCString::Atod(*Col[2]),-FCString::Atod(*Col[3]),FCString::Atod(*Col[4]))*100.;
            if(B.Role==4)for(auto& Other:F.Walls)if(Other.Role==4){B.Pivot=Other.Pivot;break;}
            if(B.Role<6){
                B.Mesh=NewMesh(false,true);B.Mesh->SetStaticMesh(Model(Col[0]));
                continue;
            }
            if(!Indices.Contains(Col[0])){
                Indices.Add(Col[0],F.Panels.Num());
                auto& Draw=F.Panels.AddDefaulted_GetRef();
                auto* Group=Draw.Instances=Make<UInstancedStaticMeshComponent>();
                Group->SetCollisionEnabled(ECollisionEnabled::NoCollision);Group->SetGenerateOverlapEvents(false);
                Group->SetAffectDistanceFieldLighting(false);Group->SetCastShadow(true);
                Group->SetStaticMesh(Model(Col[0]));
            }
            B.Batch=Indices.FindChecked(Col[0]);
            B.Size=FVector(FCString::Atod(*Col[8]),FCString::Atod(*Col[9]),FCString::Atod(*Col[10]));
            // The same model can occur on either side of a wave. Find the
            // actual band at its pivot once and retain it across rounds.
            if(S.world.scenic(B.Label)){
                const auto& Region=S.world.ruins[B.Label];
                auto Anchor=shore::From(B.Pivot);
                float Best=49.f;int Rank=-1;
                for(int J=0;J<int(Region.order.size());++J){
                    auto Delta=S.world.parts[Region.order[J]].c-Anchor;
                    float D=Delta.len2();
                    if(D<Best){Best=D;Rank=J;}
                }
                if(Rank>=0){
                    int Stage=int(std::upper_bound(Region.edge.begin(),Region.edge.end(),Rank)-Region.edge.begin())-1;
                    float Contact=Stage/float(tf::Ruin::BANDS);
                    B.Cue=FMath::Clamp(Contact-(B.Role==7?.031f:.098f),0.f,.87f);
                }
            }
        }
    }
    if(F.Walls.Num()!=434||F.Panels.Num()!=63)Missing.Add(TEXT("breakaway.tsv version"));
    F.Plane=NewMesh(false,false);
    F.Plane->SetStaticMesh(Quad);
    F.Plane->SetTranslucentSortPriority(2);
    F.Plane->SetBoundsScale(5.f);
    auto* Material=Asset<UMaterialInterface>(TEXT(""),TEXT("M_Pillar"));
    if(Material){
        F.Pillar=Keep(UMaterialInstanceDynamic::Create(Material,&P));
        F.Plane->SetMaterial(0,F.Pillar);
    }
    if(auto* Flare=Asset<UMaterialInterface>(TEXT(""),TEXT("M_Flare"))){
        for(auto& L:F.Flames){
            L.Plane=NewMesh(false,false);L.Plane->SetStaticMesh(Quad);
            L.Plane->SetTranslucentSortPriority(1);
            L.Flow=Keep(UMaterialInstanceDynamic::Create(Flare,&P));
            L.Plane->SetMaterial(0,L.Flow);
        }
    }
    F.Capsule=NewMesh();
    F.Capsule->SetStaticMesh(Model(TEXT("V_Curtain")));
    for(int I=0;I<F.Capsule->GetNumMaterials();I++){
        auto* M=F.Capsule->GetMaterial(I);
        if(M&&M->GetName()==TEXT("I_Q_Lamp"))F.Core=F.Capsule->CreateDynamicMaterialInstance(I);
    }
    F.Key=Make<UPointLightComponent>();F.Key->SetVisibility(false);
    F.Key->SetIntensityUnits(ELightUnits::Candelas);F.Key->SetCastShadows(false);
    F.Key->SetIndirectLightingIntensity(0);F.Key->SetVolumetricScatteringIntensity(.19f);
    auto MakeCluster=[&](int Kind,bool Cast){
        auto* C=Make<UInstancedStaticMeshComponent>();
        C->SetCollisionEnabled(ECollisionEnabled::NoCollision);C->SetGenerateOverlapEvents(false);
        C->SetAffectDistanceFieldLighting(false);C->SetCastShadow(Cast);
        C->SetStaticMesh(Model(FString::Printf(TEXT("Rift_%d"),Kind)));
        return C;
    };
    F.Heaps=MakeCluster(3,true);
    for(int I=0;I<6;I++)F.Flying[I]=MakeCluster(I,I==5);
}
namespace {
    void UpdateBatch(UInstancedStaticMeshComponent* C,TArray<FTransform>& Batch){
        int Count=C->GetInstanceCount();
        if(Batch.Num()!=Count){
            if(Count)C->ClearInstances();
            if(!Batch.IsEmpty())C->AddInstances(Batch,false,true,false);
        }else if(Count)C->BatchUpdateInstancesTransforms(0,Batch,true,true,true);
    }
}
void FFieldScene::RenderFinale(float DT){
    using namespace tf;
    using shore::Pos;
    auto& F=*Finale;auto& W=S.world;auto& White=W.white;
    const int Tick=S.tick;
    const V Eye=shore::From(G.Camera);
    const int Age=White.used()?Tick-White.start:-1;
    const int Relative=Age-Whiteout::IMPACT;
    const float T=Relative*STEP;
    // Warm a few materials per frame before a full scene edit.
    if(Age>=0&&Age<Whiteout::IMPACT){
        for(int I=0;I<3&&F.Prepared<Campus.Num();I++){
            auto& Surface=Campus[F.Prepared++];
            if(!Surface.Applied)ApplyMask(Surface,false);
        }
    }
    const bool Visible=Age>=Whiteout::RELEASE&&Relative<0;
    if(Visible!=F.Capsule->IsVisible())F.Capsule->SetVisibility(Visible);
    if(Visible){
        const auto Location=White.prop(Age);
        auto Turn=shore::Dir(White.prop(Age+1)-Location).Rotation();
        Turn.Roll=Age*.89f;
        F.Capsule->SetWorldTransform(FTransform(Turn,Pos(Location)));
        if(F.Core)F.Core->SetScalarParameterValue(TEXT("Luminance"),Exposure()*(23400+17000*sq(FMath::Sin(Age*.047f))));
    }
    const bool Fire=White.visible(Tick)&&Relative>=0;
    if(Fire!=F.Plane->IsVisible())F.Plane->SetVisibility(Fire);
    if(Fire&&F.Pillar){
        const FVector Front=G.Facing.Vector();
        const auto Side=G.Facing.Quaternion().GetRightVector();
        auto Face=FRotationMatrix::MakeFromXZ(Side,-Front).ToQuat();
        const auto Offset=shore::Dir(Eye-White.stage);
        F.Plane->SetWorldTransform(FTransform(Face,G.Camera+Front*198.,FVector(18.)));
        F.Pillar->SetVectorParameterValue(TEXT("Observer"),FLinearColor(Offset.X,Offset.Y,Offset.Z));
        F.Pillar->SetVectorParameterValue(TEXT("ViewAxis"),FLinearColor(Front.X,Front.Y,Front.Z));
        F.Pillar->SetVectorParameterValue(TEXT("Stage"),FLinearColor(T,White.stage.y,Exposure()*9600.f));
        F.Pillar->SetScalarParameterValue(TEXT("SampleCount"),G.FeedbackRoll?102.f:P.Quality==2?66.f:P.Quality==1?48.f:36.f);
        if(F.Prev<0&&T<.2f){
            for(int J=0;J<95;++J){
                Rng R(8719+17*J);auto Lift=(R.dir()+tf::UP*R.range(.08f,1.92f)).unit();
                Burst(White.stage+Lift*1.1f,Lift*R.range(62.f,166.f),R.range(.73f,2.82f),R.range(.108f,.315f),J%3==0);
            }
        }
    }
    if(Visible||(Fire&&T<13)){
        auto* L=F.Key;if(!L->IsVisible())L->SetVisibility(true);
        L->SetWorldLocation(Pos(Visible?White.prop(Age):White.stage+tf::UP*(5+86*smooth(0,9,T))));
        L->SetLightColor(FLinearColor(1.f,Visible?.42f:.295f,.064f));
        L->SetAttenuationRadius(Visible?2800:43600);L->SetSourceRadius(Visible?122:2360);
        const float Energy=Visible?90500.f:(3.3e8f*FMath::Exp(-T*2.58f)+7.5e7f*FMath::Exp(-T*.38f))*(1.f-smooth(8,13,T));
        L->SetIntensity(Energy*Exposure());
    }else if(F.Key->IsVisible())F.Key->SetVisibility(false);
    F.Prev=Relative;
    int FlareCount=0;
    auto Flame=[&](V At,float Seconds,float Size,int Seed){
        if(Seconds<.001f||Seconds>4.46f||FlareCount>=int(UE_ARRAY_COUNT(F.Flames)))return;
        if(!F.Flames[FlareCount].Flow)return;
        const float Phase=1.f-FMath::Exp(-Seconds*4.75f);
        const float Radius=Size*(.15f+.71f*Phase+.094f*Seconds);
        At.y+=Size*(.19f*Phase+.367f*Seconds);
        At+=tf::X*Seconds*(.54f+noise(148*Seed));
        const auto RelativeToEye=shore::Dir(Eye-At);
        const float D=float(RelativeToEye.Length());
        if(D>454.f)return;
        const auto Front=G.Facing.Vector();
        if(RelativeToEye.Dot(Front)>Radius*1.54f)return;
        auto& J=F.Flames[FlareCount++];
        const auto Side=G.Facing.Quaternion().GetRightVector();
        auto Face=FRotationMatrix::MakeFromXZ(Side,-Front).ToQuat();
        const bool Inside=D<Radius*3.7f;
        if(!Inside){
            const auto Toward=RelativeToEye.GetSafeNormal();
            Face=FRotationMatrix::MakeFromXZ(Side,Toward).ToQuat();
        }
        J.Plane->SetWorldTransform(FTransform(Face,Inside?G.Camera+Front*197.:Pos(At),FVector(Inside?18.:Radius*3.41)));
        J.Flow->SetVectorParameterValue(TEXT("Observer"),FLinearColor(RelativeToEye.X,RelativeToEye.Y,RelativeToEye.Z));
        J.Flow->SetVectorParameterValue(TEXT("ViewAxis"),FLinearColor(Front.X,Front.Y,Front.Z));
        J.Flow->SetVectorParameterValue(TEXT("Stage"),FLinearColor(Seconds,Radius,Exposure()*10150.f));
        J.Flow->SetScalarParameterValue(TEXT("SampleCount"),G.FeedbackRoll?59.f:P.Quality==2?39.f:P.Quality==1?28.f:21.f);
        J.Flow->SetScalarParameterValue(TEXT("Variant"),float(Seed));
        if(!J.Plane->IsVisible())J.Plane->SetVisibility(true);
    };
    // A recognisable section separates as the corresponding band disappears.
    // These rigid visual pieces are sampled from shared scene time, including
    // after a client catches up. No extra edits are made to the damage atlas.
    for(auto& Draw:F.Panels)Draw.Transforms.Reset();
    for(int Id=0;Id<F.Walls.Num();Id++){
        auto& B=F.Walls[Id];
        if(!W.scenic(B.Label))continue;
        const auto& R=W.ruins[B.Label];
        if(!R.step)continue;
        const float t=((Tick-R.start)-R.duration*B.Cue)*STEP;
        const bool Separate=!White.used()||R.start<White.start+Whiteout::IMPACT;
        if(Separate&&B.Batch<0){
            // One broad, rolling volume between thinner jets, alternating
            // between the tower void, rear roof drops and the fallen portico.
            if(Id==0)Flame(shore::From(B.Pivot),t,10.24f,Id+17);
            if(Id==5)Flame(shore::From(B.Pivot),t-.13f,9.32f,Id+17);
            if(Id==12)Flame(shore::From(B.Pivot),t-.22f,12.61f,Id+17);
            if(Id==17)Flame(shore::From(B.Pivot),t-.52f,14.87f,Id+17);
            if(Id==19)Flame(shore::From(B.Pivot),t-.52f,11.11f,Id+17);
            if(Id==21||Id==24)Flame(shore::From(B.Pivot),t-.25f,Id==21?10.7f:8.56f,Id+17);
            if(Id==25||Id==28||Id==30)Flame(shore::From(B.Pivot),t-.21f,Id==28?17.6f:13.8f,Id+17);
        }
        if(t<0||B.Landed)continue;
        if(t>5.f){if(B.Mesh)B.Mesh->SetVisibility(false);B.Landed=true;continue;}
        if(B.Batch>=0&&(Eye-shore::From(B.Pivot)).len2()>sq(520.f))continue;
        const bool Peak=B.Role==1,Dial=B.Role==2,Pediment=B.Role==4,Column=B.Role==5;
        Rng D(84925u+(Pediment?19:Id)*197u);
        const FVector Direction=FRotator(0.,B.Side*90.+D.range(-19,19),0.).Vector();
        const FVector Tilt=FVector::CrossProduct(FVector::UpVector,Direction);
        const float Throw=B.Role==7?D.range(2.f,6.f):B.Role==6?D.range(3.2f,9.4f):Peak?9.37f:Dial?D.range(6.4f,11.4f):Pediment?4.8f:Column?4.34f:D.range(2.85f,7.41f);
        const float Turn=B.Role==7?D.range(-44.f,36.f):B.Role==6?D.range(27.f,81.f):Peak?42.f:Dial?D.range(32,63):Pediment?27.f:Column?43.f:D.range(41,114);
        const float Lift=Peak?5.13f:Dial?4.22f:Pediment?2.9f:Column?1.64f:D.range(-.67f,4.67f);
        const float Drag=Column?1.26f:.54f;
        const float Phase=1.-FMath::Exp(-t*Drag);
        const float Twist=D.range(-22,22)*t;
        const float Rotation=Turn*t*(1.f-.46f*FMath::Exp(-t*2.1f));
        const FQuat Orient=FQuat(FVector::UpVector,Twist*tf::DEG)*FQuat(Tilt,Rotation*tf::DEG);
        FVector At=B.Pivot+Direction*(100.*Throw*Phase/Drag);
        At.Z+=100.*(t*Lift-8.43f*t*t);
        auto Q=shore::From(At);float Floor=W.ground(Q);
        if(!B.Airborne&&Q.y<Floor-.41f){B.Landed=true;continue;}
        if(Q.y<Floor-.82f){
            if(B.Mesh)B.Mesh->SetVisibility(false);
            B.Landed=true;
            if((Q-Eye).flat()<(B.Batch<0?354.f:173.f)){
                Q.y=Floor+.28f;
                Sprite(Q,tf::UP*10.f+tf::X*2.f,1,D.range(12,22),D.range(2.3f,5.1f),1.45f,.91f,3);
                if(Dial||Peak||Column){
                    for(int J=0;J<14;++J)Burst(Q,(D.dir()*.71f+tf::UP*D.range(.42f,1.7f))*D.range(5,19),
                        D.range(.26f,.96f),D.range(.054f,.147f),J%4==0);
                }
            }
        }else{
            float Scale=smooth(-.85f,1.6f,Q.y-Floor);
            FVector Location=At+Orient.RotateVector(B.Origin-B.Pivot)*Scale;
            FTransform Pose(Orient,Location,B.Size*Scale);
            B.Airborne=true;
            if(B.Batch>=0)F.Panels[B.Batch].Transforms.Add(Pose);
            else{
                B.Mesh->SetWorldTransform(Pose);
                if(!B.Mesh->IsVisible())B.Mesh->SetVisibility(true);
            }
        }
    }
    for(auto& Draw:F.Panels)UpdateBatch(Draw.Instances,Draw.Transforms);
    for(auto& Batch:F.X)Batch.Reset();
    TArray<FTransform> Heaps;
    for(int I=1;I<int(W.ruins.size());I++){
        auto& R=W.ruins[I];
        if(!R.step||R.order.empty())continue;
        const auto& B=W.buildings[I];
        float Seconds=(Tick-R.start)*STEP,Duration=R.duration*STEP;
        int Prev=F.Begun[I];F.Begun[I]=R.step;
        const auto Span=FMath::Max(2.f,R.reach);
        const bool Tower=R.height>59.f&&Span<21.f;
        const float Distance=(Eye-B.center).len();
        bool Close=Distance<159.f;
        if(R.gone()&&Prev<Ruin::BANDS){
            // The floor dressing samples the footprint of actual lost cells.
            // Low-profile bed plus the independent gameplay collision debris.
            int N=clamp(int(R.order.size()/98),28,231);
            for(int J=0;J<N;J++){
                Rng D(9967u*I+J*191u);
                int Id=R.order[int(scramble(I*3121+J*713u)%R.order.size())];
                auto At=W.parts[Id].c+D.dir()*D.range(.25f,Tower?6.5f:2.47f);
                At.y=W.ground(At)-D.range(.031f,.102f);
                Heaps.Emplace(FRotator(D.range(-3.f,3.f),D.range(0,359),D.range(-3.f,3.f)),Pos(At),
                    FVector(D.range(3.7f,12.5f),D.range(3.f,9.9f),D.range(1.33f,5.17f)));
            }
        }
        const bool Wave=White.used()&&R.start>=White.start+Whiteout::IMPACT;
        if(Distance>768.f)continue;
        // A few persistent pockets survive the pressure front. They rise at
        // different times, fade faster in rain and never replay on a late join.
        float After=Seconds-Duration;
        const bool Landmark=!Wave&&(I==11||I==10);
        const float End=(Landmark?43.f:33.f+noise(I*67u)*14.f)/(1.f+RainWeight*.56f);
        if(After>=0&&After<End){
            const int Frames=Landmark?25:Close?57:106+int(noise(73*I)*56.f);
            int Pulse=(Tick-R.start-R.duration+int(noise(I*73u)*Frames))/Frames;
            if(Pulse!=F.Embers[I]){
                F.Embers[I]=Pulse;
                U32 Site=scramble(I*847u+57u*(Pulse%(Landmark?6:Close?3:2)));
                Rng D(Site+Pulse*127u);
                V At=W.parts[R.order[int(Site%R.order.size())]].c;
                At.y=W.ground(At)+.62f;
                float Fade=1.f-smooth(End*.58f,End,After);
                float Width=D.range(6.7f,13.4f)*(Landmark?.93f:1.41f);
                if((!Wave||Distance<621)&&Fade>.1f){
                    Sprite(At+tf::UP*D.range(.14f,1.17f),tf::UP*2.46f+tf::X*.97f,2,Width*.74f,D.range(2.45f,4.81f),1.24f,Fade,2);
                    if(Pulse==0||Pulse==1)MarkGround(At.xz()+tf::UP*(At.y-.57f),Width*1.43f,D.next());
                    if(Close&&Pulse%3==0){
                        Glow(Pos(At),Width,Exposure()*341000.f*Fade,.79f);
                        for(int J=0;J<9;J++)Burst(At,(D.dir()*.42f+tf::UP)*D.range(5.f,16.f),D.range(.48f,1.9f),D.range(.027f,.08f),false);
                    }
                }
                Sprite(At+tf::UP*D.range(1.6f,3.2f),tf::UP*D.range(6.6f,19.f)+tf::X*4.3f,1,
                    Width*D.range(1.32f,2.7f),D.range(6.7f,11.57f),D.range(.54f,.98f),.87f*Fade,5);
            }
        }
        if(After>6.f)continue;
        if((!Wave||Close)&&!Landmark&&After<4.f){
            for(int Jet=0;Jet<4;Jet++){
                U32 Source=scramble(936u+Jet*311+71*I);
                int Slot=int((.132f+.186f*Jet)*R.order.size());
                V Focus=W.parts[R.order[Slot]].c;
                Flame(Focus,Seconds-(.112f+.18f*Jet)*Duration,7.85f+noise(Source)*6.26f,I*11+Jet);
            }
        }
        const bool Buried=Wave&&(B.center-White.stage).flat()<75.f&&T<4.4f;
        const int Interval=Close||!Wave?3:10;
        // Secondary jets travel with the broken sections instead of hanging
        // at the first impact. Throttle distant, overlapping clouds.
        if(!Buried&&Prev/Interval!=R.step/Interval&&Prev>=0&&Seconds<Duration+.17f){
            Rng D(731u+I*111u+R.step*341u);
            int Id=R.order[clamp(R.edge[R.step]-1,0,int(R.order.size())-1)];
            auto At=W.parts[Id].c;auto Dir=(At-B.center).xz().unit();
            if(Dir.len2()<.02f)Dir=D.dir();
            float Size=D.range(8.f,14.f)*(Wave?1.37f:1.f);
            bool Hot=Wave?(Close?D.f()<.53f:R.step%3==0):D.f()<(Tower?.64f:.36f);
            if(Hot){
                Sprite(At+Dir*2.f,Dir*6.1f+tf::UP*7.f,0,Size*1.13f,1.38f,1.45f,.98f,1);
                Sprite(At+Dir*1.5f,Dir*4.3f+tf::UP*3.f,2,Size*.82f,2.7f,1.34f,.9f,2,.15f);
                if(Close||!Wave)Glow(Pos(At+Dir*4.7f),Size*2.72f,Exposure()*3550000.f,.61f);
            }
            Sprite(At+Dir*1.6f,Dir*D.range(9,29)+tf::UP*2.4f,1,Size*1.91f,D.range(3.3f,6.6f),1.25f,.81f,3,.09f);
            if(Close||Tower){
                Sprite(At+Dir*1.37f,tf::UP*2.8f+Dir*2.49f,1,Size*1.89f,5.3f,.76f,.71f,4,.31f);
                for(int J=0;J<8;J++)Burst(At,(Dir+D.dir()*.7f+tf::UP*D.range(-.28f,1.7f))*D.range(7.f,29.f),D.range(.56f,1.72f),D.range(.052f,.149f),J%3==0);
            }
            if(R.step>Ruin::BANDS*.52f){
                V Origin=At.xz()+tf::UP*.68f;
                Sprite(Origin,Dir*D.range(21,42)+tf::UP*2.39f,1,Size*3.27f,D.range(3.6f,7.2f),1.12f,.93f,3,.16f);
                if(Close&&Hot)MarkGround(Origin,Size,D.next());
            }
        }
        if(Seconds>Duration+4.17f)continue;
        // Representative fragments inherit the disappearing floor's position.
        // Analytic trajectories keep the view identical when pause is toggled.
        int Count=Tower?155:Landmark?318:Close?231:Distance<330?114:62;
        for(int J=0;J<Count;J++){
            U32 Seed=scramble(U32(I*3737+J*291));
            const int Slot=int(Seed%R.order.size());
            int Band=int(std::upper_bound(R.edge.begin(),R.edge.end(),Slot)-R.edge.begin());
            if(Band>R.step)continue;
            float t=Seconds-(Band-1)*Duration/Ruin::BANDS;
            if(t<0||t>4.17f)continue;
            Rng D(Seed);
            int Type=J%6==0?0:J%4==1?1:J%5==2?2:4;
            auto Initial=W.parts[R.order[Slot]].c;
            auto Out=(Initial-B.center).xz().unit();if(Out.len2()<.01f)Out=D.dir();
            V Drift=(D.dir()*.51f+Out*.93f)*D.range(1.72f,14.22f);
            float Lift=D.range(-3.67f,8.48f);
            float Y=Initial.y+t*Lift-8.64f*t*t;
            V At=Initial+Drift*((1.f-FMath::Exp(-.64f*t))/.64f);
            float Foot=W.ground(At);
            if(Y<Foot-.43f)continue;
            At.y=Y;
            float L=D.range(.51f,Type==4?1.51f:Type==1?6.9f:4.63f)*smooth(-.49f,.32f,Y-Foot);
            auto Rot=FRotator(D.range(-21,16)+t*D.range(-134,117),
                D.range(-46,46)+Out.yaw()/tf::DEG+t*D.range(-72,85),D.range(-12,23)+t*D.range(-124,189));
            F.X[Type].Emplace(Rot,Pos(At),FVector(L,L*D.range(.71f,1.16f),L*D.range(.61f,1.f)));
        }
        if(Tower&&F.Walls.IsEmpty()){
            // One large clock surround peels off each side of the belfry.
            for(int J=0;J<4;++J){
                float t=Seconds-Duration*.31f-.04f*J;if(t<0||t>2.74f)continue;
                V N=forward(J*UE_PI*.5f);V At=B.center+N*(4.91f+t*4.3f);
                At.y=R.height*.697f+3.2f*t-9.72f*t*t;if(At.y<.43f)continue;
                F.X[5].Emplace(FRotator(12*t,J*90.f+t*15.f,-68*t),Pos(At),FVector(4.68));
            }
        }
    }
    for(int I=FlareCount;I<int(UE_ARRAY_COUNT(F.Flames));I++)
        if(auto* Plane=F.Flames[I].Plane;Plane&&Plane->IsVisible())Plane->SetVisibility(false);
    if(!Heaps.IsEmpty())F.Heaps->AddInstances(Heaps,false,true,false);
    for(int I=0;I<6;I++)UpdateBatch(F.Flying[I],F.X[I]);
}
