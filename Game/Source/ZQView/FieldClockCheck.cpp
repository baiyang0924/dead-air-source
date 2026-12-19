#include "FieldScene.h"
#include "ProceduralMeshComponent.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "GameFramework/PlayerController.h"

// Offscreen film and QA. Only the observer changes. Confirm through the same
// input queue as the player and measure actual first-surface collisions.
void FFieldGame::ClockCheck(){
    const int N=QATime;
    const bool SamePass=FParse::Param(FCommandLine::Get(),TEXT("FieldContinuity"));
    const bool High=SamePass||Proof!=TEXT("eave"),Watch=Proof==TEXT("chime");
    if(N==15){
        Select(shore::Local);NumSlot=4;Setup.bots=false;Setup.map=0;
        Setup.mode=tf::Mode::Conquest;
        Setup.weather=SamePass?tf::Weather::Sunset:Watch?tf::Weather::Afternoon:High?tf::Weather::Sunset:tf::Weather::AfterRain;
        Kit={};Start();Respawn();
    }
    if(N<18)return;
    auto& Q=Me();auto& F=S->flights[Q.team];
    const int Label=High?10:11;
    if(N==18){
        Q.mods=tf::Shield;
        auto C=S->world.buildings[Label].center;
        Q.p=S->world.stand(C-tf::Z*89.f-tf::X*6.f);Q.vel={};Q.grounded=true;
        auto Delta=C+tf::UP*(High?46.f:13.f)-Q.eyes();
        Cmd.yaw=Q.yaw=Delta.yaw();Cmd.pitch=Q.pitch=Delta.pitch();
        FilmEye=Hide=!Watch;
    }
    if(N==74)Cmd.pressed=tf::CallAir;
    if(N==141){
        const auto Plan=S->preview(Q);
        Expect(Q.designating()&&Plan.pattern>0&&Plan.center.y>10,TEXT("active building reticle"));
        Record(TEXT("02_paint"),true);
    }
    if(N==180)Cmd.pressed=tf::Trigger;
    if(N==201){
        Expect(F.active()&&F.pattern&&S->metrics.calls==1,TEXT("confirmed through player command"));
        Record(TEXT("03_confirm"),true);
    }
    if(N==221)Cmd.pressed=tf::Primary;
    if(N==245)FilmEye=Hide=true;
    if(N==604){
        int Visible=0;
        for(auto* M:Scene->Flights[Q.team].Payload)Visible+=M&&M->IsVisible();
        Expect(Visible>=20&&Scene->Flights[Q.team].Hull->IsVisible(),TEXT("real bomber and payloads"));
        Expect(Scene->WakeLines.Mesh&&Scene->WakeLines.Mesh->IsVisible(),TEXT("descending trails"));
    }
    for(int Frame:{62,276,387,461,535,571,592,609,622,630,638,649,664,680,698,717,738,756,782,819,853,891,955,1037,1156,1230,1326}){
        if(N==Frame)Record(FString::Printf(TEXT("f%04d"),N),true);
    }
    if(N==1350){
        auto& R=S->metrics;
        Record(FString::Printf(TEXT("first contacts %d of %d on marked object, %d on all structures, changes %d"),
            R.impactGroup[Label],R.landed,R.buildingImpacts,int(S->world.changes.size())));
        Expect(R.impactGroup[Label]>0&&R.buildingImpacts>=R.impactGroup[Label],TEXT("first contact on building"));
        Expect(R.landed==tf::Sortie::COUNT&&R.payloads==56&&R.buildingPasses==1,TEXT("single complete wide pass"));
        Expect(S->world.ruins[10].gone()&&S->world.ruins[11].gone()&&S->world.razed==2,TEXT("complete building fall"));
        Expect(S->world.changes.size()>200&&!R.badPosition&&Scene->Missing.IsEmpty()&&SoundHealthy(),TEXT("changed structure"));
        FilmEye=Hide=false;Leave();QAStage=99;
    }
}
void FFieldGame::ClockCamera(APlayerController& PC){
    if(!InGame||!Me().alive()||!FilmEye)return;
    const int N=Chapter?S->tick+15:QATime;
    auto& F=S->flights[Me().team];
    const bool MixClose=N<245||(N>=596&&N<819);
    const bool Close=Chapter?(TakeAngle<0?MixClose:TakeAngle==0||(TakeAngle==1&&N<245)):Proof==TEXT("peal");
    const bool Wide=Chapter?!Close&&TakeAngle<2:Proof==TEXT("chime");
    const auto Base=S->world.buildings[Wide||Close?10:11].center;
    const auto Across=S->world.buildings[11].center-Base;
    const auto Along=tf::forward(F.yaw),Side=tf::right(F.yaw),U=tf::UP;
    auto Set=[&](tf::V Eye,tf::V Look,float FovAngle,float Bank=0){
        Camera=shore::Pos(Eye);Facing=(shore::Pos(Look)-Camera).Rotation();Facing.Roll=Bank;
        P.SetActorLocationAndRotation(Camera,Facing);PC.SetControlRotation(Facing);P.Aim=Facing;
        P.Zoom=FovAngle;P.Lens->SetFieldOfView(FovAngle);
    };
    auto Cut=[&](int Start,int End){
        const int Code=100+Start+(Close?2000:Wide?4000:6000);
        if(WhiteAngle!=Code&&PC.PlayerCameraManager)PC.PlayerCameraManager->SetGameCameraCutThisFrame();
        WhiteAngle=Code;
        return tf::sat(float(N-Start)/(End-Start));
    };
    const auto Ship=F.ship(float(S->tick-F.start));
    if(Close){
        if(N<245){
            float T=Cut(18,245);
            Set(Base+tf::V{12-21*T,45.f+2*T,-25.f+4*T},Base+U*(44.2f+.65f*T),38.f+4*T,-1.2f+T);
        }else if(N<446){
            float T=Cut(245,446);
            Set(Base+tf::V{27+19*T,58.f+7*T,-24.f-15*T},Base+U*(50.f+3*T),55.f+6*T,-2.2f+T);
        }else if(N<596){
            float T=Cut(446,596);
            Set(Ship-Along*42.f-Side*(7+21*T)+U*(6+18*T),Ship+Along*4.f-U*(2+7*T),54.f+T*5,-6.f+8.f*T);
        }else{
            float T=Cut(596,1350);
            float Fall=tf::smooth(635,922,float(N));
            Set(Base+tf::V{-38.f+26*T,58.f-12*Fall,-56.f-8*T},Base+U*(55.2f-49.2f*Fall)+Across*(.31f*Fall),47.f+20*Fall+3*T,-2.f+T*4.f);
        }
    }else if(Wide){
        if(N<427){
            float T=Cut(245,427);
            Set(Ship+Along*(52-24*T)+Side*(31+6*T)+U*(13-18*T),Ship+Along*5.f,52-6*T,5-8*T);
        }else if(N<552){
            float T=Cut(427,552);
            Set(Ship+Along*(38-52*T)+Side*12.f-U*(13+5*T),Ship-U*1.4f,70-3*T,-8+14*T);
        }else if(N<613){
            float T=Cut(552,613);
            Set(Ship-Along*(11+T*11.f)-Side*(16+14*T)-U*(10+8*T),Ship-Along*(4.f+7.f*T)-U*(1.9f+15*T*T),68-5*T,5-11*T);
        }else{
            float T=Cut(613,1350);
            float Fall=tf::smooth(669,983,float(N));
            Set(Base+tf::V{120.f-24*T,74.f-20*T,-81.f-56*T},Base+U*(32.f-25*Fall)+Across*(.38f+.53f*Fall),64-9*T,1.1f-1.5f*T);
        }
    }else{
        if(N<294){
            float T=Cut(18,294);
            Set(Base+tf::V{46-61*T,30.f+9*T,-72+12*T},Base+U*(8+T*9),59,1-T*2);
        }else if(N<550){
            float T=Cut(294,550);
            Set(Ship+Along*(43-83*T)+Side*28.f+U*(7-24*T),Ship+Along*5.f,58,7-T*12);
        }else if(N<653){
            float T=Cut(550,653);
            Set(Ship-Along*(26+T*19.f)-Side*(16+T*23.f)+U*(8-56*T),Ship-Along*(2.f+13*T)-U*(3+38*T*T),66,3-T*9);
        }else{
            float T=Cut(653,1350);
            Set(Base+tf::V{37.f+36*T,89.f-23*T,-120.f-28*T},Base+U*(16-10*T),64,2-3*T);
        }
    }
}
