#include "FieldScene.h"
#include "ProceduralMeshComponent.h"
#include "Materials/MaterialInterface.h"
#include "Engine/World.h"

void shore::Ribbon::Clear(){Points.Reset();UV.Reset();Colour.Reset();}
void shore::Ribbon::Quad(FVector A,FVector B,FVector SideA,FVector SideB,FColor Start,FColor End,float U0,float U1){
    if(Points.Num()>=6144)return;
    Points.Add(A-SideA);Points.Add(A+SideA);Points.Add(B+SideB);Points.Add(B-SideB);
    UV.Emplace(U0,-1.);UV.Emplace(U0,1.);UV.Emplace(U1,1.);UV.Emplace(U1,-1.);
    Colour.Add(Start);Colour.Add(Start);Colour.Add(End);Colour.Add(End);
}
void shore::Ribbon::Submit(float Intensity){
    if(!Mesh||!Surface)return;
    if(Points.IsEmpty()){if(Mesh->IsVisible())Mesh->SetVisibility(false);return;}
    Surface->SetScalarParameterValue(TEXT("Intensity"),Intensity);
    int N=Points.Num()/4;
    bool Grow=N>Quads;
    if(Grow)Quads=FMath::Min(1536,int(FMath::RoundUpToPowerOfTwo(uint32(FMath::Max(64,N)))));
    // Fixed topology while the scene is active. Unused triangles collapse
    // to a point and the same two vertex buffers are updated in place.
    FVector Anchor=Points[0];
    while(Points.Num()<Quads*4){Points.Add(Anchor);UV.Emplace(0.,0.);Colour.Add(FColor(0,0,0,0));}
    if(Grow){
        TArray<int32> Indices;Indices.Reserve(Quads*6);
        for(int K=0;K<Quads*4;K+=4)Indices.Append({K,K+1,K+2,K,K+2,K+3});
        Mesh->CreateMeshSection(0,Points,Indices,{},UV,Colour,{},false);
        Mesh->SetMaterial(0,Surface);
    }else Mesh->UpdateMeshSection(0,Points,{},UV,Colour,{});
    if(!Mesh->IsVisible())Mesh->SetVisibility(true);
}
void FFieldScene::InitTrails(){
    for(auto* Layer:{&LightLines,&WakeLines}){
        auto* M=Asset<UMaterialInterface>(TEXT(""),Layer==&LightLines?TEXT("M_Tracer"):TEXT("M_Wake"));
        if(!M)continue;
        Layer->Surface=Keep(UMaterialInstanceDynamic::Create(M,&P));
        auto* C=Layer->Mesh=Make<UProceduralMeshComponent>();
        C->SetCollisionEnabled(ECollisionEnabled::NoCollision);C->SetGenerateOverlapEvents(false);
        C->SetAffectDistanceFieldLighting(false);C->SetCastShadow(false);C->SetVisibility(false);
        C->SetTranslucentSortPriority(Layer==&LightLines?2:0);
    }
    Tracks.Reserve(160);HotDebris.Reserve(230);
}
void FFieldScene::ResetTrails(){
    for(auto* Layer:{&LightLines,&WakeLines}){
        Layer->Clear();if(Layer->Mesh)Layer->Mesh->SetVisibility(false);
    }
    Tracks.Reset();HotDebris.Reset();SeenShots=SeenShells=0;G.IncomingAt=-10;
}
void FFieldScene::Trace(const tf::Effect& E,float Dist){
    using namespace shore;
    bool Local=E.a==S.localId,Heavy=E.b==20||E.b==21;
    if(E.a<0||E.a>=tf::PLAYERS||(!Local&&!Heavy&&Dist>155.f))return;
    if(!Local&&!Heavy&&!G.Remote&&Dist>56.f&&(E.seed&1))return;
    tf::V Step=E.v-E.p;
    if(Step.len2()<.000001f)return;
    Track* T=Tracks.FindByPredicate([&](const Track& X){return X.Seed==E.seed&&X.Who==E.a&&X.Gun==E.b;});
    if(!T){
        if(Tracks.Num()>=200){
            int Victim=Tracks.IndexOfByPredicate([](const auto& Old){return !Old.Heavy&&!Old.Local;});
            if(Victim<0||(!Heavy&&!Local))return;
            Tracks.RemoveAtSwap(Victim,1,EAllowShrinking::No);
        }
        T=&Tracks.AddDefaulted_GetRef();
        T->Who=E.a;T->Gun=E.b;T->Seed=E.seed;T->Local=Local;T->Heavy=Heavy;
        tf::V Origin=E.p;
        if(E.strength<=Step.len()+.12f&&E.b!=21&&E.b!=tf::VEHICLE_MG){
            // The eye defines hit testing. Join the visible muzzle only to the
            // first real sample; never extrapolate past the final impact.
            FVector Barrel=Local?Nozzle:Soldiers[E.a].Muzzle;
            if(!Barrel.IsNearlyZero()&&(From(Barrel)-E.p).len2()<tf::sq(2.9f)&&
               tf::dot(E.v-From(Barrel),Step)>0)Origin=From(Barrel);
        }
        T->Nodes.Add({Origin,Time,tf::max(0.f,E.strength-Step.len())});
        if(Heavy)++SeenShells;else ++SeenShots;
    }
    auto& Trail=T->Nodes;
    if(E.strength<=Trail.Last().Travel-.04f)return; // late UDP sample
    if((Trail.Last().P-E.p).len2()>tf::sq(10.f)){
        Trail.Reset();Trail.Add({E.p,Time,E.strength-Step.len()});
    }
    if(Trail.Num()>=(Heavy?31:8))Trail.RemoveAt(0,1,EAllowShrinking::No);
    Trail.Add({E.v,Time,E.strength});T->Seen=Time;
    if(!Heavy||Local||S.players[E.a].team==G.Me().team||G.Me().vehicle<0||Dist>125.f)return;
    const auto& V=S.vehicles[G.Me().vehicle];
    tf::V Rel=V.center()-E.v,Dir0=Step.unit();
    float Range=tf::dot(Dir0,Rel);
    if(Range<1.1f||Range>117.f||(Rel-Dir0*Range).len2()>tf::sq(10.5f))return;
    if(!S.world.visible(E.v,V.center(),false))return;
    T->Threat=true;
    if(G.Clock-G.IncomingAt>.056f||Range<G.IncomingRange){
        G.IncomingAt=G.Clock;G.IncomingRange=Range;G.IncomingYaw=(-Dir0).yaw();
    }
}
void FFieldScene::Burst(tf::V Point,tf::V Speed,float Life,float Width,int Type){
    if(HotDebris.Num()<260)HotDebris.Add({Point,Speed,0,Life,Width,Type});
}
void FFieldScene::RenderTrails(float DT){
    using namespace shore;
    LightLines.Clear();WakeLines.Clear();
    const FVector Eye=G.Camera,Forward=G.Facing.Vector(),Right=G.Facing.Quaternion().GetRightVector();
    const FVector Up=G.Facing.Quaternion().GetUpVector();
    const float Lens=FMath::Max(.19f,float(FMath::Tan(FMath::DegreesToRadians(P.Zoom*.5f))));
    auto Byte=[](float A){return uint8(tf::sat(A)*255.f+.49f);};
    auto Width=[&](FVector At,float Base,float Screen){
        float View=FMath::Max(0.f,float((At-Eye)|Forward));
        return FMath::Max(Base,View*.00125f*Lens*Screen);
    };
    auto Head=[&](FVector At,float Size,FColor Color){
        if(((At-Eye)|Forward)<45.)return;
        LightLines.Quad(At-Right*Size,At+Right*Size,Up*Size,Up*Size,Color,Color,-3.f,-1.f);
    };
    auto Stroke=[&](Ribbon& Layer,FVector A,FVector B,float WA,float WB,FColor CA,FColor CB,float U0,float U1){
        double L=(A-Eye)|Forward,R=(B-Eye)|Forward;
        if(L<32.&&R<32.)return;
        if(L<32.)A=FMath::Lerp(A,B,(32.-L)/(R-L));
        if(R<32.)B=FMath::Lerp(B,A,(32.-R)/(L-R));
        FVector Axis=FVector::CrossProduct(B-A,(A+B)*.5-Eye).GetSafeNormal();
        if(Axis.IsNearlyZero())return;
        Layer.Quad(A,B,Axis*WA,Axis*WB,CA,CB,U0,U1);
    };
    for(int I=Tracks.Num()-1;I>=0;--I){
        auto& T=Tracks[I];float Age=Time-T.Seen;
        auto& Trail=T.Nodes;
        const bool Shell=T.Heavy;
        const float Life=Shell?.61f:T.Local?.098f:.078f;
        if(Age>Life&&Age>DT+.0001f){Tracks.RemoveAtSwap(I,1,EAllowShrinking::No);continue;}
        if(Trail.Num()<2)continue;
        FVector B=Pos(Trail.Last().P);
        float Fade=1-tf::smooth(.022f,Shell?.105f:Life,tf::max(0.f,Age-DT));
        if(Fade>.01f){
            int Last=Trail.Num()-1;
            int First=FMath::Max(0,Last-(Shell?8:T.Local?4:2));
            if(T.Local&&!Shell&&Trail[0].Travel<.18f&&Time-Trail[0].At<.105f)First=0;
            FVector A=Pos(Trail[First].P);
            if(T.Local&&!Shell&&First==0&&Trail[0].Travel<.18f){
                // Keep a brief, tapering tail anchored to the barrel. The
                // centre-line alone projects into one pixel when firing ahead.
                float Drift=tf::smooth(.024f,.104f,Time-Trail[0].At);
                A=FMath::Lerp(A,Pos(Trail[1].P),double(Drift*.38f));
            }
            const FColor Fire=Shell?(T.Threat?FColor(255,52,5):FColor(255,126,22)):
                (S.players[T.Who].team==G.Me().team?FColor(255,166,61):FColor(255,110,32));
            FColor Tail=Fire,Tip=Fire;
            Tail.A=Byte(Fade*(Shell?.15f:T.Local?.29f:.056f));
            Tip.A=Byte(Fade*(Shell?.90f:T.Local?.75f:.46f));
            const float Screen=Shell?6.4f:T.Local?3.85f:2.8f;
            float Radius=Width(B,Shell?10.8f:T.Local?1.25f:1.8f,Screen);
            Stroke(LightLines,A,B,Width(A,Shell?3.7f:.45f,Screen*.36f),Radius,Tail,Tip,0,1);
            if(Shell){
                FColor Core(255,212,115,Byte(Fade));
                Head(B,Radius*(T.Threat?2.75f:1.76f),Tip);
                Head(B,Radius*.97f,Core);
            }else if(T.Local||T.Gun==tf::VEHICLE_MG)Head(B,Radius*1.17f,Tip);
        }
        if(!Shell)continue;
        // The older samples broaden and drift upward. Their positions follow
        // the authoritative parabola independently of render and network rate.
        FVector A=FVector::ZeroVector;float WA=0,UA=0;FColor CA(0,0,0,0);
        for(int J=0;J<Trail.Num();J++){
            auto& Node=Trail[J];
            float D=tf::sat((Time-Node.At)/Life);
            float Phase=Node.Travel*.51f+float(T.Seed%53);
            FVector P1=Pos(Node.P)+FVector(24.*D*D,9.*D*FMath::Sin(Phase),D*(21.+7.*FMath::Cos(Phase)));
            float WB=Width(P1,13.5f+52.f*D,5.f+4.5f*D);
            float Strength=(1.f-tf::smooth(.18f,1.f,D))*tf::smooth(0,2.3f,Node.Travel);
            FColor CB(255,224,183,Byte(Strength*(T.Local?.83f:.90f)));
            if(J>0&&CA.A+CB.A>2)Stroke(WakeLines,A,P1,WA,WB,CA,CB,UA,Phase);
            A=P1;CA=CB;WA=WB;UA=Phase;
        }
    }
    for(int I=HotDebris.Num()-1;I>=0;--I){
        auto& Ember=HotDebris[I];Ember.Age+=DT;
        float T=Ember.Age/Ember.Life;
        if(T>=1.f){HotDebris.RemoveAtSwap(I,1,EAllowShrinking::No);continue;}
        Ember.V*=1/(1.f+DT*(Ember.Style==0?.96f:1.65f));Ember.V.y-=DT*14.f;
        Ember.P+=Ember.V*DT;
        float Ground=S.world.ground(Ember.P)+.04f;
        if(Ember.P.y<Ground){
            Ember.P.y=Ground;Ember.V.y=FMath::Abs(Ember.V.y)*.38f;Ember.V*=.67f;
        }
        FVector A=Pos(Ember.P-Ember.V*(.042f*(1.f-T)+.013f)),B=Pos(Ember.P);
        float Size=Width(B,Ember.Size*100.f*(1.f-.65f*T),1.38f);
        float Alpha=(1.f-T)*(.67f+.31f*FMath::Cos(Ember.Age*31.f));
        FColor End(255,uint8(170.-135.*T),uint8(46.-42.*T),Byte(Alpha));
        Stroke(LightLines,A,B,Size*.29f,Size,FColor(255,32,2,0),End,0,1);
        Head(B,Size*1.43f,End);
    }
    LightLines.Submit(126000.f*Exposure());
    WakeLines.Submit(8150.f*Exposure());
}
