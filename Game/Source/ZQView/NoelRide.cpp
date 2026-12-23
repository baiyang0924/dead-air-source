#include "NoelCampus.h"
#include "Promenade.h"
#include "Places.h"
#include "Camera/CameraComponent.h"
#include "Engine/StaticMeshActor.h"
#include "GameFramework/PlayerController.h"
#include "UnrealClient.h"

namespace {
    // A closed centripetal route over the arch, lawn, east face of the tower,
    // lake, residence courtyards and the library. All knots are in site metres.
    const FVector Path[]={
        {-3.,-39.,19.7},{-3.,10.,17.9},{-6.,60.,16.5},{-10.,107.,21.2},
        {-13.,151.,33.5},{-11.,196.,46.7},{9.,243.,55.},{58.,278.,54.},
        {109.,303.,47.},{156.,329.,39.},{197.,356.,40.},{238.,384.,52.},
        {291.,395.,58.},{343.,380.,62.},{367.,337.,61.},{358.,286.,58.},
        {325.,245.,59.},{279.,213.,58.},{230.,184.,57.},{179.,157.,52.},
        {133.,126.,47.},{97.,79.,42.},{73.,29.,35.},{64.,-23.,31.7},
        {42.,-65.,29.},{11.,-73.,25.1}
    };
    constexpr int Knots=UE_ARRAY_COUNT(Path);
    constexpr double Interval=2.64;
    FVector Track(double T){
        const double Q=FMath::Fmod(T,Knots*Interval)/Interval;
        const int I=FMath::FloorToInt(Q);
        auto A=[&](int K)->const FVector&{return Path[(I+K+Knots)%Knots];};
        // Neighbouring legs share both position and tangent, including the seam.
        auto Tangent=[&](int K){
            const FVector In=A(K)-A(K-1),Out=A(K+1)-A(K);
            const double L=sqrt(In.Size()),R=sqrt(Out.Size());
            return (In*(R/L)+Out*(L/R))*.5;
        };
        return FMath::CubicInterp(A(0),Tangent(0),A(1),Tangent(1),Q-I);
    }
}

void FNoelCampus::RidePose(bool Cut){
    const double T=RideTime;
    const FVector At=Track(T);
    const FVector Tangent=Track(T+.263)-Track(T-.263);
    const FVector Prev=(At-Track(T-1.14)).GetSafeNormal2D();
    const FVector Next=(Track(T+1.14)-At).GetSafeNormal2D();
    const double Turn=Prev.X*Next.Y-Prev.Y*Next.X;
    const FRotator Heading=Tangent.Rotation();
    const double Scale=1.44;
    const double Bank=FMath::Clamp(-Turn*23.,-12.,12.);
    const double Pitch=Heading.Pitch*.717;
    const FVector Centre=At+FVector(0.,0.,.186*sin(1.77*T));
    Flight(T,Centre,Heading.Yaw,Pitch,Bank,Scale);
    // Use the same transform as the sleigh. Seat 2 looks over the reins.
    const FTransform Body(FRotator(Pitch,-Heading.Yaw,Bank),APromenadePawn::Site(Centre.X,Centre.Y,Centre.Z),FVector(Scale));
    auto Seat=[&](FVector Pos){
        return APromenadePawn::Local(Body.TransformPosition(APromenadePawn::Site(Pos.X,Pos.Y,Pos.Z)));
    };
    FVector Eye,Look;
    float Fov;
    switch(RideView){
        default:
            Eye=Seat({-7.38,-2.83+.71*sin(.271*T),6.17+.535*cos(.29*T)});
            Look=Seat({3.46,.02,2.61});
            Fov=78.f;break;
        case 1:
            Eye=Seat({6.821+2.47*sin(.282*T),-10.34,3.361+1.316*sin(.351*T)});
            Look=Seat({3.23,0,1.643});
            Fov=67.f;break;
        case 2:
            Eye=Seat({1.176,0.,2.604});
            Look=Seat({13.86,0.,1.329});
            Fov=87.f;break;
        case 3:
            Eye=Seat({12.215,-4.02-.534*cos(.318*T),3.106});
            Look=Seat({5.832,0.,1.96});
            Fov=60.f;break;
    }
    P.FrameCamera(Eye,Look,ViewAngle(Fov),Cut);
    if(P.AllowSway)P.Lens->SetRelativeRotation(FRotator(0.,0.,Bank*(RideView==2?.41:.16)));
    if(auto* Dome=P.Dome.Get())Dome->SetActorLocation(P.GetActorLocation());
}

void FNoelCampus::Dismount(){
    if(!Riding)return;
    Riding=false;RidePaused=false;
    const FVector From=BeforeRide.GetLocation();
    P.GoTo(From,From+BeforeRide.GetRotation().GetForwardVector()*10000.,PreviousFov,WasFlying);
    P.Hide=WasHidden;P.KeepWeather=KeptSky;
    if(P.Light!=PreviousSky)P.Environment(PreviousSky);
    P.HintUntil=P.Age+3.f;
    P.NoticeUntil=0;
    Tick();
}

bool FNoelCampus::RideInput(APlayerController& PC,float DT){
    auto Press=[&](const FKey& K){return PC.WasInputKeyJustPressed(K);};
    if(!Riding){
        if(!Press(EKeys::J)||P.Tide||!On||Missing)return false;
        if(P.Guiding)P.EndGuide();
        BeforeRide=P.GetActorTransform();PreviousFov=P.TargetZoom;
        WasFlying=P.Aerial;PreviousSky=P.Light;KeptSky=P.KeepWeather;WasHidden=P.Hide;
        Riding=true;RidePaused=false;RideView=0;RideTime=0.;
        P.KeepWeather=true;P.NoticeUntil=0;P.HintUntil=P.Age+7.5f;
        if(P.Light!=ZQ::Moonlight)P.Environment(ZQ::Moonlight);
        RidePose(true);return true;
    }
    if(Press(EKeys::Escape)||Press(EKeys::J)){Dismount();return true;}
    if(Press(EKeys::F5)||Press(EKeys::F6)||Press(EKeys::F9)||Press(EKeys::F1)||Press(EKeys::F2)||
        Press(EKeys::Home)||Press(EKeys::G)||Press(EKeys::M)||Press(EKeys::V)||Press(EKeys::T)||Press(EKeys::Tab)){
        Dismount();return false;
    }
    if(Press(EKeys::H)){P.Hide=!P.Hide;P.HintUntil=P.Age+5.f;}
    if(Press(EKeys::P)&&!FScreenshotRequest::IsScreenshotRequested())P.Photo();
    const bool Cut=Press(EKeys::Left)||Press(EKeys::Right);
    if(Cut){RideView=(RideView+(Press(EKeys::Left)?3:1))%4;P.HintUntil=P.Age+4.5f;}
    if(Press(EKeys::SpaceBar)){RidePaused=!RidePaused;P.HintUntil=P.Age+5.f;}
    if(!RidePaused)RideTime+=FMath::Min(DT,.1f);
    RidePose(Cut);
    return true;
}
