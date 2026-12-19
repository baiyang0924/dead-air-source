#include "FieldScene.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "GameFramework/PlayerController.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "InputKeyEventArgs.h"

void FFieldGame::WhiteCamera(APlayerController& PC,int Angle){
    const auto& W=S->world;
    const auto& F=W.white;
    if(!F.used())return;
    const float Age=float(S->tick-F.start);
    const float T=Age-tf::Whiteout::IMPACT;
    const auto At=F.stage,Zero=At.xz(),U=tf::UP;
    auto Frame=[&](int Index,tf::V Eye,tf::V Target,float FovDeg,float Roll=0){
        int Key=Angle*30+Index;
        if(WhiteAngle!=Key&&PC.PlayerCameraManager)PC.PlayerCameraManager->SetGameCameraCutThisFrame();
        WhiteAngle=Key;
        Camera=shore::Pos(Eye);Facing=(shore::Pos(Target)-Camera).Rotation();Facing.Roll=Roll;
        P.SetActorLocationAndRotation(Camera,Facing);PC.SetControlRotation(Facing);P.Aim=Facing;
        P.Zoom=FovDeg;P.Lens->SetFieldOfView(FovDeg);
    };
    auto U01=[&](int A,int B){return tf::sat((Age-A)/float(B-A));};
    auto Since=[&](int A,int B){return tf::sat((T-A)/float(B-A));};
    const auto Prop=F.prop(Age);
    if(Angle==1&&Age>=tf::Whiteout::RELEASE){
        if(T<-87){
            float S0=U01(0,248);
            Frame(1,Prop+tf::V{11.f+6*S0,6.f-7*S0,-10.f-S0*3},Prop-U*.44f,52-10*S0,-9+13*S0);
        }else if(T<115){
            float S0=Since(-87,115);
            Frame(2,Zero+tf::V{86.f+32*S0,50.f+11*S0,-93.f+5*S0},At+U*(14.f+8*S0),62+6*S0,1-2*S0);
        }else if(T<411){
            float S0=Since(115,411);
            auto Near=W.buildings[12].center;
            Frame(3,Near+tf::V{-27.f+42*S0,34.f-13*S0,-77.f-7*S0},Near+U*12.f,66,2*S0-1);
        }else{
            float S0=Since(411,1240);
            Frame(4,Zero+tf::V{313-79*S0,140.f+90*S0,382+126*S0},Zero+U*(109+66*S0-113*tf::smooth(920,1230,T)),71+9*S0,-3+3*S0);
        }
        return;
    }
    if(Angle==2){
        if(T<192){
            float S0=U01(0,527);
            Frame(6,Zero+tf::V{-166.f+24*S0,144.f-90*S0,-205.f-21*S0},Zero+U*(43+S0*4),67,1-S0);
        }else if(T<454){
            auto Anchor=W.buildings[38].center;
            float S0=Since(192,454);
            Frame(7,Anchor+tf::V{-78.f+63*S0,62.f-35*S0,-97.f+7*S0},Anchor+U*(26-17*S0),58+3*S0,-2+S0);
        }else if(T<890){
            float S0=Since(454,890);
            Frame(8,Zero+tf::V{-56.f+111*S0,34.f+10*S0,-344.f-42*S0},Zero+U*(126+33*S0),86+2*S0);
        }else{
            float S0=Since(890,1240);
            Frame(9,Zero+tf::V{135-52*S0,71.f-S0*32,-125.f-33*S0},Zero+U*6,67,1-2*S0);
        }
        return;
    }
    if(Age<tf::Whiteout::RELEASE){
        float K=U01(0,tf::Whiteout::RELEASE);
        Frame(0,Zero+tf::V{76-26*K,48+6*K,-128-27*K},At+U*(10.f+74.f*tf::smooth(38,95,Age)),66+7*K);
    }else if(Age<247){
        float K=U01(tf::Whiteout::RELEASE,247);
        Frame(1,Prop+tf::V{-17.f-7*K,10.f+12*K,-12.f+6*K},Prop-U*(1.7f+5*K),55.f+4*K,4-7*K);
    }else if(T<67){
        float K=Since(-88,67);
        Frame(2,Zero+tf::V{-63+41*K,118.f-42*K,-79.f-53*K},At+U*(20.f-12*K),68+8*K,-3+3*K);
    }else if(T<467){
        // Keep the ground plane in shot while the outer buildings fall.
        float K=Since(67,467);
        Frame(3,Zero+tf::V{118-148*K,286-32*K,-334.f-126*K},Zero+U*(29+44*K),76+8*K,-2.3f+2.2f*K);
    }else{
        float K=Since(467,1240);
        Frame(4,Zero+tf::V{-158.f-175*K,86+91*K,-426.f-40*K},Zero+U*(111+65*K-124*tf::smooth(940,1210,T)),69+12*K);
    }
}

void FFieldGame::WhiteCheck(){
    const int N=QATime;const bool Crowd=Proof==TEXT("blackout");
    if(N==15){
        Select(shore::Local);NumSlot=Crowd?4:2;Setup.bots=Crowd;Setup.map=0;Setup.mode=tf::Mode::Conquest;
        Setup.weather=FParse::Param(FCommandLine::Get(),TEXT("FieldContinuity"))?tf::Weather::AfterRain:Proof==TEXT("fallout")?tf::Weather::Sunset:Proof==TEXT("ash")?tf::Weather::AfterRain:tf::Weather::Afternoon;
        Kit={};Start();Respawn();
    }
    if(N<18)return;
    auto& Q=Me();auto& W=S->world;
    if(N==18){
        Q.mods=tf::Shield;ResetKeys();
        Q.p=W.stand(W.buildings[10].center-tf::Z*79.f+tf::X*12.f);Q.vel={};Q.grounded=true;
        tf::V Sight=(W.white.stage+W.buildings[10].center)*.5f+tf::UP*22.f-Q.eyes();
        Cmd.yaw=Q.yaw=Sight.yaw();Cmd.pitch=Q.pitch=Sight.pitch();
    }
    auto* PC=CastChecked<APlayerController>(P.GetController());
    Input(*PC,tf::STEP);
    auto Push=[&](int Frame,const FKey& Key,int Length){
        if(N!=Frame&&N!=Frame+Length)return;
        auto* Port=P.GetWorld()->GetGameViewport();
        FInputKeyEventArgs E(Port?Port->Viewport:nullptr,FInputDeviceId::CreateFromInternalId(0),Key,
            N==Frame?IE_Pressed:IE_Released,N==Frame?1.f:0.f,false,FPlatformTime::Cycles64());
        PC->InputKey(E);
    };
    Push(53,EKeys::Six,4);Push(130,EKeys::LeftMouseButton,116);
    if(N==111)Expect(Q.finale()&&!Q.raiseTime,TEXT("real terminal input"));
    if(N==190)Expect(!W.white.used()&&Q.commitTime>0,TEXT("holding confirmation"));
    if(N==229)Expect(W.white.used()&&(Crowd||!S->metrics.shots),TEXT("single confirmed finale"));
    if(Crowd){
        // Exercise the live optional observer with a full AI round. The
        // regular view, aim and weapon must all come back on key release.
        Push(252,EKeys::V,994);
        Push(807,EKeys::LeftMouseButton,38);
        if(N==707)Expect(ObservePass&&WhiteAngle>=0&&!FilmEye&&Scene->VolumeVisible(),TEXT("normal held V observer"));
        if(N==826)Expect(!(Cmd.buttons&tf::Fire),TEXT("no firing through observer"));
        if(N==1310)Expect(!ObservePass&&!ObserveWeight&&WhiteAngle<0&&Q.alive()&&
            (shore::From(Camera)-Q.eyes()).len()<.12f,TEXT("live normal aim restored"));
        if(N==1490)Expect(S->rules.capacity==64&&S->metrics.shots>0&&S->metrics.badPosition==0&&W.razed==47,TEXT("64 slot battle continues"));
    }else if(N==248)Hide=FilmEye=true;
    if(!Crowd&&N==456)Expect(!W.nBreak&&S->metrics.calls==0,TEXT("one descending capsule"));
    if(N==705)Expect(Scene->VolumeVisible()&&W.swept>500&&Scene->StagePieces()>0,TEXT("volume and falling sections"));
    for(int Frame:{48,105,186,236,294,345,394,443,483,526,545,554,561,568,582,601,630,679,734,796,852,924,990,1060,1151,1270,1386,1517,1668,1770,1814}){
        if(N==Frame)Record(FString::Printf(TEXT("f%04d"),N),true);
    }
    if(N==1830){
        Record(FString::Printf(TEXT("scene swept %d sets %d fragments %d reliable records %d"),
            W.swept,W.razed,Scene->StagePieces(),int(W.changes.size())));
        Expect(W.razed==47&&W.swept>(Crowd?530000:570000)&&!Scene->VolumeVisible(),TEXT("all buildings and end of effect"));
        Expect(!S->metrics.badPosition&&Scene->Missing.IsEmpty()&&SoundHealthy(),TEXT("clean scene and audio"));
        FilmEye=Hide=false;Leave();QAStage=99;
    }
}
