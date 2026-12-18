#include "FieldScene.h"
#include "CampusLights.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Misc/FileHelper.h"

void FFieldScene::InitFixtures(){
    // Index the saved actors without changing their visibility, instance order
    // or transforms. The visible copy of a fallen part is a transient component.
    Fixtures.SetNum(S.world.fixedCount-S.world.cellCount);
    TMultiMap<FString,UStaticMeshComponent*> Sources;
    for(TActorIterator<AActor> It(P.GetWorld());It;++It){
        auto* C=Cast<UStaticMeshComponent>(It->GetRootComponent());
        if(!C||!C->GetStaticMesh()||It->ActorHasTag(TEXT("ZQWelcome")))continue;
        Sources.Add(C->GetStaticMesh()->GetName().RightChop(3),C);
    }
    TArray<FString> Lines,Row;
    FFileHelper::LoadFileToStringArray(Lines,*shore::Data(TEXT("fixtures.list")));
    for(const auto& Line:Lines){
        Row.Reset();Line.ParseIntoArrayWS(Row);
        if(Row.Num()!=6)continue;
        int32 Id=FCString::Atoi(*Row[1]),Slot=FCString::Atoi(*Row[2]);
        if(!Fixtures.IsValidIndex(Slot))continue;
        FVector At(FCString::Atod(*Row[3]),FCString::Atod(*Row[4]),FCString::Atod(*Row[5]));
        bool Found=false;
        for(auto It=Sources.CreateConstKeyIterator(Row[0]);It;++It){
            auto* C=It.Value();
            auto* Batch=Cast<UInstancedStaticMeshComponent>(C);
            FTransform Pose=C->GetComponentTransform();
            if(Batch&&!Batch->GetInstanceTransform(Id,Pose,true))continue;
            if(FVector::DistSquared(Pose.GetLocation(),At)>1.)continue;
            Fixtures[Slot].Members.Add(shore::FixtureMember{C,Batch?Id:-1,Pose});
            if(S.world.parts[S.world.cellCount+Slot].kind==tf::Kind::Tree&&
               Fixtures[Slot].Members.Num()>1&&Row[0]!=TEXT("Avenue_Stakes")){
                FBox Bounds=C->GetStaticMesh()->GetBoundingBox().TransformBy(Pose);
                FVector H=Bounds.GetExtent()*.01;
                // Only the chase camera needs a crown. Infantry and vehicles
                // continue to collide with just the trunk.
                Fixtures[Slot].Crown={shore::From(Bounds.GetCenter()),
                    {float(H.X*.82+.29),float(H.Z*.95+.23),float(H.Y*.82+.29)}};
            }
            ++FixtureMembers;Found=true;break;
        }
        if(!Found)Missing.Add(TEXT("fixture ")+Row[0]);
    }
    int Unbound=0;
    for(auto& F:Fixtures)if(F.Members.IsEmpty())++Unbound;
    if(Unbound||FixtureMembers!=Lines.Num())Missing.Add(TEXT("fixtures.list"));
    UE_LOG(LogTemp,Display,TEXT("Fixture links %d/%d, objects %d, unbound %d"),
        FixtureMembers,Lines.Num(),Fixtures.Num(),Unbound);
}
float FFieldScene::CameraClearance(tf::V Anchor,tf::V Unit,float Limit)const{
    const auto& W=S.world;
    tf::V Half=Unit*(Limit*.5f);
    W.nearBox({Anchor+Half,tf::vabs(Half)+tf::V{6,10,6}},[&](int Id){
        if(!W.fixture(Id))return;
        const auto& Part=W.parts[Id];
        if(Part.kind!=tf::Kind::Tree||!Part.live()||!Fixtures.IsValidIndex(Id-W.cellCount))return;
        const auto& Crown=Fixtures[Id-W.cellCount].Crown;
        if(Crown.h.y<=0)return;
        // Transform to a unit sphere, so clipping also works along the
        // oblique edges of the real canopy and on sloping camera arms.
        tf::V Scale=tf::inverse(Crown.h),D=Unit*Scale,O=(Anchor-Crown.c)*Scale;
        const float A=D.len2(),B=tf::dot(O,D),C=O.len2()-1.f;
        const float Disc=B*B-A*C;
        if(Disc<=0||B>0)return;
        Limit=FMath::Min(Limit,FMath::Max(0.f,(-B-FMath::Sqrt(Disc))/A));
    });
    return Limit;
}
void FFieldScene::SetFixture(int32 Slot,bool Gone){
    if(!Fixtures.IsValidIndex(Slot))return;
    auto& Entry=Fixtures[Slot];
    if(Entry.Gone==Gone)return;
    Entry.Gone=Gone;
    const auto& Q=S.world.parts[S.world.cellCount+Slot];
    const bool AnimateNow=Gone&&Time-Entry.At<.32f&&Time>=Entry.At;
    if(Gone)Removed.Add(Slot);
    FVector Pivot=shore::Pos({Q.c.x,Q.lo().y,Q.c.z});
    FVector Direction=shore::Dir(Entry.Impulse).GetSafeNormal2D();
    if(Direction.IsNearlyZero())Direction=FVector::ForwardVector;
    for(const auto& M:Entry.Members){
        auto* C=M.Mesh;
        if(!IsValid(C))continue;
        if(auto* Batch=Cast<UInstancedStaticMeshComponent>(C)){
            FTransform Pose=M.Source;
            if(Gone)Pose.SetScale3D(FVector::ZeroVector);
            Batch->UpdateInstanceTransform(M.Index,Pose,true,true,true);
        }else C->SetHiddenInGame(Gone);
        if(CampusNight&&(Q.kind==tf::Kind::Lamp||Q.kind==tf::Kind::Tree))
            CampusNight->SetFixture(C,M.Index,!Gone);
        if(!AnimateNow)continue;
        int I=Dropped.IndexOfByPredicate([](auto& T){return T.Duration<=0;});
        if(I<0){
            if(Dropped.Num()>=64)continue;
            I=Dropped.AddDefaulted();
        }
        auto& Fall=Dropped[I];
        if(!Fall.Piece)Fall.Piece=NewMesh(false,true);
        auto* Copy=Fall.Piece;
        Copy->EmptyOverrideMaterials();Copy->SetStaticMesh(C->GetStaticMesh());
        for(int J=0;J<C->GetNumMaterials();J++)Copy->SetMaterial(J,C->GetMaterial(J));
        Fall.Original=M.Source;Fall.Pivot=Pivot;Fall.Age=0;
        Fall.Axis=FVector::CrossProduct(FVector::UpVector,Direction);
        Fall.Motion=Direction*(40+tf::sat(Entry.Impulse.len()/2)*85.);
        Fall.Type=Q.style;
        Fall.Canopy=Q.kind==tf::Kind::Tree;
        Fall.Duration=Q.kind==tf::Kind::Tree?FMath::Lerp(1.09f,.51f,tf::sat(Entry.Impulse.len()/1.36f)):Q.kind==tf::Kind::Shrub?.35f:Q.kind==tf::Kind::Lamp?.91f:.54f;
        Fall.Reach=Q.kind==tf::Kind::Tree?680.f:Q.kind==tf::Kind::Shrub?185.f:275.f;
        Copy->SetWorldTransform(M.Source);Copy->SetVisibility(true);
    }
    Entry.At=-10;
}
void FFieldScene::MoveFixtures(float DT){
    for(auto& Fall:Dropped)if(Fall.Duration>0){
        Fall.Age+=DT;
        const bool Plant=Fall.Type==1,Tall=Fall.Type==0||Fall.Type==5;
        float T=tf::sat(Fall.Age/Fall.Duration);
        float Tail=tf::sat((Fall.Age-Fall.Duration-(Tall?1.1f:Plant?.04f:.46f))/(Tall?1.1f:.54f));
        if(Tail>=1.f){Fall.Piece->SetVisibility(false);Fall.Duration=0;continue;}
        // Pivot the entire crown and trunk together. A short rebound on contact
        // gives the silhouette weight before the temporary debris settles away.
        double Swing=Tall?T*(.42+.58*T):1.-(1.-T)*(1.-T);
        if(Fall.Canopy)Swing=T*(1.14-.14*T);
        double Tilt=(Tall?1.46:Plant?.71:1.34)*Swing;
        float Rest=Fall.Age-Fall.Duration;
        if(Rest>0)Tilt-=.127*FMath::Abs(FMath::Sin(Rest*9.8))*FMath::Exp(-Rest*4.65);
        FQuat Rot(Fall.Axis,Tilt);
        auto Pose=Fall.Original;
        Pose.SetRotation((Rot*Pose.GetRotation()).GetNormalized());
        FVector Loc=Fall.Pivot+Rot.RotateVector(Pose.GetLocation()-Fall.Pivot);
        Loc+=Fall.Motion*(T*(Tall?.08:Plant?.18:1.));
        if(!Tall&&!Plant)Loc.Z+=FMath::Sin(UE_PI*T)*26.;
        if(Plant){
            FVector Scale=Pose.GetScale3D();
            Scale.Z*=1.-.83*T;
            Pose.SetScale3D(Scale);
        }
        Loc.Z-=Fall.Reach*shore::Ease(Tail);
        Pose.SetLocation(Loc);
        Fall.Piece->SetWorldTransform(Pose);
        if(Fall.Canopy){
            bool Hide=false;
            if(G.Me().vehicle>=0){
                // Test the near plane in the falling part's own axes. An
                // enclosing world box grows as the crown turns sideways.
                // Only hide a temporary copy while it intersects the camera.
                const FBox B=Fall.Piece->GetStaticMesh()->GetBoundingBox();
                const FVector P0=Pose.InverseTransformPosition(G.Camera+G.Facing.Vector()*32.);
                const FVector Margin=FVector(Fall.Piece->IsVisible()?22.:48.)/
                    Pose.GetScale3D().GetAbs().ComponentMax(FVector(.001));
                Hide=B.ExpandBy(Margin).IsInsideOrOn(P0);
            }
            if(Fall.Piece->IsVisible()==Hide)Fall.Piece->SetVisibility(!Hide);
        }
    }
}
void FFieldScene::ResetFixtures(){
    for(auto& Part:Dropped)if(Part.Duration>0){Part.Piece->SetVisibility(false);Part.Duration=0;}
    for(int Id:Removed)SetFixture(Id,false);
    Removed.Reset();
    for(auto& F:Fixtures)F.At=-10;
}
