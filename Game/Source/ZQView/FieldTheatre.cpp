#include "FieldScene.h"
#include "GameFramework/PlayerController.h"
#include "Camera/PlayerCameraManager.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "InputKeyEventArgs.h"
#include "Components/PoseableMeshComponent.h"

using Pg=shore::Page;

// Explicit title-screen screening. No spectators, sockets or saved loadout
// changes. Each edit starts a fresh local world with the real simulation.
void FFieldGame::RunChapter(int Number){
    if((InGame&&!Chapter)||Host||Remote||Number<1||Number>2)return;
    tf::Rules Demo;
    Demo.capacity=8;Demo.maxHumans=1;Demo.bots=false;Demo.map=0;Demo.party=false;
    Demo.mode=tf::Mode::Conquest;Demo.seed=184;Demo.seconds=900;
    Demo.weather=Number==1?tf::Weather::Sunset:tf::Weather::Afternoon;
    const bool Clean=Chapter&&Hide;
    S->start(Demo,0,false);Reset();S->deploy(0,{});
    Chapter=Number;InGame=FilmEye=true;Paused=Frozen=false;Hide=Clean;
    LastRound=S->roundId;PendingSky=-1;TakeAngle=-1;TheatreHelp=Clock+4.25f;
    Scene->Forecast();SetPage(Pg::Live);
    auto& Q=Me();Q.mods=tf::Shield;Q.vel={};Q.grounded=true;
    auto C=S->world.buildings[10].center;
    Q.p=S->world.stand(C-tf::Z*89.f-tf::X*6.f);
    auto Sight=C+tf::UP*46.f-Q.eyes();
    Q.yaw=Cmd.yaw=Sight.yaw();Q.pitch=Cmd.pitch=Sight.pitch();
    if(Chapter==2)S->world.setFinale(0,true);
    if(auto* PC=Cast<APlayerController>(P.GetController());PC&&PC->PlayerCameraManager)
        PC->PlayerCameraManager->SetGameCameraCutThisFrame();
}
void FFieldGame::ChapterFrame(APlayerController& PC,float DT){
    Paused=Frozen;
    if(!Frozen)Accum+=DT;
    while(Accum>=tf::STEP){
        Accum-=tf::STEP;
        const int N=S->tick+16;
        tf::Command One=Cmd;
        if(Chapter==1){
            if(N==74)One.pressed=tf::CallAir;
            if(N==180){One.pressed=tf::Trigger;One.buttons=tf::Fire;}
            if(N==221)One.pressed=tf::Primary;
        }
        S->input[0]=One;S->update();
    }
    if(Chapter==1&&S->tick>=1335)RunChapter(2);
    if(Chapter==2&&S->tick>=tf::Whiteout::END){
        Leave();return;
    }
    Scene->Forecast();
    if(Chapter==1)ClockCamera(PC);
    else{
        int Choice=TakeAngle;
        if(Choice<0){
            const int K=S->tick-tf::Whiteout::IMPACT;
            Choice=K>=118&&K<239?1:K>=239&&K<439?2:0;
        }
        WhiteCamera(PC,Choice);
    }
    if(!Frozen)Events(DT);
    Scene->FrameUpdate(Frozen?0.f:DT);
    S->world.partDirty.clear();S->world.roadDirty.clear();S->world.effects.clear();
}

namespace {
    void KeyEdge(FFieldGame& G,APlayerController* PC,int Tick,const FKey& Key,int Frames=2){
        if(G.QATime!=Tick&&G.QATime!=Tick+Frames)return;
        auto* View=G.P.GetWorld()->GetGameViewport();
        FInputKeyEventArgs E(View?View->Viewport:nullptr,FInputDeviceId::CreateFromInternalId(0),Key,
            G.QATime==Tick?IE_Pressed:IE_Released,G.QATime==Tick?1.f:0.f,false,FPlatformTime::Cycles64());
        PC->InputKey(E);
    }
}
void FFieldGame::ChapterCheck(){
    auto* PC=CastChecked<APlayerController>(P.GetController());
    const int N=QATime;
    Input(*PC,tf::STEP);
    if(N==44)Record(TEXT("01_home"),true);
    KeyEdge(*this,PC,60,EKeys::F7);
    if(N==89){
        Expect(Chapter==1&&FilmEye&&!Host&&!Remote&&InGame,TEXT("local theatre"));
        Record(TEXT("02_chapter"),true);
    }
    KeyEdge(*this,PC,151,EKeys::SpaceBar);
    if(N==160){FreezeTick=S->tick;Expect(Frozen,TEXT("pause screening"));}
    if(N==204)Expect(FreezeTick==S->tick,TEXT("frozen timeline"));
    KeyEdge(*this,PC,210,EKeys::SpaceBar);
    KeyEdge(*this,PC,310,EKeys::Tab);
    if(N==350)Expect(TakeAngle==0&&!Frozen&&S->flights[0].active(),TEXT("camera switch and real flight"));
    KeyEdge(*this,PC,420,EKeys::H);
    if(N==865){
        Expect(Hide&&Scene->StagePieces()>0&&S->metrics.payloads==56,TEXT("clean frame and burst"));
        Record(TEXT("03_tower"),true);
    }
    if(N==1340){
        Expect(S->world.razed==2&&S->world.ruins[10].gone()&&S->world.ruins[11].gone(),TEXT("clock and hall complete"));
        Record(TEXT("04_ruin"),true);
    }
    if(N==1500)Expect(Chapter==2&&S->world.white.used()&&S->world.razed==0,TEXT("next chapter, undamaged world"));
    if(N==2200){
        Expect(Chapter==2&&Scene->VolumeVisible()&&S->world.razed>0&&S->world.razed<47,TEXT("second scene advancing"));
        Record(TEXT("05_cloud"),true);
    }
    KeyEdge(*this,PC,2240,EKeys::SpaceBar);
    if(N==2247)FreezeTick=S->tick;
    KeyEdge(*this,PC,2250,EKeys::Tab);
    KeyEdge(*this,PC,2255,EKeys::Tab);
    if(N==2261){
        Expect(Frozen&&TakeAngle==1&&S->tick==FreezeTick&&Scene->VolumeVisible(),TEXT("frozen cloud reprojected"));
        Record(TEXT("05_frozen"),true);
    }
    KeyEdge(*this,PC,2264,EKeys::Tab);
    KeyEdge(*this,PC,2268,EKeys::Tab);
    KeyEdge(*this,PC,2272,EKeys::SpaceBar);
    if(N==2460){
        Expect(S->world.razed==47&&Scene->VolumeVisible()&&S->world.swept>560000,TEXT("second scene all sets"));
        Record(TEXT("05_reveal"),true);
    }
    if(N==2900)Record(TEXT("06_after"),true);
    if(N==3065)Expect(!InGame&&!Chapter&&!FilmEye&&!Hide&&Page==Pg::Home,TEXT("automatic exit"));
    KeyEdge(*this,PC,3082,EKeys::F7);
    KeyEdge(*this,PC,3115,EKeys::Two);
    if(N==3135)Expect(Chapter==2&&S->world.white.used(),TEXT("manual second chapter"));
    KeyEdge(*this,PC,3145,EKeys::One);
    if(N==3167)Expect(Chapter==1&&!S->world.white.used(),TEXT("restart restores scenery"));
    KeyEdge(*this,PC,3180,EKeys::Escape);
    if(N==3210){
        Expect(!InGame&&!Chapter&&!Host&&!Remote&&!Scene->VolumeVisible()&&!Scene->StagePieces()&&
            !Scene->Holes&&Page==Pg::Home&&!FilmEye&&!Hide,TEXT("title and assets restored"));
        Record(TEXT("07_return"),true);QAStage=99;
    }
}
void FFieldGame::SteadyCheck(){
    const int N=QATime;
    if(N==15){
        Select(shore::Local);NumSlot=1;Setup.bots=false;Setup.map=0;Setup.weather=tf::Weather::AfterRain;
        Setup.mode=tf::Mode::Conquest;Kit={};Start();Respawn();ResetKeys();P.AllowSway=true;Hide=FeedbackRoll;
    }
    if(N<19)return;
    auto* PC=CastChecked<APlayerController>(P.GetController());
    auto& Q=Me();
    if(N==19){
        Q.p=S->world.stand(S->world.buildings[10].center-tf::Z*79.f+tf::X*12.f);
        Q.vel={};Q.grounded=true;Q.mods=tf::Shield;
        auto& A=S->players[1];A.active=A.ready=A.human=true;A.team=1;A.hp=100;A.height=1.78f;
        A.p=S->world.stand(Q.p+tf::Z*3.8f+tf::X*1.52f);A.vel={};A.grounded=true;
        A.yaw=S->input[1].yaw=3.12f;A.pitch=S->input[1].pitch=-.04f;
        Cmd.yaw=Q.yaw=.12f;Cmd.pitch=Q.pitch=0;
    }
    Input(*PC,tf::STEP);
    auto& Other=Scene->Soldiers[1];
    auto* Gun=Scene->Hands[0];
    if(N==142||N==465){
        FixedPosition=Q.p;FixedView=FTransform(Facing,Camera);
        if(Gun)FixedGun=Gun->GetComponentTransform();
        if(Other.Body)FixedBone=Other.Body->GetBoneTransform(6);
        Expect(Gun&&Gun->IsVisible()&&Other.Visible&&Other.Body,TEXT("reference bone and first-person rig"));
        Record(N==142?TEXT("01_still"):TEXT("03_stop"),true);
    }
    if((N>142&&N<353)||(N>465&&N<738)){
        const bool Stable=(FixedPosition-Q.p).len2()<1.e-9f&&FixedView.Equals(FTransform(Facing,Camera),.00015)
            &&Gun&&FixedGun.Equals(Gun->GetComponentTransform(),.00015)&&Other.Body&&FixedBone.Equals(Other.Body->GetBoneTransform(6),.001);
        if(!Stable){Expect(false,TEXT("idle transform drift"));QAStage=99;return;}
    }
    if(N==340)Record(TEXT("02_still"),true);
    KeyEdge(*this,PC,360,EKeys::W,25);
    if(N==387)Expect((Q.p-FixedPosition).flat()>.5f,TEXT("movement was intentional"));
    KeyEdge(*this,PC,747,EKeys::RightMouseButton,94);
    if(N==805){Expect(Zoom>.99f&&Q.aim,TEXT("micro optic ready"));Record(TEXT("04_optic"),true);}
    if(N==935){
        Expect(!Q.aim&&!S->metrics.shots&&Zoom==0&&SoundHealthy()&&Scene->Missing.IsEmpty(),TEXT("no uncommanded input"));
        Record(TEXT("05_end"),true);Leave();QAStage=99;
    }
}
