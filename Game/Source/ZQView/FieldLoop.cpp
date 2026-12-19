#include "FieldGame.h"
#include "FieldScene.h"
#include "FieldTitle.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"

using Pg=shore::Page;
void FFieldGame::ResolveForecast(){
    if(PendingSky<0||Remote||!InGame||S->phase==tf::Phase::Results)return;
    if(S->rules.setForecast(tf::Weather(PendingSky),PendingPace,S->tick))PendingSky=-1;
}
void FFieldGame::Tick(APlayerController& PC,float DT){
    if(!S)return;
    DT=FMath::Clamp(DT,.0001f,.25f);
    if(QA&&(AirTest()||Proof==TEXT("rides")||Proof==TEXT("patrol")||Proof==TEXT("feedback")||Proof==TEXT("wetfx")||Proof==TEXT("duskfx")))DT=tf::STEP;
    if(MakingMovie)DT=1.f/30.f;
    Clock+=DT;
    Frames=FMath::Lerp(Frames,1.f/DT,1.f-FMath::Exp(-DT*3));
    if(!NoInput)Input(PC,DT);
    if(QA)Check(DT);
    if(Chapter){FTitleStage::Tick(*this,PC,DT);ChapterFrame(PC,DT);return;}
    if(Rooms)Rooms->tick();
    Paused=InGame&&Local()&&Page!=Pg::Live&&Page!=Pg::Outfit;
    if(!Paused&&(InGame||Remote)){
        if(InGame&&Me().alive()&&!MatchAlive){
            Cmd.yaw=Me().yaw;Cmd.pitch=Me().pitch;
        }
        Accum+=DT;
        while(Accum>=tf::STEP){
            Accum-=tf::STEP;
            tf::Command One=Cmd;
            if(One.pressed&tf::Trigger)One.buttons|=tf::Fire;
            if(Remote)Remote->step(One);
            else{
                S->input[S->localId]=One;
                if(Host)Host->step();else S->update();
            }
            Cmd.pressed=0;
        }
        if(Remote){
            Remote->advance(DT);
            if(!Remote->active){
                FString Why=shore::U(tf::net::reasonString(Remote->fail));
                Leave();SetPage(Pg::Rooms);Toast(Why,5.f);return;
            }
            if(Remote->ready&&Remote->connected&&LastRound!=S->roundId)StartRound();
            // The next round may still be receiving its initial damage blocks.
            // Keep them queued until the renderer has reset the old map.
            if(InGame&&LastRound!=S->roundId)return;
        }
    }
    if(FTitleStage::Tick(*this,PC,DT))return;
    if(Page==Pg::Preview){SkyDemo();return;}
    if(!InGame){P.CoverCamera(DT);Camera=P.GetActorLocation();Facing=P.Aim;return;}
    ResolveForecast();
    Scene->Forecast();
    auto& Self=Me();
    if(S->phase==tf::Phase::Results&&Page!=Pg::Results&&Page!=Pg::Leave){
        SetPage(Pg::Results);
    }else if(S->phase!=tf::Phase::Results){
        if(Self.alive()&&!MatchAlive){
            LastSpawn=Clock;LastHp=FMath::RoundToInt(Self.hp);
            Cmd.yaw=Self.yaw;Cmd.pitch=Self.pitch;Cmd.buttons=Cmd.pressed=0;
            Zoom=Pace=Bob=Dip=0;Seat=-1;Chase=true;Scene->HandKey=-1;
            if(Page==Pg::Outfit||Page==Pg::Connecting)SetPage(Pg::Live);
            if(LastGame==Pg::Outfit)LastGame=Pg::Live;
            if(PC.PlayerCameraManager)PC.PlayerCameraManager->SetGameCameraCutThisFrame();
        }
        if(!Self.alive()&&!Self.down()){
            if(Page==Pg::Live)SetPage(Pg::Outfit);
            LastGame=Pg::Outfit;
        }
        if(Self.alive()&&Self.vehicle!=Seat){
            Seat=Self.vehicle;Chase=true;Zoom=0;ChaseRange=-1;
            if(Seat>=0){Cmd.yaw=S->vehicles[Seat].turret;Cmd.pitch=S->vehicles[Seat].tilt;IgnoreClick=true;}
            if(PC.PlayerCameraManager)PC.PlayerCameraManager->SetGameCameraCutThisFrame();
        }
        MatchAlive=Self.alive();
        if(SpawnAt>=0&&S->availableSpawn(Self,SpawnAt)!=SpawnAt)SpawnAt=-1;
    }
    View(PC,Paused?0:DT);
    if(ObservePass&&S->world.white.visible(S->tick)&&!Paused&&Page==Pg::Live){
        ObserveWeight=1.f;WhiteCamera(PC);
    }else if(WhiteAngle>=0&&(!QA||!FilmEye)){
        WhiteAngle=-1;
        if(PC.PlayerCameraManager)PC.PlayerCameraManager->SetGameCameraCutThisFrame();
    }
    if(Spot&&MakingMovie)FilmCamera(PC);
    if(QA&&(AirTest()))AirCamera(PC);
    if(QA&&Proof==TEXT("roof")&&Me().alive()){
        Camera=APromenadePawn::Site(74.375,65.875,20.5);
        Facing=FRotator(27,-83,0);
        P.SetActorLocationAndRotation(Camera,Facing);PC.SetControlRotation(Facing);P.Aim=Facing;
    }
    if(!Paused)Events(DT);
    Scene->FrameUpdate(Paused?0:DT);
    S->world.partDirty.clear();S->world.roadDirty.clear();S->world.effects.clear();
}
void FFieldGame::View(APlayerController& PC,float DT){
    using namespace shore;
    auto& Q=Me();
    if(!Q.alive()&&!Q.down()&&Page!=Pg::Results){
        P.CoverCamera(DT);Camera=P.GetActorLocation();Facing=P.Aim;return;
    }
    if(Paused||Page==Pg::Results)return;
    const bool Driving=Q.vehicle>=0;
    const auto& Pass=S->flights[Q.team];
    const bool White=S->world.white.visible(S->tick);
    if(!Q.alive()||Driving||(!White&&Pass.owner!=Q.id)){ObservePass=false;ObserveWeight=0;}
    ObserveWeight=tf::approach(ObserveWeight,ObservePass?1.f:0.f,DT*(ObservePass?2.75f:4.25f));
    const bool WantAim=Q.alive()&&(Driving?Cmd.held(tf::Zoom):Q.aim&&Q.raiseTime<=0);
    Zoom=tf::approach(Zoom,WantAim?1.f:0.f,DT*(WantAim?6.6f:9.2f));
    const float Z=Ease(Zoom);
    const float Speed=Q.vel.flat();
    Pace=tf::approach(Pace,!Driving&&Q.grounded&&P.AllowSway?FMath::Min(1.f,Speed*.16f):0.f,DT*6.5f);
    Bob+=Speed*DT*2.43f;
    const float Motion=Pace*(1.f-.87f*Z);
    Rumble=FMath::Max(0.f,Rumble-DT*2.8f);
    float Angle=Fov,FP=78;
    tf::V Body=Q.eyes();
    float Yaw=Cmd.yaw,Pitch=Cmd.pitch;
    if(Remote)Body+=Remote->visualError;
    if(!Q.alive()){
        Body=Q.p+tf::UP*.44f;
        Facing=Rot(Yaw,FMath::Clamp(Pitch,-.29f,1.18f));
        Facing.Roll=-15;Angle=81;
    }else if(Driving){
        const auto& V=S->vehicles[Q.vehicle];
        if(V.controller()==Q.id)Pitch=FMath::Clamp(Pitch,V.air()?-1.39f:-.53f,1.03f);
        if(V.jet()){
            Yaw=V.turret;
            Pitch=V.tilt;
        }
        const auto Forward=tf::forward(Yaw,Pitch);
        const bool Rotor=V.air();
        if(Chase){
            float Distance=V.jet()?18.8f:Rotor?14.1f:8.7f;
            tf::V Anchor=V.p+tf::UP*(Rotor?2.25f:2.8f);
            float Pad=Rotor?1.f-tf::smooth(.35f,12.f,V.p.y-S->world.ground(V.p)):0.f;
            auto Delta=tf::UP*((V.jet()?3.76f:Rotor?2.45f:1.42f)+Pad*10.8f)-Forward*Distance*(1.f-.42f*Pad);
            const tf::V Direction=Delta.unit();
            auto H=S->world.cast(Anchor,Direction,Delta.len());
            float Clear=FMath::Max(.2f,Scene->CameraClearance(Anchor,Direction,H.t)-.27f);
            // Compress immediately against geometry. Ease back out on the way
            // past an obstruction to avoid popping as individual trees fall.
            ChaseRange=ChaseRange<0||ChaseRange>=Clear?Clear:
                FMath::Min(Clear,ChaseRange+DT*(4.75f+4.8f*(Clear-ChaseRange)));
            Body=Anchor+Direction*ChaseRange;
            Body.y=FMath::Max(Body.y,S->world.ground(Body)+.41f);
            tf::V Focus=V.port(V.weapon!=0)+Forward*44;
            if(Pad>0)Focus=tf::mix(Focus,V.center()+Forward*4.6f,Pad);
            Facing=(Pos(Focus)-Pos(Body)).Rotation();
        }else{
            ChaseRange=-1;
            Body=V.jet()?V.p+tf::UP*2.31f+tf::forward(V.yaw,V.pitch)*2.96f:V.port(V.weapon!=0)+tf::UP*(Rotor?.35f:.19f);
            Facing=Rot(Yaw,Pitch);
        }
        Facing.Roll+=V.roll/tf::DEG*(Chase?.12f:.47f);
        Facing.Pitch+=V.recoil*.54f;
        float Expand=V.jet()?tf::sat(V.vel.flat()/72.f)*6.f:0.f;
        Angle=FMath::Lerp(Chase?float(Fov)+2.f+Expand:float(Fov)-4.f+Expand,39.f,Z);
    }else{
        const float Jolt=Motion*FMath::Sin(Bob*2.f);
        Body.y+=Jolt*.018f;
        Body+=tf::right(Yaw)*(.016f*Motion*FMath::Cos(Bob));
        Facing=Rot(Yaw+Q.sway,Pitch+Q.kick);
        Facing.Pitch+=.16f*Jolt;Facing.Roll=.5f*Motion*FMath::Sin(Bob)-Q.lean*8.5f;
        const float R=Q.launcher()?1.86f:Q.designating()?2.2f:Q.kit.magnify(Q.slot);
        float Target=FMath::RadiansToDegrees(2.f*FMath::Atan(FMath::Tan(FMath::DegreesToRadians(Fov*.5f))/R));
        Angle=FMath::Lerp(Fov+FMath::Clamp((Speed-5.2f)*1.6f,0.f,4.25f),Target,Z);
        FP=FMath::Lerp(78.f,Q.designating()?73.f:Q.launcher()?65.f:Q.slot?64.f:Q.kit.scope==0?58.f:47.f,Z);
    }
    if(ObserveWeight>0&&Pass.active()&&!White){
        // Keep the operator's eyes on the ground. The held look key only
        // turns their head; releasing it restores the player's own aim.
        float Age=FMath::Clamp(Scene->Flights[Q.team].Cursor+DT*60.f,float(S->tick-Pass.start)-1,float(S->tick-Pass.start)+3);
        auto At=Pass.ship(Age);
        float T=tf::smooth(float(Pass.dropAt(0)-1),Pass.dropAt(0)+Pass.fallTime()+1,Age);
        float Along=tf::clamp((Age-Pass.middle()-Pass.fallTime())/Pass.gap(),-6.f,6.f)*Pass.spacing();
        tf::V Aim=Pass.center+tf::forward(Pass.yaw)*Along+tf::UP*4.8f;
        if(Pass.pattern)Aim.y=Pass.center.y*(.91f-.36f*tf::smooth(Pass.dropAt(0)+Pass.fallTime(),Pass.middle()+180.f,Age));
        auto To=tf::mix(At,Aim,T);
        auto Look=(Pos(To)-Pos(Body)).Rotation();
        float Weight=Ease(ObserveWeight);
        Facing=FQuat::Slerp(Facing.Quaternion(),Look.Quaternion(),double(Weight)).Rotator();
        float Expanded=FMath::Lerp(54.f,84.f,tf::smooth(232.f,406.f,Age));
        Angle=FMath::Lerp(Angle,Expanded,Weight);
    }
    if(P.AllowSway){
        float A=Rumble*.67f+FMath::Clamp(Q.stun*.53f,0.f,1.2f);
        Facing.Pitch+=A*FMath::Sin(Clock*40.5f);
        Facing.Roll+=A*FMath::Sin(Clock*28.3f+1);
        Facing.Yaw+=A*.32f*FMath::Cos(Clock*56.f);
    }
    Camera=Pos(Body);
    P.Lens->SetRelativeLocationAndRotation(FVector::ZeroVector,FRotator::ZeroRotator);
    P.SetActorLocationAndRotation(Camera,Facing,false,nullptr,ETeleportType::TeleportPhysics);
    P.Aim=Facing;PC.SetControlRotation(Facing);P.Zoom=Angle;
    P.Lens->SetFieldOfView(Angle);P.Lens->SetFirstPersonFieldOfView(FP);
    P.Aerial=Driving||!Q.alive()||!Q.grounded;
    P.VelocityWS=Dir(Q.vel)*100;
    if(!P.Aerial)P.Distance+=Speed*DT*100;
}
void FFieldGame::Events(float DT){
    const auto& Self=Me();
    if(Self.hp<LastHp)HurtAt=Clock;
    LastHp=FMath::RoundToInt(Self.hp);
    if(Self.load>0&&ReloadAt<0){ReloadAt=Clock;Chime(1);}
    if(!Self.load&&ReloadAt>0){ReloadAt=-1;if(Self.alive())Chime(2,.72f);}
    Firing=FMath::Max(0.f,Firing-DT*13);
    if(Self.stats.points!=LastPoints){LastPoints=Self.stats.points;ScoreAt=Clock;}
    for(const auto& E:S->world.effects){
        Cue(E);
        Scene->Event(E);
        if(E.type==tf::Blast||E.type==tf::Quake){
            float Near=tf::sat(1-(E.p-Self.p).len()/FMath::Max(1.f,E.strength*5.7f));
            if(Near>0){BlastAt=Clock;Rumble=FMath::Max(Rumble,Near*1.42f);}
        }
        if(E.type==tf::FlagTaken&&E.a>=0&&E.a<tf::FLAGS){
            Alert(FString::Printf(TEXT("%s   %c"),E.b==Self.team?TEXT("占领据点"):TEXT("敌方控制"),TCHAR(65+E.a)));Chime(4,.7f);
        }
        if(E.type==tf::Destroyed&&E.b==Self.id)Alert(TEXT("摧毁载具"),180);
        if(E.a==Self.id){
            if(E.type==tf::Shot)Firing=1;
            if(E.type==tf::Hit){HitAt=Clock;Chime(3,.48f);}
            if(E.type==tf::Kill){FragAt=Clock;Alert(TEXT("击败   ")+Name(E.b));Chime(4);}
            if(E.type==tf::Revive)Alert(TEXT("救援   ")+Name(E.b));
            if(E.type==tf::Supply&&E.b==10)Alert(TEXT("空中支援已确认"));
            if(E.type==tf::Supply&&E.b==9)Alert(TEXT("载具已补给"));
            if(E.type==tf::Beacon)Alert(TEXT("已标记目标"));
        }
    }
    Alerts.RemoveAll([&](const shore::Alert& V){return Clock-V.At>3.35f;});
}
