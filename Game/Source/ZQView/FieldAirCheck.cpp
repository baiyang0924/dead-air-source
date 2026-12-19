#include "FieldScene.h"
#include "GameFramework/PlayerController.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "ProceduralMeshComponent.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "InputKeyEventArgs.h"

// Off-screen only. Drive production commands and inspect the actual frame
// components. AirCamera changes the observer, never the delivery timeline.
void FFieldGame::AirCheck(){
    if(Proof==TEXT("steady")){SteadyCheck();return;}
    if(Proof==TEXT("gallery")){ChapterCheck();return;}
    if(WhiteTest()){WhiteCheck();return;}
    if(ClockTest()){ClockCheck();return;}
    if(HomeTest()){HomeCheck();return;}
    using namespace shore;
    const int N=QATime;
    const bool Convoy=Proof==TEXT("traffic");
    auto StartFree=[&](){
        if(InGame)Leave();
        Select(shore::Local);NumSlot=4;Setup.bots=Convoy;Setup.map=0;
        Setup.mode=tf::Mode::Conquest;Setup.weather=Convoy?tf::Weather::Sunset:tf::Weather::Clear;
        Kit={};Start();
    };
    if(N==15){
        StartFree();
        if(Proof!=TEXT("flightdeck"))Respawn();
        if(Convoy){
            // Observe a normal local match, without commanding AI vehicles.
            Me().mods=tf::Shield;Hide=true;FilmEye=true;
            for(int I=0;I<240;I++){S->update();S->world.effects.clear();}
        }
    }
    if(N<=17)return;
    auto& Q=Me();
    auto ModelIs=[&](int I,const TCHAR* Name){
        auto* C=Scene->Hands[I];
        return C&&C->IsVisible()&&!C->bHiddenInGame&&C->GetStaticMesh()==Scene->Model(Name);
    };
    auto Take=[&](const TCHAR* Label){Record(Label,true);};
    auto Place=[&](float E,float North,float Yaw,float Pitch){
        Q.p=S->world.stand({E-32,0,North-256});Q.vel={};Q.grounded=true;
        Cmd.yaw=Q.yaw=Yaw*tf::DEG;Cmd.pitch=Q.pitch=Pitch*tf::DEG;
        Q.mods=tf::Shield;
    };
    if(Convoy){
        if(N==141||N==655||N==1160){
            int Air=0,Ground=0;
            for(const auto& V:S->vehicles)if(V.live()&&V.occup[0]>=0){
                if(!V.air()&&V.vel.flat()>1.f)++Ground;
                if(V.air()&&V.p.y>14.f)++Air;
            }
            Record(FString::Printf(TEXT("air%d ground%d shots%d blast%d"),Air,Ground,S->metrics.shots,S->metrics.blast));
            Expect(Air>=1&&Ground>=1,TEXT("mixed vehicle movement"));
        }
        if(((N-36)%53==0&&N<=1560)||(N>=762&&N<1017&&(N-762)%12==0))
            Record(FString::Printf(TEXT("air-%04d"),N),true);
        if(N==1570){
            Expect(S->metrics.shots>80&&S->metrics.blast>6,TEXT("active skirmish"));
            Expect(SoundHealthy()&&Scene->Missing.IsEmpty()&&!S->metrics.badPosition,TEXT("live battle assets"));
            FilmEye=false;Hide=false;Leave();QAStage=99;
        }
        return;
    }
    if(Proof==TEXT("lookout")){
        auto* PC=CastChecked<APlayerController>(P.GetController());
        Input(*PC,tf::STEP);
        auto Push=[&](int Frame,const FKey& K,int Length=3){
            if(N!=Frame&&N!=Frame+Length)return;
            auto* Port=P.GetWorld()->GetGameViewport();
            FInputKeyEventArgs Key(Port?Port->Viewport:nullptr,FInputDeviceId::CreateFromInternalId(0),K,N==Frame?IE_Pressed:IE_Released,N==Frame?1.f:0.f,false,FPlatformTime::Cycles64());
            PC->InputKey(Key);
        };
        if(N==22){ResetKeys();Place(0,70,0,-1.55f);}
        Push(58,EKeys::Five);
        if(N==101){
            Expect(Q.designating()&&ModelIs(0,TEXT("W_Pointer"))&&ModelIs(5,TEXT("W_Dial")),TEXT("keyboard 5"));
            Take(TEXT("01-north"));
        }
        Push(103,EKeys::E,60);
        if(N==173){
            Expect(Q.supportAxis>1.52f&&Q.supportAxis<1.64f&&!Q.lean,TEXT("keyboard rotate"));
            Take(TEXT("02-east"));
        }
        Push(179,EKeys::LeftMouseButton);
        if(N==218){
            Expect(S->flights[Q.team].active()&&S->metrics.calls==1,TEXT("click to confirm"));
            Take(TEXT("03-confirmed"));
        }
        Push(227,EKeys::V,594);
        if(N==292){
            Expect(ObservePass&&ObserveWeight>.99f&&Facing.Pitch>9.f&&(From(Camera)-Q.eyes()).len()<.1f,TEXT("look from ground"));
            Take(TEXT("04-approach"));
        }
        if(N==459)Take(TEXT("05-bank"));
        Push(520,EKeys::LeftMouseButton,7);
        if(N==537)Take(TEXT("06-release"));
        if(N==582)Take(TEXT("07-descent"));
        if(N==632)Take(TEXT("08-fall"));
        if(N==682)Take(TEXT("09-sweep"));
        if(N==724)Take(TEXT("10-pass"));
        if(N==804){
            Expect(S->metrics.landed==tf::Sortie::COUNT&&S->metrics.shots==0,TEXT("no firing while tracking"));
            Take(TEXT("11-plumes"));
        }
        if(N==850){
            Expect(!ObservePass&&!ObserveWeight&&FMath::Abs(Facing.Pitch+1.55f)<.7f,TEXT("return to original aim"));
            Take(TEXT("12-back"));
        }
        if(N==880){Leave();QAStage=99;}
        return;
    }
    if(Proof==TEXT("flightdeck")){
        if(N==22){
            FString Saved=WriteKeys();
            int Pos=0;Saved.FindLastChar(TEXT('|'),Pos);
            Expect(Pos>0&&ReadKeys(Saved.Left(Pos))&&KeyFor(EKeys::Five)==EKeys::Five,TEXT("migrate old control list"));
            Expect(ReadKeys(Saved),TEXT("round-trip controls"));
        }
        if(N==37)Take(TEXT("01-deploy"));
        if(N==44){Select(shore::Spawn+1+tf::VEHICLE_PICK+14);Select(shore::MapSize+2);}
        if(N==64){
            Expect(SpawnAt==tf::VEHICLE_PICK+14,TEXT("select jet"));
            Take(TEXT("02-pilot"));
        }
        if(N==75)Respawn();
        if(N==112){
            Expect(Q.vehicle==14&&Q.seat==0&&Scene->Rides[14].Pieces.Num()==3,TEXT("deployed into fighter"));
            Take(TEXT("03-pad"));
        }
        if(N>=125&&N<608){
            Cmd.drive=1.f;
            Cmd.pitch=-.135f*Ease((N-315)/62.f);
            Cmd.yaw=.71f*Ease((N-260)/93.f)-1.87f*Ease((N-398)/137.f);
        }
        if(N==189)Take(TEXT("04-launch"));
        if(N==303){
            auto& Ride=Scene->Rides[14];
            Expect(S->vehicles[14].p.y>37&&Ride.Pieces.Num()==3&&!Ride.Pieces[1]->IsVisible(),TEXT("gear stowed"));
            Take(TEXT("05-climb"));
        }
        if(N==359)Take(TEXT("06-flyby"));
        if(N==388)Chase=false;
        if(N==406)Cmd.pressed=tf::Sidearm;
        if(N==419){
            Expect(Scene->Cockpit&&Scene->Cockpit->IsVisible()&&Scene->Cockpit->GetStaticMesh()==Scene->Model(TEXT("V_Interior_Jet")),TEXT("fighter instruments"));
            Take(TEXT("07-glass"));
        }
        if(N==431)Cmd.buttons=tf::Fire;
        if(N==462)Take(TEXT("08-strafe"));
        if(N==479){Cmd.buttons=0;Chase=true;Cmd.pressed=tf::Primary;}
        if(N==530)Cmd.buttons=tf::Fire;
        if(N==546)Take(TEXT("09-rocket"));
        if(N==556)Cmd.buttons=0;
        if(N==591){
            Expect(S->vehicles[14].vel.flat()>25&&S->vehicles[14].belt<S->vehicles[14].beltCapacity()&&S->vehicles[14].shells<S->vehicles[14].shellCapacity(),TEXT("fighter pass and both weapons"));
            Take(TEXT("10-break"));
        }
        if(N>=610&&N<1420){
            int Group=(N-610)/270,T=(N-610)%270;
            int Id=Group==0?12:Group==1?13:3;
            if(T==0){
                StartFree();Select(shore::Spawn+1+tf::VEHICLE_PICK+Id);Respawn();
            }
            if(T==31){
                Expect(Q.vehicle==Id&&Q.seat==0&&Scene->Rides[Id].Pieces.Num()==3,TEXT("helicopter deployed"));
                Record(FString::Printf(TEXT("11-pad-%d"),Id),true);
            }
            if(T==41){Cmd.buttons=tf::Jump;Cmd.drive=.26f;}
            if(T>118){Cmd.yaw=-.95f*Ease((T-119)/121.f);Cmd.drive=1;}
            if(T==153)Record(FString::Printf(TEXT("12-climb-%d"),Id),true);
            if(T==198){
                Expect(S->vehicles[Id].p.y>12&&Scene->Rides[Id].Spool>.8f,TEXT("rotors under power"));
                Record(FString::Printf(TEXT("13-flight-%d"),Id),true);
            }
            if(T==222)Chase=false;
            if(T==245)Record(FString::Printf(TEXT("14-cockpit-%d"),Id),true);
        }
        if(N==1420){StartFree();Respawn();}
        if(N==1430){Place(0,80,0,-2);SetPage(shore::Page::Tools);}
        if(N==1454)Take(TEXT("15-choices"));
        if(N==1462)Select(shore::Order+int(tf::Drive::Jet));
        if(N==1482){
            Expect(S->vehicleCursor>tf::BASE_VEH&&S->vehicles[tf::BASE_VEH].jet(),TEXT("host jet dispatch"));
            Take(TEXT("16-dispatch"));
        }
        if(N==1524){
            Expect(SoundHealthy()&&!Scene->Missing.Num(),TEXT("complete fleet assets"));
            FilmEye=false;Leave();QAStage=99;
        }
        return;
    }
    if(N==21)Place(0,82,0,-3);
    if(N==42)Cmd.pressed=tf::Gadget;
    if(N==54)Cmd.pressed=tf::Trigger;
    if(N==63)Take(TEXT("01-lift"));
    if(N==92){
        Expect(Q.satchel()&&!Q.remoteOut&&!Q.raiseTime&&ModelIs(0,TEXT("W_Satchel")),TEXT("pack in hand, no early throw"));
        Take(TEXT("02-ready"));
    }
    if(N==115){Cmd.pressed=tf::Trigger;Cmd.buttons=tf::Fire;}
    if(N==132)Take(TEXT("03-throw"));
    if(N==151){
        auto* Pack=Scene->Satchels[S->localId].Shape;
        Expect(Pack&&Pack->IsVisible()&&Q.remoteOut&&!Q.remoteReady,TEXT("visible airborne pack"));
        Take(TEXT("04-arc"));
    }
    if(N==169)Take(TEXT("05-draw"));
    if(N==194){
        Expect(Q.detonator()&&Q.remoteReady&&ModelIs(0,TEXT("W_Trigger"))&&ModelIs(4,TEXT("W_Switch")),TEXT("held detonator"));
        Expect(S->metrics.detonations==0&&S->devices.size()==1,TEXT("holding does not detonate"));
        Take(TEXT("06-linked"));
    }
    if(N==202)Cmd.buttons=0;
    if(N==209)Cmd.pressed=tf::Primary;
    if(N==229){Expect(Q.remoteReady&&!Q.carrying(),TEXT("stow and keep charge"));Cmd.pressed=tf::Gadget;}
    if(N==268)Take(TEXT("07-return"));
    if(N==278)Cmd.pressed=tf::Trigger;
    if(N==294){Expect(ModelIs(1,TEXT("W_Contact")),TEXT("physical press gesture"));Take(TEXT("08-press"));}
    if(N==308){
        Expect(S->metrics.detonations==1&&!Q.remoteOut&&S->devices.empty(),TEXT("detonation by click only"));
        Take(TEXT("09-blast"));
    }
    if(N==322)Take(TEXT("10-debris"));
    if(N==348){
        StartFree();Kit.role=1;Kit.main=4;Respawn();
    }
    if(N==355)Place(0,78,0,-2.8f);
    if(N==373)Cmd.pressed=tf::Gadget;
    if(N==382){Cmd.pressed=tf::Trigger;Cmd.buttons=tf::Fire;}
    if(N==406)Take(TEXT("11-shoulder"));
    if(N==446){
        Expect(Q.launcher()&&ModelIs(0,TEXT("W_Launcher"))&&ModelIs(5,TEXT("W_TubeRing")),TEXT("launcher and sight"));
        Expect(!S->metrics.rockets&&!Scene->SeenShells,TEXT("no instant rocket"));
        Take(TEXT("12-hip"));
    }
    if(N==453)Cmd.buttons=0;
    if(N==471)Cmd.buttons=tf::Zoom;
    if(N==509)Take(TEXT("13-sights"));
    if(N==522){Cmd.pressed=tf::Trigger;Cmd.buttons=tf::Fire|tf::Zoom;}
    if(N==535)Take(TEXT("14-launch"));
    if(N==544){
        Expect(Scene->FlyingRounds==1&&Scene->Ordnance[0]->GetStaticMesh()==Scene->Model(TEXT("V_Payload")),TEXT("rocket in flight"));
        Take(TEXT("15-track"));
    }
    if(N==552)Take(TEXT("15b-wake"));
    if(N==583){
        Expect(Scene->FlyingRounds==0,TEXT("no floating projectile after impact"));
        Expect(S->metrics.rockets==1&&Q.recovery>0&&ModelIs(0,TEXT("W_Launcher"))&&ModelIs(3,TEXT("W_Refill")),TEXT("reload with spare round"));
        Take(TEXT("16-load"));
    }
    if(N==622)Take(TEXT("17-insert"));
    if(N==692){
        Expect(Q.launcher()&&!Q.recovery&&S->metrics.rockets==1,TEXT("rearmed with held trigger"));
        Take(TEXT("18-rearmed"));Cmd.buttons=0;
    }
    if(N==706)Cmd.pressed=tf::Primary;
    if(N==736)Place(0,82,0,-2.43f);
    if(N==752)Cmd.pressed=tf::CallAir;
    if(N==792)Cmd.buttons=tf::LeanRight;
    if(N==805)Take(TEXT("19-paint"));
    if(N==852)Cmd.buttons=0;
    if(N==860){
        Expect(Q.designating()&&Q.supportAxis>1.49f&&ModelIs(0,TEXT("W_Pointer"))&&ModelIs(5,TEXT("W_Dial")),TEXT("rotate support axis"));
        Take(TEXT("20-line"));
    }
    if(N==874)Cmd.pressed=tf::Trigger;
    if(N==905){
        Expect(S->flights[0].active()&&S->metrics.calls==1&&Scene->Flights[0].Hull&&Scene->Flights[0].Hull->IsVisible(),TEXT("actual bomber"));
        Take(TEXT("21-accepted"));
    }
    if(N==928){BigMap=true;Take(TEXT("22-chart"));}
    if(N==935){BigMap=false;FilmEye=true;Hide=true;}
    if(N==990)Take(TEXT("23-approach"));
    if(N==1097)Take(TEXT("24-underside"));
    if(N==1187)Take(TEXT("25-door"));
    if(N==1220)Take(TEXT("26-release"));
    if(N==1260)Take(TEXT("27-wakes"));
    if(N==1315){
        int Shown=0;for(auto* Pod:Scene->Flights[0].Payload)Shown+=Pod&&Pod->IsVisible();
        Expect(Shown>=17&&Scene->WakeLines.Mesh&&Scene->WakeLines.Mesh->IsVisible(),TEXT("distinct descending models and trails"));
        Take(TEXT("28-falling"));
    }
    if(N==1348)Take(TEXT("29-start"));
    if(N==1386)Take(TEXT("30-sweep"));
    if(N==1426)Take(TEXT("31-rolling"));
    if(N==1472)Take(TEXT("32-fire"));
    if(N==1540)Take(TEXT("33-after"));
    if(N==1620){
        Expect(S->metrics.payloads==tf::Sortie::COUNT&&S->metrics.landed==S->metrics.payloads,TEXT("complete impact sequence"));
        Expect(Scene->Missing.IsEmpty()&&SoundHealthy(),TEXT("props and audio"));
        Take(TEXT("34-egress"));
    }
    if(N==1660){
        Expect(Scene->NextMark>=10,TEXT("ground scorch marks"));
        FilmEye=false;Hide=false;
    }
    if(N==1670)Cmd.pressed=tf::CallAir;
    if(N==1724){
        Cmd.pressed=tf::Trigger;Take(TEXT("35-wait"));
    }
    if(N==1750){
        Cmd.pressed=tf::Primary;
        Q.p=S->flights[Q.team].center-tf::forward(Cmd.yaw)*14.f;
        Q.p.y=S->world.ground(Q.p);
        Cmd.pitch=-11.f*tf::DEG;
    }
    if(N==1825)Take(TEXT("36-ground"));
    if(N==1870){
        Expect(!S->flights[0].active()&&S->metrics.calls==1&&Scene->Flights[0].Hull&&!Scene->Flights[0].Hull->IsVisible(),TEXT("cleanup and cooldown"));
        Leave();QAStage=99;
    }
}

void FFieldGame::AirCamera(APlayerController& PC){
    if(Proof==TEXT("steady")||Proof==TEXT("gallery"))return;
    if(WhiteTest()){if(FilmEye)WhiteCamera(PC,Proof==TEXT("fallout")?1:Proof==TEXT("ash")?2:0);return;}
    if(ClockTest()){ClockCamera(PC);return;}
    if(HomeTest()){HomeCamera(PC);return;}
    if(!InGame||!Me().alive())return;
    const int N=QATime;
    auto Set=[&](tf::V Eye,tf::V Focus,float Angle,float Bank=0.f){
        Camera=shore::Pos(Eye);Facing=(shore::Pos(Focus)-Camera).Rotation();Facing.Roll=Bank;
        P.SetActorLocationAndRotation(Camera,Facing);PC.SetControlRotation(Facing);P.Aim=Facing;
        P.Zoom=Angle;P.Lens->SetFieldOfView(Angle);
    };
    if(Proof==TEXT("traffic")){
        const auto& Rides=S->vehicles;
        const auto Up=tf::UP;
        auto Track=[&](int Id,float Angle,float Long,float Cross,float Alt,float Lead,float Fov,float Roll){
            auto Forward=tf::forward(Angle),Side=tf::right(Angle);
            const auto At=Rides[Id].p;
            Set(At+Forward*Long+Side*Cross+Up*Alt,At+Forward*Lead+Up*1.38f,Fov,Roll);
        };
        auto EaseCut=[&](int Start,int End){
            if(N==Start&&PC.PlayerCameraManager)PC.PlayerCameraManager->SetGameCameraCutThisFrame();
            return shore::Ease(float(N-Start)/(End-Start));
        };
        if(N<262){
            float T=EaseCut(15,262);
            Track(6,-2.36f,19.f-T*9.f,-9.f+4.f*T,13.f-9.f*T,-6.f+4.f*T,53.f,2.f-4.f*T);
        }else if(N<458){
            float T=EaseCut(262,458);
            Track(16,-2.25f,13.f-31.f*T,-18.f,4.f+7.f*T,0,55,1.f-5.f*T);
        }else if(N<655){
            float T=EaseCut(458,655);
            Track(15,Rides[15].yaw,-16.f+T*4.f,11.f-T*13.f,7.f-3.f*T,1.8f,55.f,4.f-T*7.f);
        }else if(N<756){
            float T=EaseCut(655,846);
            Track(19,2.78f,19.f-T*36.f,17.f-3.f*T,1.5f+T*8.f,0,54.f,-5.f+T*8.f);
        }else if(N<913){
            float T=EaseCut(756,913);
            Track(16,-2.13f,-15.5f,-13.f+T*15.f,7.7f+T*2.4f,5.2f,61,-3.f+T*6.f);
        }else if(N<1091){
            float T=EaseCut(913,1091);
            Track(15,0.f,-14.f-4.f*T,16.f+20.f*T,11.f+14.f*T,1.5f,57.f,3.f-T*9.f);
        }else if(N<1236){
            float T=EaseCut(1091,1236);
            Track(19,Rides[19].yaw,-15.4f,7.f+T*3.f,5.f-T*3.f,1.f,52.f,2.f+T*6.f);
        }else if(N<1369){
            float T=EaseCut(1236,1369);
            Track(7,-3.12f,3.3f+T*9.f,8.f-T*3.f,8.f-4.f*T,0,60,1.f-T*3.f);
        }else{
            float T=EaseCut(1369,1570);
            Track(19,2.92f,-19.f-12.f*T,-10.f-12.f*T,8.f+T*12.f,1.f,52.f,4.f-8.f*T);
        }
        return;
    }
    if(Proof==TEXT("flightdeck")){
        bool Exterior=N>=610&&N<1420&&(N-610)%270>=152&&(N-610)%270<222;
        if(Exterior&&Me().vehicle>=0){
            auto& Ride=S->vehicles[Me().vehicle];
            float T=float((N-610)%270-152)/70.f;
            auto Forward=tf::forward(Ride.yaw),Side=tf::right(Ride.yaw);
            Hide=true;
            Set(Ride.p-Side*(15.4f-T*3)-Forward*(4.f+T*8.f)+tf::UP*(6.f-4.f*T),Ride.p+tf::UP*1.31f,53.f,-2.f);
        }else if(Hide)Hide=false;
        return;
    }
    auto& F=S->flights[0];
    if(!FilmEye||!F.active())return;
    float Age=float(S->tick-F.start);
    auto Ship=F.ship(Age);
    const auto Forward=tf::forward(F.yaw),Side=tf::right(F.yaw),Up=tf::UP;
    if(N<1075){
        float T=shore::Ease((N-930)/150.f);
        Set(Ship+Forward*(46.f-17*T)+Side*(-33.f-15*T)+Up*(18.f-5*T),Ship,45.f,-5.f+T*6.f);
    }else if(N<1166){
        float T=(N-1075)/91.f;
        Set(Ship+Forward*(32.f-48.f*T)+Side*13.f-Up*(19.f+T*3.f),Ship-Up*1.8f,78.f,-7.f);
    }else if(N<1243){
        float T=(N-1166)/77.f;
        Set(Ship-Forward*(6.f+T*7.f)-Side*14.f-Up*(14.6f+T*2.f),Ship-Forward*4.5f-Up*(2.5f+3.7f*T),66.f,5.f-T*12.f);
    }else if(N<1327){
        float T=(N-1243)/84.f;
        Set(Ship-Forward*(16+T*19.f)-Side*(52+T*39.f)+Up*(9.f-T*13.f),Ship-Forward*(10.f+T*21.f)-Up*(5.f+T*27.f),68.f,4.f-T*9.f);
    }else if(N<1451){
        float T=(N-1327)/124.f;
        Set(F.center+Forward*(34.f+T*10.f)+Side*(44.f-T*11.f)+Up*(68.f-24.f*T),
            F.center+Forward*(-26.f+42.f*T)+Up*(20.f-13.f*T),62.f,-1.2f+T*3.f);
    }else if(N<1585){
        float T=(N-1451)/134.f;
        Set(F.center+Forward*(-39.f+T*36.f)+Side*(49.f-T*17.f)+Up*34.f,
            F.center+Forward*(7.f+26.f*T)+Up*(8.f+T*8.f),53.f,2.f-T*2.f);
    }else{
        Set(Ship-Forward*36.f-Side*27.f+Up*13.f,Ship+Forward*4.f,51.f,3.f);
    }
}
