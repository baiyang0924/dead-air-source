#pragma once
#include "FieldScene.h"
#include "Places.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/PointLightComponent.h"
#include "Components/PoseableMeshComponent.h"
#include "GameFramework/PlayerController.h"

// A separate menu performer uses the live rig and weapons without occupying
// a player slot. All components belong to the current pawn (FFieldScene::Make).
struct FTitleStage {
    TWeakObjectPtr<APromenadePawn> Owner;
    shore::Trooper Performer;
    UPointLightComponent* Lamps[2]={};
    FPostProcessSettings Saved;
    bool Active=false,Christmas=false;
    float Blend=0;

    void Open(FFieldGame& G){
        auto& Lens=*G.P.Lens;
        Saved=Lens.PostProcessSettings;
        Blend=Lens.PostProcessBlendWeight;
        Active=true;
        Christmas=G.P.Christmas;
        const int Weather=Christmas?ZQ::Moonlight:ZQ::Sunset;
        G.Scene->Weather(Weather,Weather,0,0);
        auto& PP=Lens.PostProcessSettings;
        PP.bOverride_VignetteIntensity=true;PP.VignetteIntensity=.48f;
        PP.bOverride_BloomIntensity=true;PP.BloomIntensity=Christmas?.73f:.34f;
        PP.bOverride_DepthOfFieldEnabled=true;PP.DepthOfFieldEnabled=!Christmas;
        PP.bOverride_DepthOfFieldFocalDistance=true;
        PP.bOverride_DepthOfFieldFstop=true;PP.DepthOfFieldFstop=3.2f;
        PP.bOverride_ColorSaturation=true;PP.ColorSaturation=FVector4(1.,1.,1.,Christmas?1.08:.87);
        Lens.PostProcessBlendWeight=1.f;
    }
    void Close(FFieldGame& G,APlayerController& PC){
        if(!Active)return;
        Active=false;
        G.Scene->Animate(Performer,tf::Player{},0);
        for(auto* Light:Lamps)if(Light)Light->SetVisibility(false);
        G.P.Lens->PostProcessSettings=Saved;
        G.P.Lens->PostProcessBlendWeight=Blend;
        if(!G.InGame&&G.Page!=shore::Page::Prepare&&G.Page!=shore::Page::Preview&&G.P.Light==ZQ::Sunset)
            G.Scene->Weather(ZQ::Clear,ZQ::Clear,0,0);
        if(PC.PlayerCameraManager)PC.PlayerCameraManager->SetGameCameraCutThisFrame();
    }
    void Illuminate(FFieldGame& G,FVector At){
        // Channel 1 is isolated from the campus and the inspection studio.
        if(Performer.Body)Performer.Body->SetLightingChannels(true,true,false);
        if(Performer.Pack)Performer.Pack->SetLightingChannels(true,true,false);
        for(auto* Part:Performer.Firearm)if(Part)Part->SetLightingChannels(true,true,false);
        const FVector Offsets[]={{-115,-78,196},{58,126,187}};
        const FLinearColor Colors[]={{1.f,.26f,.061f},{.38f,.62f,1.f}};
        const float Power[]={17400.f,10400.f};
        for(int I=0;I<2;++I){
            auto*& Light=Lamps[I];
            if(!Light){
                Light=G.Scene->Make<UPointLightComponent>();
                Light->SetLightingChannels(false,true,false);
                Light->SetCastShadows(false);
                Light->SetIntensityUnits(ELightUnits::Candelas);
                Light->SetSourceRadius(22.f);
                Light->SetAttenuationRadius(350.f);
                Light->SetLightColor(Colors[I]);
                Light->SetIntensity(Power[I]);
            }
            Light->SetWorldLocation(At+Offsets[I]);Light->SetVisibility(true);
        }
    }
    void Frame(FFieldGame& G,APlayerController& PC,float DT){
        if(Active&&Christmas!=G.P.Christmas)Close(G,PC);
        const bool Cut=!Active;
        if(Cut)Open(G);
        if(Christmas){
            const double U=FMath::Sin(G.Clock*.167);
            int32 Width=0,Height=0;
            PC.GetViewportSize(Width,Height);
            const double Aspect=Height>0?double(Width)/Height:1.778;
            const float Fov=float(FMath::RadiansToDegrees(2.*FMath::Atan(.781*FMath::Max(1.,Aspect*.5625))));
            G.P.FrameCamera({-6.4+U*.91,76.+U*1.51,3.81+.19*U},{-27.+U*.32,169.,24.5},Fov,Cut);
            G.Camera=G.P.GetActorLocation();G.Facing=G.P.Aim;
            return;
        }
        tf::Player Man{};
        Man.active=Man.grounded=Man.ready=true;
        Man.id=G.S->localId==63?62:63;
        Man.hp=100;Man.height=1.78f;
        Man.kit.main=0;Man.kit.scope=1;Man.kit.grip=1;Man.kit.muzzle=1;
        Man.p=shore::From(APromenadePawn::Site(-4.89,65.98,0));
        Man.p.y=G.S->world.ground(Man.p);
        Man.yaw=-147.8f*tf::DEG;
        Man.pitch=-.016f;
        // Hold this pose across menu changes and retain ultrawide headroom.
        int32 W=0,H=0;PC.GetViewportSize(W,H);
        const double Factor=H>0?FMath::Max(1.,double(W)*9./(H*16.)):1.;
        const float Angle=float(FMath::RadiansToDegrees(2.*FMath::Atan(.465*Factor)));
        const FVector Eye(-5.,64.,Man.p.y+1.105);
        G.P.FrameCamera(Eye,FVector(-37.75,202.,29.42),Angle,Cut);
        G.Camera=G.P.GetActorLocation();G.Facing=G.P.Aim;
        const FVector Feet=shore::Pos(Man.p);
        G.P.Lens->PostProcessSettings.DepthOfFieldFocalDistance=float(FVector::DotProduct(Feet+FVector(0,0,162)-G.Camera,G.Facing.Vector())-12.);
        TGuardValue<float> MenuClock(G.Scene->Time,G.Clock);
        G.Scene->Animate(Performer,Man,DT);
        if(Cut)Illuminate(G,Feet);
    }
    static bool Tick(FFieldGame& G,APlayerController& PC,float DT){
        auto* HUD=Cast<APromenadeHUD>(PC.GetHUD());
        if(!HUD)return false;
        auto& Stage=HUD->HomeStage;
        if(Stage&&Stage->Owner.Get()!=&G.P)Stage.Reset();
        if(G.InGame||G.Page!=shore::Page::Home){
            if(Stage&&Stage->Active){
                Stage->Close(G,PC);
                HUD->HomeFocus=0;HUD->HomeLastFrame=-1;
            }
            return false;
        }
        if(!Stage){
            Stage=MakeShared<FTitleStage>();
            Stage->Owner=&G.P;
        }
        Stage->Frame(G,PC,DT);
        return true;
    }
};
