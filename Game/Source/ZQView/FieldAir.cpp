#include "FieldScene.h"

void shore::AirPass::Hide(){
    if(Hull)Hull->SetVisibility(false);
    for(auto* M:Door)if(M)M->SetVisibility(false);
    for(auto* M:Payload)if(M)M->SetVisibility(false);
    Start=-1;Cursor=0;
}
void FFieldScene::ResetAir(){
    for(auto& Pass:Flights)Pass.Hide();
    for(auto& T:Satchels){
        if(T.Shape)T.Shape->SetVisibility(false);
        T.At=-2;T.ID=0;
    }
}
void FFieldScene::Thrown(const tf::Effect& E){
    if(E.a<0||E.a>=tf::PLAYERS)return;
    auto& T=Satchels[E.a];
    bool New=T.ID!=E.seed||Time-T.At>.24f;
    if(!New&&E.strength<T.Travel)return;
    if(New){T.Display=E.p;T.ID=E.seed;}
    T.At=Time;T.Latest=E.v;T.Travel=E.strength;
    T.Velocity=(E.v-E.p)/tf::STEP;
}
void FFieldScene::AirSupport(float DT){
    using namespace shore;
    for(int I=0;I<tf::PLAYERS;++I){
        auto& T=Satchels[I];
        if(Time-T.At>.131f||S.players[I].remoteReady||!S.players[I].alive()){
            if(T.Shape&&T.Shape->IsVisible())T.Shape->SetVisibility(false);
            continue;
        }
        // Follow the authoritative toss between samples. The placed model
        // takes over in the same frame that the device becomes armed.
        auto Aim=T.Latest+T.Velocity*tf::min(Time-T.At,.034f);
        T.Display+=(Aim-T.Display)*(1.f-FMath::Exp(-DT*50.f));
        if(T.Travel<.36f&&I==S.localId)continue;
        SetMesh(T.Shape,TEXT("W_Satchel"));
        auto Angle=Dir(T.Velocity).Rotation();
        Angle.Pitch+=T.Travel*19.f;Angle.Roll=T.Travel*12.f;
        T.Shape->SetWorldTransform(FTransform(Angle,Pos(T.Display)));
    }
    for(int Side=0;Side<2;++Side){
        auto& Body=Flights[Side];
        const auto& Pass=S.flights[Side];
        if(!Pass.active()){
            if(Body.Start>=0)Body.Hide();
            continue;
        }
        // Warm up masked material instances while the plane approaches.
        // The first impact must never have to load a whole facade on demand.
        if(Body.Start!=Pass.start){
            FVector Span=shore::Dir(tf::forward(Pass.yaw)).GetAbs()*Pass.laneLength()*50.;
            const FVector At=Pos(Pass.center.xz()+tf::UP*42.f);
            const FVector Half=Span+FVector(1320.,1320.,4400.);
            const FBox Bounds(At-Half,At+Half);
            for(auto& Row:Campus)if(!Row.Applied&&Row.Component&&Row.Bounds.Intersect(Bounds))
                ApplyMask(Row,false);
        }
        float Elapsed=float(S.tick-Pass.start);
        if(Body.Start!=Pass.start||FMath::Abs(Body.Cursor-Elapsed)>10.f){
            Body.Start=Pass.start;Body.Cursor=Elapsed;
        }else{
            // LAN snapshots arrive more slowly than frames. Do not predict
            // impact or release: both visibility bits belong to the host.
            float Lead=G.Remote?3.4f:1.f;
            Body.Cursor=FMath::Clamp(Body.Cursor+DT/tf::STEP,Elapsed-1.f,Elapsed+Lead);
            Body.Cursor=FMath::Lerp(Body.Cursor,Elapsed+Lead*.33f,tf::sat(DT*5.3f));
        }
        float FrameTime=Body.Cursor;
        FRotator Heading=Rot(Pass.yaw);
        float Depart=tf::smooth(535.f,817.f,FrameTime);
        Heading.Roll=(Side?1.f:-1.f)*Depart*6.5f;
        Heading.Pitch=Depart*4.f;
        FTransform Hull(Heading,Pos(Pass.ship(FrameTime)));
        SetMesh(Body.Hull,TEXT("V_Vesper"));
        Body.Hull->SetWorldTransform(Hull);
        // Lift the darkest underside against a bright sky without
        // drawing a screen-space outline, or lighting it up at night.
        if(Body.Light!=Exposure()){
            Body.Light=Exposure();
            for(int I=0;I<Body.Hull->GetNumMaterials();++I){
                auto* Mat=Cast<UMaterialInstanceDynamic>(Body.Hull->GetMaterial(I));
                if(!Mat)Mat=Body.Hull->CreateDynamicMaterialInstance(I);
                if(Mat)Mat->SetScalarParameterValue(TEXT("Luminance"),Body.Light*890.f);
            }
        }
        for(int I=0;I<2;I++){
            auto*& C=Body.Door[I];
            SetMesh(C,TEXT("V_VesperDoor"));
            double D=I?1.:-1.;
            FRotator Tilt(0.,0.,-D*103.*Pass.doors(FrameTime));
            C->SetWorldTransform(FTransform(Tilt,FVector(-34,D*360.,-142),FVector(1,D,1))*Hull);
        }
        for(int N=0;N<tf::Sortie::COUNT;N++){
            auto*& M=Body.Payload[N];
            if(!Pass.falling(N)){if(M&&M->IsVisible())M->SetVisibility(false);continue;}
            const float Now=tf::max(FrameTime,float(Pass.dropAt(N)));
            const auto At=Pass.bomb(N,Now);
            auto Direction=Dir(Pass.bomb(N,Now+1.f)-At).Rotation();
            Direction.Roll=7.f*N+(Now-Pass.dropAt(N))*.62f;
            SetMesh(M,TEXT("V_Payload"));
            M->SetWorldTransform(FTransform(Direction,Pos(At)));
        }
    }
}
