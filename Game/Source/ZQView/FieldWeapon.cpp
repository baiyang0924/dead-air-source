#include "FieldScene.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/PlayerController.h"

void FFieldScene::Weapon(float DT){
    using namespace shore;
    auto& Q=G.Me();
    if(Q.alive()&&Q.vehicle>=0&&!G.Chase&&S.phase==tf::Phase::Playing){
        const auto& V=S.vehicles[Q.vehicle];
        const bool Cabin=V.air()&&Q.seat==0;
        SetMesh(Cockpit,V.jet()?TEXT("V_Interior_Jet"):Cabin?TEXT("V_Interior_Cabin"):TEXT("V_Interior_Optic"),true);
        int32 W=0,H=0;
        if(auto* PC=Cast<APlayerController>(P.GetController()))PC->GetViewportSize(W,H);
        const double Squash=H>0&&W>0?(16.*H)/(9.*W):1.;
        const float Motion=Cabin&&P.AllowSway?tf::sat(V.vel.len()*.091f+.15f):0.f;
        FTransform Instrument=FTransform(FRotator(0,0,Motion*.063*FMath::Sin(59.*Time)),
            FVector(0,Motion*.036*FMath::Sin(84.*Time),Motion*.05*FMath::Sin(57.*Time)),FVector(1,1,Squash));
        Cockpit->SetWorldTransform(Instrument*FTransform(G.Facing,G.Camera));
    }else if(Cockpit&&Cockpit->IsVisible())Cockpit->SetVisibility(false);
    if(G.FilmEye||G.ObserveWeight>.30f||!Q.alive()||Q.vehicle>=0||S.phase==tf::Phase::Results){
        if(HandKey>=0)for(auto* C:Hands)if(C)C->SetVisibility(false);
        HandKey=-1;return;
    }
    const bool Grenade=Q.equipped==tf::Equipment::Grenade;
    const bool Rocket=Q.launcher(),Device=Q.detonator()||Q.console();
    const bool OneHand=Q.throwable()||Device;
    const bool Spare=Rocket&&(Q.special>0||Q.effect(tf::Endless));
    bool Regular=!Q.carrying(),Rifle=Regular&&!Q.slot;
    const int Gun=Q.gun();
    const int Key=Gun+100*int(Q.equipped)+1000*Q.kit.muzzle+10000*Q.kit.scope+100000*Q.kit.mag+1000000*Q.kit.grip;
    FString Name=Guns[OneHand?17:Rocket?0:Gun];
    const FString Prefix=TEXT("W_")+Name;
    const auto Spec=Specs.FindRef(Name);
    const bool Pistol=Regular&&Q.slot;
    const bool Sniper=Regular&&(Gun==13||Gun==14);
    const bool Shells=Name==TEXT("shotgun");
    const int Support=Rifle?Q.kit.grip:0;
    const int Scope=Q.kit.scope;
    const FString Optic=OpticName(Gun,Scope);
    const FString Muzzle=TipName(Q.kit.muzzle);
    if(Key!=HandKey){
        HandKey=Key;SwitchAt=Time;
        Reload=Run=Recoil=0;AimLag=FVector::ZeroVector;Previous=G.Facing;
        FString Item=Grenade?FString(TEXT("W_Grenade")):Rocket?FString(TEXT("W_Launcher")):
            Q.satchel()?FString(TEXT("W_Satchel")):Q.detonator()?FString(TEXT("W_Trigger")):
            Q.console()?FString(TEXT("W_Pointer")):Firearms[Gun][0];
        SetMesh(Hands[0],Item,true);
        SetMesh(Hands[1],OneHand?FString():Prefix+(Support==2?TEXT("_Handle"):Support==1?TEXT("_Rest"):TEXT("_Left")),true);
        SetMesh(Hands[2],Prefix+TEXT("_Right"),true);
        for(int K=3;K<=4;++K){
            SetMesh(Hands[K],Regular?(K==3?Magazine(Gun,Q.kit.mag):Firearms[Gun][K-2]):FString(),true);
        }
        if(Rocket)SetMesh(Hands[3],TEXT("W_Refill"),true);
        if(Q.detonator()){
            SetMesh(Hands[1],TEXT("W_Contact"),true);
            SetMesh(Hands[4],TEXT("W_Switch"),true);
        }
        SetMesh(Hands[5],Q.console()?FString(TEXT("W_Dial")):Rocket?FString(TEXT("W_TubeRing")):Rifle?Optic:FString(),true);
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
    const float Draw=Q.carrying()?Ease(Q.raiseTime/Q.raiseDuration()):1-Ease(Advance/.27f);
    const float A=Spare&&Q.recovery>0?tf::sat(1.f-Q.recovery/2.35f):Q.load>0?tf::sat(1.f-Q.load/Q.kit.reloadTime(Q.slot)):0;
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
        double(1.f-FMath::Exp(-DT*17.f)));
    const FVector Saddle=Glass(Gun,Scope,Spec);
    const float Lateral=float(Saddle.Y),OpticHeight=float(Saddle.Z);
    bool ThroughGlass=Rifle&&Scope>=1&&G.Zoom>=.83f;
    for(auto* Part:Hands)if(Part&&Part->bHiddenInGame!=ThroughGlass)Part->SetHiddenInGame(ThroughGlass);
    const float Focus=Rocket?19.56f:Pistol?(Gun==16?4.29f:4.86f):OpticHeight;
    FVector Base=Grenade?FVector(29,13,-13):Q.satchel()?FVector(41,13,-13.1):Q.console()?FVector(44,13.6,-13.9):Q.detonator()?FVector(41,12.6,-12.7):Rocket?FVector(32,18,-21.3):Pistol?FVector(36,11.4,-12.4):FVector(32,13.35,-19.7);
    FVector ADS(Rocket?27.:Pistol?39.:Scope==2?26.:28.,Rocket?0.:-Lateral,-Focus);
    if(Q.console())ADS=FVector(44,14,-14.8);
    FVector Offset=FMath::Lerp(Base,ADS,double(Z));
    const float Sweep=G.Bob;
    const float Ambient=P.AllowSway?Move*.053f:0.f;
    if(D.IsNearlyZero(.001)&&AimLag.SizeSquared()<.0016)AimLag=FVector::ZeroVector;
    const float Lag=(1-Z)*(P.AllowSway?.52f:0.f);
    Offset.X-=Recoil*3.05f+Draw*7+Rush*3.f;
    Offset.Y+=FMath::Sin(Sweep)*Move*.92f+FMath::Sin(Time*2.02f)*Ambient-AimLag.Y*.43f*Lag+Refill*1.9f;
    Offset.Z+=FMath::Cos(Sweep*2.f)*Move*.6f+FMath::Sin(Time*2.32f)*Ambient-AimLag.Z*.29f*Lag;
    Offset.Z+=Recoil*1.26f-Draw*27.f-Rush*3.6f+Refill*4.f-Pull*1.2f;
    float Wobble=FMath::Sin(Sweep)*Move;
    FRotator Local( (1-Z)*(Rocket?1.2f:Pistol?3.0f:3.5f)+Recoil*(Pistol?7.2f:3.25f)+Refill*17-Draw*21-Rush*24.f,
        (1-Z)*(Rocket?-7.2f:Pistol?-3.2f:-5.3f)+Refill*8.3f-Rush*20.f-AimLag.Y*.73f*Lag,
        -2.f*(1-Z)+Wobble*2.f-Rush*19+Refill*31.f+Draw*15.f-Return*7.f);
    float Phase=Q.commitTime>0?tf::sat(1.f-Q.commitTime/Q.commitDuration()):0.f;
    float Push=Device?(Q.recovery>0?tf::smooth(.26f,.38f,Q.recovery):tf::smooth(.62f,.96f,Phase)):0.f;
    if(Q.throwable()){
        Hands[0]->SetVisibility(Q.recovery<=0);
        const float Follow=Q.recovery>0?tf::sat(Q.recovery/(Grenade?.335f:.24f)):0;
        const float DrawBack=FMath::Sin(tf::smooth(0,.75f,Phase)*UE_PI);
        const float Reach=Q.recovery>0?Ease(Follow):tf::smooth(.38f,1.f,Phase);
        Local.Yaw+=DrawBack*23.f-Reach*13;
        Local.Pitch+=DrawBack*17.f+Reach*3.5f;
        Local.Roll-=DrawBack*24.f;
        Offset+=FVector(Reach*19-DrawBack*12,Reach*-11+DrawBack*9,Reach*12+DrawBack*4);
        if(Q.recovery>0)Offset.Z-=29.f*(1.f-Follow);
    }else if(Device){
        Local.Pitch+=Push*5.f-5.5f;Local.Roll+=5.f-Push*5.f;
        Local.Yaw-=10.5f;Offset.Z-=Push*1.1f;
        if(Q.detonator()){
            float Raise=Q.recovery>0?tf::smooth(.04f,.35f,Q.recovery):tf::smooth(0,.58f,Phase);
            Offset+=FVector(6.1f,-.7f,-4.6f)*Raise;
        }
    }else if(Rocket){
        // Dip and cant the tube, bring the reload up from under the sling,
        // seat it, then return both hands to the shoulder position.
        float Settle=(Spare&&Q.recovery>0)?tf::smooth(0,.062f,A)*(1.f-tf::smooth(.14f,.31f,A)):0;
        Offset.Y+=Settle*5.3f;Offset.Z-=Settle*4.5f;
        Local.Pitch-=Refill*12.f;
        Local.Yaw-=Refill*22.f;
        Local.Roll-=Refill*47.f;
        Offset+=FVector(-5.1f,-1.3f,-.25f)*Refill;
        if(Hands[3])Hands[3]->SetVisibility(Spare&&A>.15f&&A<.79f);
    }
    const auto Transform=FTransform(Local,Offset)*FTransform(G.Facing,G.Camera);
    auto Place=[&](int K,FVector At=FVector::ZeroVector,FRotator Ang=FRotator::ZeroRotator,FVector Scale=FVector::OneVector){
        auto* C=Hands[K];if(!C||!C->IsVisible())return;
        C->SetWorldTransform(FTransform(Ang,At,Scale)*Transform);
    };
    if(OneHand){
        if(Q.satchel())Place(0,FVector(1.6,0,2.1),FRotator(-6,73,13));
        else Place(0,Grenade?FVector(2,0,0):FVector::ZeroVector);
        Place(2,Grenade?FVector(-1,0,4):Q.satchel()?FVector(-1,0,2.5):FVector(-1,0,1.7));
        if(Q.console()){
            const float Orientation=Q.finale()?360.f*Phase:tf::angleDelta(G.Cmd.yaw,Q.supportAxis)/tf::DEG;
            Place(5,FVector(-4.09,0,7.97),FRotator(0,0,Orientation));
        }
        if(Q.detonator()){
            Place(4,FVector(0,0,-.84f*Push));
            float Reach=Q.recovery>0?tf::smooth(.065f,.32f,Q.recovery):tf::smooth(.01f,.65f,Phase);
            Hands[1]->SetVisibility(Reach>.01f);
            FVector Start(4,-40,-17),Stop(-.63,-.84,12.35-.84*Push);
            FVector Arc(-1.,0.,5.*FMath::Sin(UE_PI*Reach));
            Place(1,FMath::Lerp(Start,Stop,double(Reach))+Arc,FRotator(25.,68.+10.*Reach,16.));
        }
        Nozzle=FVector::ZeroVector;return;
    }
    Place(0);Place(2);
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
    if(Rocket){
        const float Lift=tf::smooth(.16f,.40f,A);
        const float Slide=tf::smooth(.45f,.755f,A);
        const float Hold=tf::smooth(.09f,.25f,A)*(1.f-tf::smooth(.67f,.88f,A));
        FVector ReloadAt(44.f-19.f*Slide,-20.f+20.f*Slide,-8.f+20.f*Lift);
        LH=FMath::Lerp(FVector(5,-.5,3.3),ReloadAt-From+FVector(-4,-1.7,-3.68),double(Hold));
        Place(3,ReloadAt,FRotator(8.f*(1.f-Slide),11.f*(1.f-Slide),18.f*Slide));
    }
    if(Shells)LH.Y+=1.84f;
    if(Pistol)LH+=FVector(-.65,.74,-.54);
    Place(1,LH);if(!Rocket)Place(3,Movement,FRotator(0,-Pull*9,Pull*6),FVector(1,1,Rifle&&Q.kit.mag==1?1.24:1));
    Place(4,FVector(-((Shells?6.4f:Pistol?3.6f:3.25f)*Cycle+Return*5.5f),0,0));
    Place(5,Rocket?FVector::ZeroVector:Saddle);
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
