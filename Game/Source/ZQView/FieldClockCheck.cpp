#include "FieldScene.h"
#include "ProceduralMeshComponent.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "GameFramework/PlayerController.h"

// Offscreen film and QA. Only the observer changes. Confirm through the same
// input queue as the player and measure actual first-surface collisions.
void FFieldGame::ClockCheck(){
    const int N=QATime;
    const bool High=Proof!=TEXT("eave"),Watch=Proof==TEXT("chime");
    if(N==15){
        Select(shore::Local);NumSlot=4;Setup.bots=false;Setup.map=0;
        Setup.mode=tf::Mode::Conquest;
        Setup.weather=Watch?tf::Weather::Afternoon:High?tf::Weather::Sunset:tf::Weather::AfterRain;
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
    for(int Frame:{62,276,387,461,535,571,592,609,622,630,638,649,664,680,698,717,756,819,891,955}){
        if(N==Frame)Record(FString::Printf(TEXT("f%04d"),N),true);
    }
    if(N==972){
        auto& R=S->metrics;
        Record(FString::Printf(TEXT("first contacts %d of %d on marked object, %d on all structures, changes %d"),
            R.impactGroup[Label],R.landed,R.buildingImpacts,int(S->world.changes.size())));
        Expect(R.impactGroup[Label]>=14&&R.buildingImpacts>=R.impactGroup[Label],TEXT("first contact on building"));
        Expect(R.landed==28&&R.payloads==28&&R.buildingPasses==1,TEXT("single complete compact pass"));
        Expect(S->world.changes.size()>200&&!R.badPosition&&Scene->Missing.IsEmpty()&&SoundHealthy(),TEXT("changed structure"));
        FilmEye=Hide=false;Leave();QAStage=99;
    }
}
void FFieldGame::ClockCamera(APlayerController& PC){
    if(!InGame||!Me().alive()||!FilmEye)return;
    const int N=QATime;
    auto& F=S->flights[Me().team];
    const bool Close=Proof==TEXT("peal"),Wide=Proof==TEXT("chime");
    const auto Base=S->world.buildings[Wide||Close?10:11].center;
    const auto Along=tf::forward(F.yaw),Side=tf::right(F.yaw),U=tf::UP;
    auto Set=[&](tf::V Eye,tf::V Look,float FovAngle,float Bank=0){
        Camera=shore::Pos(Eye);Facing=(shore::Pos(Look)-Camera).Rotation();Facing.Roll=Bank;
        P.SetActorLocationAndRotation(Camera,Facing);PC.SetControlRotation(Facing);P.Aim=Facing;
        P.Zoom=FovAngle;P.Lens->SetFieldOfView(FovAngle);
    };
    auto Cut=[&](int Start,int End){
        if(N==Start&&PC.PlayerCameraManager)PC.PlayerCameraManager->SetGameCameraCutThisFrame();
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
            float T=Cut(596,972);
            Set(Base+tf::V{-48.f-21*T,47.f-14*T,-52.f-23*T},Base+U*(56.f-11*tf::smooth(692,938,float(N))),49.f+9*T,-2.f+T*3.f);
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
            float T=Cut(613,972);
            Set(Base+tf::V{68.f+16*T,89.f-34*T,-41.f-26*T},Base+U*(55-10*tf::smooth(707,948,float(N))),54-5*T,3-4*T);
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
            float T=Cut(653,972);
            Set(F.center+tf::V{31.f+21*T,33.f-17*T,-32.f-21*T},F.center+U*(4+2*T),56,3-4*T);
        }
    }
}
