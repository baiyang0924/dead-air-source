#include "FieldScene.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/PlayerController.h"

void FFieldScene::Weapon(float DT){
    using namespace shore;
    auto& Q=G.Me();
    if(Q.alive()&&Q.vehicle>=0&&!G.Chase&&S.phase==tf::Phase::Playing){
        const auto& V=S.vehicles[Q.vehicle];
        const bool Cabin=V.rotor()&&Q.seat==0;
        SetMesh(Cockpit,Cabin?TEXT("V_Interior_Cabin"):TEXT("V_Interior_Optic"),true);
        int32 W=0,H=0;
        if(auto* PC=Cast<APlayerController>(P.GetController()))PC->GetViewportSize(W,H);
        const double Squash=H>0&&W>0?(16.*H)/(9.*W):1.;
        const float Motion=Cabin&&P.AllowSway?tf::sat(V.vel.len()*.091f+.15f):0.f;
        FTransform Instrument=FTransform(FRotator(0,0,Motion*.063*FMath::Sin(59.*Time)),
            FVector(0,Motion*.036*FMath::Sin(84.*Time),Motion*.05*FMath::Sin(57.*Time)),FVector(1,1,Squash));
        Cockpit->SetWorldTransform(Instrument*FTransform(G.Facing,G.Camera));
    }else if(Cockpit&&Cockpit->IsVisible())Cockpit->SetVisibility(false);
    if(G.FilmEye||!Q.alive()||Q.vehicle>=0||S.phase==tf::Phase::Results){
        if(HandKey>=0)for(auto* C:Hands)if(C)C->SetVisibility(false);
        HandKey=-1;return;
    }
    const bool Grenade=Q.equipped==tf::Equipment::Grenade;
    const bool Rocket=Q.launcher();
    bool Regular=!Q.carrying(),Rifle=Regular&&!Q.slot;
    const int Gun=Q.gun();
    const int Key=Gun+100*int(Q.equipped)+1000*Q.kit.muzzle+10000*Q.kit.scope+100000*Q.kit.mag+1000000*Q.kit.grip;
    FString Name=Guns[Grenade?17:Rocket?0:Gun];
    const FString Prefix=TEXT("W_")+Name;
    const auto Spec=Specs.FindRef(Name);
    const bool Pistol=Regular&&Q.slot;
    const bool Sniper=Gun==13||Gun==14;
    const bool Shells=Name==TEXT("shotgun");
    const int Support=Rifle?Q.kit.grip:0;
    const int Scope=Q.kit.scope;
    const FString Optic=OpticName(Gun,Scope);
    const FString Muzzle=TipName(Q.kit.muzzle);
    if(Key!=HandKey){
        HandKey=Key;SwitchAt=Time;
        Reload=Run=Recoil=0;AimLag=FVector::ZeroVector;Previous=G.Facing;
        SetMesh(Hands[0],Grenade?FString(TEXT("W_Grenade")):Rocket?FString(TEXT("W_Launcher")):Firearms[Gun][0],true);
        SetMesh(Hands[1],Grenade?FString():Prefix+(Support==2?TEXT("_Handle"):Support==1?TEXT("_Rest"):TEXT("_Left")),true);
        SetMesh(Hands[2],Prefix+TEXT("_Right"),true);
        for(int K=3;K<=4;++K){
            SetMesh(Hands[K],Regular?(K==3?Magazine(Gun,Q.kit.mag):Firearms[Gun][K-2]):FString(),true);
        }
        SetMesh(Hands[5],Rifle?Optic:FString(),true);
        SetMesh(Hands[6],Rifle?Muzzle:FString(),true);
        SetMesh(Hands[7],Firearm::Handle(Support),true);
        G.Chime(0,.6f);
    }
    const float Z=Ease(G.Zoom);
    const float Move=G.Pace*(1-Z);
    const bool Sprint=Q.vel.flat()>6.2f&&!Q.aim&&!Q.carrying();
    Run=tf::approach(Run,Sprint?1.f:0.f,DT*4.8f);
    const float Rush=Ease(Run);
    const float Advance=Time-SwitchAt;
    const float Draw=1-Ease(Advance/(Q.carrying()?Q.raiseDuration():.27f));
    const float A=Q.load>0?tf::sat(1.f-Q.load/Q.kit.reloadTime(Q.slot)):0;
    if(A>.52f&&Reload<.52f)G.Chime(5,.92f);
    if(A>.78f&&Reload<.78f)G.Chime(6,.84f);
    Reload=A;
    const float Refill=tf::smooth(0,.20f,A)*(1-tf::smooth(.72f,1.f,A));
    const float Pull=tf::smooth(.21f,.42f,A)*(1-tf::smooth(.47f,.64f,A));
    const float Return=tf::smooth(.65f,.78f,A)*(1-tf::smooth(.78f,.86f,A));
    const float Kick=FMath::Max(0.f,Time-KickAt);
    if(Sniper&&A==0.f){
        if(Kick>=.194f&&Kick-DT<.194f)G.Chime(8,.82f);
        if(Kick>=.462f&&Kick-DT<.462f)G.Chime(9,.76f);
    }
    const float Force=FMath::Pow(2.7182818f,-Kick*18.f);
    const float Jolt=FMath::Sin(FMath::Clamp(Kick*17.f,0.f,1.f)*UE_PI);
    Recoil=Force*(Pistol?1.5f:Sniper?1.44f:Rocket?1.7f:1.f);
    FRotator D=(G.Facing-Previous).GetNormalized();Previous=G.Facing;
    AimLag=FMath::Lerp(AimLag,FVector(0,FMath::Clamp(D.Yaw,-4.,4.),FMath::Clamp(D.Pitch,-4.,4.)),
        double(1.f-FMath::Exp(-DT*11.f)));
    const FVector Saddle=Glass(Gun,Scope,Spec);
    const float Lateral=float(Saddle.Y),OpticHeight=float(Saddle.Z);
    bool ThroughGlass=Rifle&&Scope>=1&&G.Zoom>=.83f;
    for(auto* Part:Hands)if(Part&&Part->bHiddenInGame!=ThroughGlass)Part->SetHiddenInGame(ThroughGlass);
    const float Focus=Rocket?19.3f:Pistol?(Gun==16?4.29f:4.86f):OpticHeight;
    FVector Base=Grenade?FVector(29,13,-13):Rocket?FVector(33,20,-21):Pistol?FVector(36,11.4,-12.4):FVector(32,13.35,-19.7);
    FVector ADS(Rocket?28.:Pistol?39.:Scope==2?26.:28.,-Lateral,-Focus);
    FVector Offset=FMath::Lerp(Base,ADS,double(Z));
    const float Sweep=G.Bob;
    const float Ambient=P.AllowSway?(1-Z)*.23f:0.f;
    const float Lag=(1-Z)*(P.AllowSway?1.f:0.f);
    Offset.X-=Recoil*3.05f+Draw*7+Rush*3.f;
    Offset.Y+=FMath::Sin(Sweep)*Move*.92f+FMath::Sin(Time*2.02f)*Ambient-AimLag.Y*.43f*Lag+Refill*1.9f;
    Offset.Z+=FMath::Cos(Sweep*2.f)*Move*.6f+FMath::Sin(Time*2.32f)*Ambient-AimLag.Z*.29f*Lag;
    Offset.Z+=Recoil*1.26f-Draw*27.f-Rush*3.6f+Refill*4.f-Pull*1.2f;
    float Wobble=FMath::Sin(Sweep)*Move;
    FRotator Local( (1-Z)*(Rocket?1.2f:Pistol?3.0f:3.5f)+Recoil*(Pistol?7.2f:3.25f)+Refill*17-Draw*21-Rush*24.f,
        (1-Z)*(Rocket?-7.2f:Pistol?-3.2f:-5.3f)+Refill*8.3f-Rush*20.f-AimLag.Y*.73f*Lag,
        -2.f*(1-Z)+Wobble*2.f-Rush*19+Refill*31.f+Draw*15.f-Return*7.f);
    if(Grenade){
        Hands[0]->SetVisibility(Q.recovery<=0);
        const float Phase=Q.commitTime>0?1.f-Q.commitTime/Q.commitDuration():0.f;
        Local.Yaw+=FMath::Sin(Phase*UE_PI)*35;
        Offset+=FVector(Phase*17.f,Phase*-7.f,Phase*20.f-Q.recovery*75.f);
    }
    const auto Transform=FTransform(Local,Offset)*FTransform(G.Facing,G.Camera);
    auto Place=[&](int K,FVector At=FVector::ZeroVector,FRotator Ang=FRotator::ZeroRotator,FVector Scale=FVector::OneVector){
        auto* C=Hands[K];if(!C||!C->IsVisible())return;
        C->SetWorldTransform(FTransform(Ang,At,Scale)*Transform);
    };
    Place(0,Grenade?FVector(2,0,0):FVector::ZeroVector);
    Place(2,Grenade?FVector(-1,0,4):FVector::ZeroVector);
    FVector Mag=Spec.Mag;
    bool HasMag=Hands[3]&&Hands[3]->IsVisible();
    if(!HasMag)Mag=FVector(12,0,-3);
    FVector Movement=FVector(-3,-3,-24)*Pull;
    const float Grip=tf::smooth(.04f,.23f,A)*(1-tf::smooth(.64f,.85f,A));
    const float Cock=tf::smooth(.63f,.74f,A)*(1-tf::smooth(.81f,.97f,A));
    const FVector From=Spec.LH+Firearm::Palm(Support);
    FVector LH=Movement+(Mag-From+FVector(0,-1,-3))*Grip;
    LH=FMath::Lerp(LH,FVector(12-Return*6,-2,4)-From,double(Cock));
    if(Pistol)LH=Movement+FVector(-1,-4,-4)*Grip+FVector(-5*Return,-2,6)*Cock;
    float Cycle=Shells?tf::smooth(.13f,.23f,Kick)*(1-tf::smooth(.24f,.38f,Kick)):Jolt;
    if(Shells)LH.X-=6.4f*Cycle;
    if(Rocket)LH+=FVector(8,0,4);
    if(Shells)LH.Y+=1.84f;
    if(Pistol)LH+=FVector(-.65,.74,-.54);
    Place(1,LH);Place(3,Movement,FRotator(0,-Pull*9,Pull*6),FVector(1,1,Rifle&&Q.kit.mag==1?1.24:1));
    Place(4,FVector(-((Shells?6.4f:Pistol?3.6f:3.25f)*Cycle+Return*5.5f),0,0));
    Place(5,Saddle);
    Place(7,Spec.Support+FVector(Shells?-6.4f*Cycle:0,0,0));
    FVector Mouth=Rocket?FVector(90,0,11):Spec.Port;
    const float Length=Q.kit.muzzle==2?16.4f:6.7f;
    if(Rifle&&Q.kit.muzzle){
        Place(6,Mouth+FVector(Length*.45,0,0));
        Mouth.X+=Length;
    }
    // Transport the muzzle to the same camera-relative point used by UE's
    // first-person projection so world-space flashes sit on the barrel.
    FVector Port=G.Facing.UnrotateVector(Transform.TransformPosition(Mouth)-G.Camera);
    float ViewRatio=FMath::Tan(FMath::DegreesToRadians(P.Zoom*.5f))/FMath::Tan(FMath::DegreesToRadians(P.Lens->FirstPersonFieldOfView*.5f));
    Port.Y*=ViewRatio;Port.Z*=ViewRatio;
    Nozzle=G.Camera+G.Facing.RotateVector(Port);
}

