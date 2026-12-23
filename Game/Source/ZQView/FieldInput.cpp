#include "FieldCanvas.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/PlayerController.h"
#include "Engine/World.h"
#include "HAL/PlatformApplicationMisc.h"
#include "HAL/FileManager.h"
#include "InputCoreTypes.h"
#include "UnrealClient.h"

using Pg=shore::Page;
namespace {
    FString FilterEdit(FString In,bool Ip){
        FString Out;
        for(const TCHAR C:In){
            if(Out.Len()>=(Ip?21:12))break;
            if((C>=TEXT('0')&&C<=TEXT('9'))||(Ip&&(C==TEXT(':')||C==TEXT('.')))||
               (!Ip&&(FChar::IsAlnum(C)||(C>=0x4e00&&C<0xa000)||C==TEXT('_')||C==TEXT('-'))))Out.AppendChar(C);
        }
        return Out;
    }
}
void FFieldGame::Select(int Code){
    if(!Code)return;
    if(Editing&&Code!=shore::Ip&&Code!=shore::Nick&&Code!=shore::UsePaste){
        Editing=0;if(Nickname.IsEmpty())Nickname=TEXT("北辰");
    }
    Chime(0,.55f);
    if(Page==Pg::Help&&Code>=shore::Assign&&Code<shore::Assign+29){
        Rebinding=Code-shore::Assign;NoticeTime=0;return;
    }
    if(Page==Pg::Outfit){
        if(Code==shore::ShowChart||Code==shore::ShowInspect){
            ShowKit=Code==shore::ShowInspect;ResetInspection();
            if(!ShowKit)InspectPistol=false;
            return;
        }
        if(ShowKit){
            if(Code==shore::InspectReset){ResetInspection();return;}
            if(Code==shore::InspectArea){
                if(auto* Controller=Cast<APlayerController>(P.GetController())){
                    if(auto* HUD=Cast<APromenadeHUD>(Controller->GetHUD())){DragKit=true;LastPointer=HUD->Pointer();}
                }
                return;
            }
            if(Code==shore::InspectSecondary||Code==shore::InspectPrimary){
                InspectPistol=Code==shore::InspectSecondary;KitZoom=1.;return;
            }
            if(Code>=shore::KitMain&&Code<shore::Quality)InspectPistol=Code>=shore::KitSecond&&Code<shore::KitSecond+2;
            if(Code>=shore::RoleFirst&&Code<shore::RoleFirst+4)InspectPistol=false;
        }
    }
    if(Page==Pg::Preview&&Code>=shore::Viewpoint&&Code<shore::Viewpoint+6){PreviewPoint=Code-shore::Viewpoint;return;}
    if(Code>=shore::Mode&&Code<shore::Mode+3){Setup.mode=tf::Mode(Code-shore::Mode);return;}
    if(Code>=shore::Zone&&Code<shore::Zone+3){Setup.map=Code-shore::Zone;return;}
    if(Code>=shore::Sky&&Code<shore::Sky+int(tf::Weather::Count)){
        Setup.weather=tf::Weather(Code-shore::Sky);
        SampleStart=Clock;SamplePhase=0;
        if(!InGame&&Page!=Pg::Preview)Scene->Weather(PreviewSky(),PreviewSky(),0,0);
        return;
    }
    if(Code>=shore::Size&&Code<shore::Size+5){NumSlot=Code-shore::Size;return;}
    if(Code>=shore::Time&&Code<shore::Time+6){Duration=Code-shore::Time;return;}
    if(Code>=shore::RoleFirst&&Code<shore::RoleFirst+4){
        Presets[Kit.role]=Kit;Kit=Presets[Code-shore::RoleFirst];return;
    }
    if(Code>=shore::KitMain&&Code<shore::KitMain+4){Kit.main=(Me().effect(tf::AllKits)?Kit.main/4:Kit.role)*4+Code-shore::KitMain;return;}
    if(Code>=shore::KitSecond&&Code<shore::KitSecond+2){Kit.pistol=Code-shore::KitSecond;return;}
    if(Code>=shore::KitScope&&Code<shore::KitScope+3){Kit.scope=Code-shore::KitScope;return;}
    if(Code>=shore::KitMuzzle&&Code<shore::KitMuzzle+3){Kit.muzzle=Code-shore::KitMuzzle;return;}
    if(Code>=shore::KitGrip&&Code<shore::KitGrip+3){Kit.grip=Code-shore::KitGrip;return;}
    if(Code>=shore::KitMag&&Code<shore::KitMag+3){Kit.mag=Code-shore::KitMag;return;}
    if(Code>=shore::Quality&&Code<shore::Quality+3){P.SetQuality(Code-shore::Quality);return;}
    if(Code>shore::Mouse&&Code<=shore::Mouse+9){P.LookSetting=Code-shore::Mouse;return;}
    if(Code>=shore::Volume&&Code<=shore::Volume+10){P.Volume=Code-shore::Volume;return;}
    if(Code>=shore::FOV&&Code<shore::FOV+8){Fov=75+(Code-shore::FOV)*5;return;}
    if(Code>=shore::MapSize&&Code<shore::MapSize+3){MapZoom=Code-shore::MapSize;return;}
    if(Code>=shore::Spawn&&Code<shore::Spawn+1+tf::VEHICLE_PICK+tf::BASE_VEH){
        int Index=Code-shore::Spawn-1;
        if(S->availableSpawn(Me(),Index)==Index)SpawnAt=Index;
        else Toast(TEXT("该位置正在交战或已不可用"));
        return;
    }
    if(Rooms&&Code>=shore::Room&&Code<shore::Room+int(Rooms->rows.size())){
        const auto& Row=Rooms->rows[Code-shore::Room];
        if(!Row.compatible){Toast(TEXT("版本不一致，请使用相同的游戏包"));return;}
        JoinRoom(Row.dest);return;
    }
    const bool ChoosePace=(Code>=shore::SkyPace&&Code<shore::SkyPace+3);
    if(Page==Pg::Prepare&&ChoosePace){
        if(Setup.weather>=tf::Weather::Mixed)Setup.pace=Code-shore::SkyPace;
        return;
    }
    if(Page==Pg::Tools&&!Remote){
        if((Code>=shore::LiveSky&&Code<shore::LiveSky+int(tf::Weather::Count))||ChoosePace){
            if(PendingSky<0){PendingSky=int(S->rules.weather);PendingPace=S->rules.pace;}
            if(ChoosePace)PendingPace=Code-shore::SkyPace;else PendingSky=Code-shore::LiveSky;
            if(PendingSky==int(S->rules.weather)&&PendingPace==S->rules.pace)PendingSky=-1;
            ResolveForecast();return;
        }
        if(Code>=shore::ToolSide&&Code<shore::ToolSide+4){ModsTarget=Code-shore::ToolSide;return;}
        if(Code>=shore::Order&&Code<shore::Order+tf::DRIVE_KINDS){
            if(!Me().alive()||Me().vehicle>=0){Toast(TEXT("请先步行部署"));return;}
            int Before=S->vehicleCursor;
            S->spawnVehicle(S->localId,Code-shore::Order);
            if(Before==S->vehicleCursor){Toast(TEXT("附近空间不足，请到开阔地再试"));return;}
            SetPage(Pg::Live);Toast(TEXT("载具已就位    靠近按 ")+KeyName(EKeys::F)+TEXT(" 进入"));return;
        }
        int Scope=ModsTarget==0?3+S->localId:ModsTarget==1?1+Me().team:ModsTarget==2?2-Me().team:0;
        auto& Ref=ModsTarget==2?S->players[1-Me().team]:Me();
        int Bits=Ref.mods,Speed=Ref.moveScale;
        if(Code>=shore::Mod&&Code<shore::Mod+10){
            Bits^=1<<(Code-shore::Mod);
            if(Code==shore::Mod+6&&Speed==10)Speed=15;
        }else if(Code>=shore::Velocity&&Code<shore::Velocity+6){
            Speed=(Code-shore::Velocity+1)*5;
            if(Speed==10)Bits&=~tf::Speed;else Bits|=tf::Speed;
        }else if(Code==shore::Recommend){Bits=0;Speed=10;}else {Bits=-1;}
        if(Bits>=0){
            if(Host)Host->setMods(Scope,Bits,Speed,S->localId);
            else S->modify(Scope,Bits,Speed);
            return;
        }
    }
    switch(Code){
        case shore::Confirm:case shore::Back:Back();break;
        case shore::NormalSeason:case shore::FestiveSeason:
            if(Page==Pg::Home&&!InGame&&P.Christmas!=(Code==shore::FestiveSeason)){
                if(!P.Christmas)EverydaySky=Setup.weather;
                P.SetChristmas(Code==shore::FestiveSeason);
                Setup.weather=P.Christmas?tf::Weather::Moon:EverydaySky;
                SaveSettings();
            }
            break;
        case shore::WalkCampus:P.OpenCampus();break;
        case shore::WalkNoel:if(P.Christmas)P.OpenCampus(true);break;
        case shore::Theatre:
            if(Page==Pg::Home&&!InGame)RunChapter(1);
            break;
        case shore::VisitSuite:
            if(Page==Pg::Home&&!InGame)P.OpenResidence(true);
            break;
        case shore::Local:case shore::Create:
            CreateLan=Code==shore::Create;
            if(P.Light!=PreviewSky())P.Environment(PreviewSky());
            SetPage(Pg::Prepare);break;
        case shore::Find:SetPage(Pg::Rooms);break;
        case shore::Begin:Start();break;
        case shore::PreviewWeather:
            ActivePoint=-1;SampleStart=Clock;SamplePhase=0;SetPage(Pg::Preview);break;
        case shore::NextWeather:
            if(Setup.weather>=tf::Weather::Mixed){SampleStart=Clock;++SamplePhase;}
            break;
        case shore::Bots:Setup.bots=!Setup.bots;break;
        case shore::Join:JoinRoom(tf::net::Address::parse(shore::A(Address)));break;
        case shore::Refresh:if(Rooms)SetPage(Pg::Rooms);break;
        case shore::NextAddress:
            if(Host&&Addresses.Num()>1){AddressIndex=(AddressIndex+1)%Addresses.Num();RoomAddr=Addresses[AddressIndex];}
            break;
        case shore::PrevRooms:RoomOffset=FMath::Max(0,RoomOffset-7);break;
        case shore::NextRooms:if(Rooms&&RoomOffset+7<int(Rooms->rows.size()))RoomOffset+=7;break;
        case shore::Side:LiveEdit=!LiveEdit;break;
        case shore::Options:ReturnPage=Page;SetPage(Pg::Settings);break;
        case shore::Guide:HelpFromSettings=false;ReturnPage=Page;SetPage(Pg::Help);break;
        case shore::Controls:HelpFromSettings=true;SetPage(Pg::Help);break;
        case shore::RestoreKeys:ResetKeys();SaveSettings();Toast(TEXT("已恢复默认对局按键"));break;
        case shore::About:ReturnPage=Page;SetPage(Pg::About);break;
        case shore::Exit:SetPage(Pg::Quit);break;
        case shore::ExitNow:SaveSettings();FPlatformMisc::RequestExit(false);break;
        case shore::Second:Kit.main=(Kit.main+4)%16;break;case shore::Deploy:Respawn();break;
        case shore::Resume:SetPage(LastGame);break;
        case shore::GoHome:Leave();break;
        case shore::Abandon:SetPage(Pg::Leave);break;
        case shore::Again:
            if(Host)Host->nextMatch();
            else if(!Remote){Setup.seed+=137;S->start(Setup,0,false);}
            if(!Remote)StartRound();
            break;
        case shore::Mods:
            if(!Remote){if(Page==Pg::Live||Page==Pg::Outfit)LastGame=Page;SetPage(Pg::Tools);}break;
        case shore::Invert:P.InvertLook=!P.InvertLook;break;
        case shore::Sway:P.AllowSway=!P.AllowSway;break;
        case shore::Audio:P.Ambience=!P.Ambience;break;
        case shore::Fullscreen:P.Dispatch(ZQ::Fullscreen);break;
        case shore::Nick:Editing=1;break;
        case shore::Ip:Editing=2;break;
        case shore::UsePaste:{
            FString Value;FPlatformApplicationMisc::ClipboardPaste(Value);
            bool Ip=Page==Pg::Rooms;
            if(Ip)Address=FilterEdit(Value,true);else Nickname=FilterEdit(Value,false);
            Editing=Ip?2:1;break;
        }
        case shore::UseName:FPlatformApplicationMisc::ClipboardCopy(*RoomAddr);Toast(TEXT("已复制房主的局域网地址"));break;
        case shore::Recommend:P.Volume=6;P.LookSetting=5;P.InvertLook=false;P.AllowSway=P.Ambience=true;Fov=90;P.SetQuality(1);break;
        default:break;
    }
}
void FFieldGame::Input(APlayerController& PC,float DT){
    if(!QA&&IsLive()&&FSlateApplication::IsInitialized()&&!FSlateApplication::Get().IsActive()){
        // A released key outside the window cannot drive an actor or finish a hold.
        if(!InputSuspended)PC.FlushPressedKeys();
        Cmd.drive=Cmd.strafe=0;Cmd.buttons=Cmd.pressed=0;
        IgnoreClick=InputSuspended=true;ObservePass=BigMap=Table=false;return;
    }
    const bool Restored=InputSuspended;InputSuspended=false;
    if(Page==Pg::Help&&Rebinding>=0){CaptureKey(PC);return;}
    auto Down=[&](const FKey& K){return PC.IsInputKeyDown(IsLive()?KeyFor(K):K);};
    auto Press=[&](const FKey& K){return PC.WasInputKeyJustPressed(IsLive()?KeyFor(K):K);};
    if(!Down(EKeys::LeftMouseButton))IgnoreClick=false;
    const bool Ctrl=Down(EKeys::LeftControl)||(!IsLive()&&Down(EKeys::RightControl));
    if(Chapter){
        auto Tap=[&](const FKey& K){return PC.WasInputKeyJustPressed(K);};
        if(Tap(EKeys::Escape)){Leave();return;}
        if(Tap(EKeys::One)||Tap(EKeys::Two)){RunChapter(Tap(EKeys::One)?1:2);return;}
        if(Tap(EKeys::Tab)){TakeAngle=TakeAngle==2?-1:TakeAngle+1;TheatreHelp=Clock+3.f;WhiteAngle=-1;}
        if(Tap(EKeys::SpaceBar)){Frozen=!Frozen;TheatreHelp=Clock+2.f;}
        if(Tap(EKeys::H)){Hide=!Hide;TheatreHelp=Clock+4.f;}
        if(!Tap(EKeys::F12)&&!Tap(EKeys::F11))return;
    }
    if(Press(EKeys::Escape)){Back();return;}
    if(Press(EKeys::F11)){Select(shore::Fullscreen);return;}
    if(Press(EKeys::F12)){
        FString Folder=P.PhotoFolder();
        IFileManager::Get().MakeDirectory(*Folder,true);
        FScreenshotRequest::RequestScreenshot(Folder/(TEXT("DeadAir_")+FDateTime::Now().ToString(TEXT("%Y%m%d_%H%M%S"))+TEXT(".png")),false,false);
    }
    if(Chapter)return;
    if(Press(EKeys::F1)&&InGame&&!Remote){
        if(Page==Pg::Tools){Back();return;}
        if(Page==Pg::Live||Page==Pg::Pause||Page==Pg::Outfit){Select(shore::Mods);return;}
    }
    if(!IsLive()){
        Cmd.pressed=Cmd.buttons=0;Cmd.strafe=Cmd.drive=0;
        if(Page==Pg::Outfit){
            if(Press(EKeys::I)){Select(ShowKit?shore::ShowChart:shore::ShowInspect);return;}
            if(ShowKit){
                if(!Down(EKeys::LeftMouseButton))DragKit=false;
                if(DragKit){
                    if(auto* HUD=Cast<APromenadeHUD>(PC.GetHUD())){
                        FVector2D Now=HUD->Pointer(),Delta=Now-LastPointer;
                        KitTurn.X+=Delta.X*.52;KitTurn.Y+=Delta.Y*.49;
                        LastPointer=Now;
                    }
                }
                if(Press(EKeys::MouseScrollUp))KitZoom=FMath::Min(1.92,KitZoom+.095);
                if(Press(EKeys::MouseScrollDown))KitZoom=FMath::Max(.69,KitZoom-.095);
                if(Press(EKeys::R)){ResetInspection();return;}
                KitTurn.X+=(Down(EKeys::D)-Down(EKeys::A))*DT*88;
                KitTurn.Y+=(Down(EKeys::W)-Down(EKeys::S))*DT*78;
                KitTurn.X=FMath::UnwindDegrees(KitTurn.X);
                KitTurn.Y=FMath::UnwindDegrees(KitTurn.Y);
            }
        }
        if(Press(EKeys::LeftMouseButton)){
            APromenadeHUD* HUD=Cast<APromenadeHUD>(PC.GetHUD());
            if(HUD&&HUD->DrawnPage==P.Page){
                int Code=HUD->ActionAt();
                if(Code){Select(Code);return;}
                if(Editing){Editing=0;if(Nickname.IsEmpty())Nickname=TEXT("北辰");}
            }
        }
        if(Editing){
            bool Ip=Editing==2;
            FString& Value=Ip?Address:Nickname;
            if(Ctrl&&Press(EKeys::V)){Select(shore::UsePaste);return;}
            if(Press(EKeys::Delete)||(Ctrl&&Press(EKeys::A)))Value.Empty();
            if(Press(EKeys::BackSpace)&&!Value.IsEmpty())Value.LeftChopInline(1);
            if(Press(EKeys::Enter)){
                Editing=0;
                if(Ip)Select(shore::Join);else SaveSettings();
                return;
            }
            const FKey Alpha[]={EKeys::A,EKeys::B,EKeys::C,EKeys::D,EKeys::E,EKeys::F,EKeys::G,EKeys::H,EKeys::I,EKeys::J,EKeys::K,EKeys::L,EKeys::M,EKeys::N,EKeys::O,EKeys::P,EKeys::Q,EKeys::R,EKeys::S,EKeys::T,EKeys::U,EKeys::V,EKeys::W,EKeys::X,EKeys::Y,EKeys::Z};
            const FKey Digits[]={EKeys::Zero,EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five,EKeys::Six,EKeys::Seven,EKeys::Eight,EKeys::Nine};
            const FKey Num[]={EKeys::NumPadZero,EKeys::NumPadOne,EKeys::NumPadTwo,EKeys::NumPadThree,EKeys::NumPadFour,EKeys::NumPadFive,EKeys::NumPadSix,EKeys::NumPadSeven,EKeys::NumPadEight,EKeys::NumPadNine};
            for(int I=0;I<10;++I)if(Press(Digits[I])||Press(Num[I]))Value.AppendChar(TCHAR(48+I));
            if(Ip){
                if(Press(EKeys::Period)||Press(EKeys::Decimal))Value.AppendChar(TCHAR('.'));
                if(Press(EKeys::Semicolon)||Press(EKeys::Add))Value.AppendChar(TCHAR(':'));
            }else if(!Ctrl){
                for(int I=0;I<26;++I)if(Press(Alpha[I]))Value.AppendChar(TCHAR((Down(EKeys::LeftShift)?65:97)+I));
            }
            Value=FilterEdit(Value,Ip);return;
        }
        if(Page==Pg::Home){
            if(Press(EKeys::F5)){Select(P.Christmas?shore::NormalSeason:shore::FestiveSeason);return;}
            if(Press(EKeys::F8)){Select(shore::WalkCampus);return;}
            if(P.Christmas&&Press(EKeys::K)){Select(shore::WalkNoel);return;}
            if(Press(EKeys::F6)){Select(shore::VisitSuite);return;}
            if(Press(EKeys::F7)){Select(shore::Theatre);return;}
            if(auto* HUD=Cast<APromenadeHUD>(PC.GetHUD())){
                const bool Up=Press(EKeys::Up)||Press(EKeys::W)||Press(EKeys::MouseScrollUp);
                const bool Downward=Press(EKeys::Down)||Press(EKeys::S)||Press(EKeys::MouseScrollDown);
                const bool Prev=Press(EKeys::Left)||Press(EKeys::A);
                const bool Next=Press(EKeys::Right)||Press(EKeys::D);
                int32& Focus=HUD->HomeFocus;
                if(Up||Downward||Prev||Next||Press(EKeys::Tab)){
                    constexpr int Count=UE_ARRAY_COUNT(tideui::TitleKeys);
                    if(Prev||Next)Focus=Focus>=7?(Focus==7?8:7):Focus<3?3:3+(Focus-3+(Prev?3:1))%4;
                    else Focus=(Focus+(Up?Count-1:1))%Count;
                    HUD->HomePointer=HUD->Pointer();
                    Chime(0,.16f);
                }
                if(Press(EKeys::Enter)||Press(EKeys::SpaceBar)){
                    Select(tideui::TitleKeys[Focus]);return;
                }
            }
        }
        if(Page==Pg::Prepare&&Press(EKeys::V)){Select(shore::PreviewWeather);return;}
        if(Page==Pg::Preview){
            if(Press(EKeys::Right)||Press(EKeys::D))Select(shore::Viewpoint+(PreviewPoint+1)%6);
            if(Press(EKeys::Left)||Press(EKeys::A))Select(shore::Viewpoint+(PreviewPoint+5)%6);
            if(Press(EKeys::SpaceBar)){Select(shore::NextWeather);return;}
            if(Press(EKeys::Enter)){Back();return;}
        }
        if(Page==Pg::Help&&Press(EKeys::F8)){Select(shore::RestoreKeys);return;}
        if(Press(EKeys::Enter)||Press(EKeys::SpaceBar)){
            switch(Page){
                case Pg::Home:Select(shore::Local);return;
                case Pg::Prepare:Select(shore::Begin);return;
                case Pg::Outfit:Select(shore::Deploy);return;
                case Pg::Rooms:if(Rooms&&!Rooms->rows.empty())Select(shore::Room+RoomOffset);else Select(shore::Join);return;
                case Pg::Pause:case Pg::About:case Pg::Tools:case Pg::Help:case Pg::Settings:Back();return;
                case Pg::Leave:Leave();return;
                case Pg::Quit:Select(shore::ExitNow);return;
                case Pg::Results:if(!Remote)Select(shore::Again);return;
                default:return;
            }
        }
        if(Page==Pg::Outfit){
            if(Press(EKeys::One))Select(shore::RoleFirst);
            if(Press(EKeys::Two))Select(shore::RoleFirst+1);
            if(Press(EKeys::Three))Select(shore::RoleFirst+2);
            if(Press(EKeys::Four))Select(shore::RoleFirst+3);
        }
        if(Page==Pg::Rooms){
            if(Press(EKeys::F5))Select(shore::Refresh);
            if(Press(EKeys::PageUp)||Press(EKeys::MouseScrollUp))Select(shore::PrevRooms);
            if(Press(EKeys::PageDown)||Press(EKeys::MouseScrollDown))Select(shore::NextRooms);
            if(Ctrl&&Press(EKeys::V))Select(shore::UsePaste);
        }
        return;
    }
    if(Press(EKeys::H))Hide=!Hide;
    BigMap=Down(EKeys::M);Table=Down(EKeys::Tab);
    auto& Self=Me();
    if(Press(EKeys::V)&&Self.vehicle>=0)Chase=!Chase;
    const auto& Pass=S->flights[Self.team];
    bool Watching=Pass.owner==Self.id&&S->tick-Pass.start<Pass.dropAt(tf::Sortie::COUNT-1)+tf::Sortie::FALL+381;
    ObservePass=Self.vehicle<0&&Self.alive()&&Down(EKeys::V)&&!BigMap&&!Table&&
        (Watching||S->world.white.visible(S->tick));
    if(ObservePass&&Down(EKeys::LeftMouseButton))IgnoreClick=true;
    float Dx=0,Dy=0;PC.GetInputMouseDelta(Dx,Dy);
    float K=(.052f+P.LookSetting*.017f)*tf::DEG*FMath::Lerp(1.f,.37f,Zoom);
    if(!ObservePass&&!Restored&&Clock-LastSpawn>.06f){
        Cmd.yaw+=Dx*K+(Down(EKeys::Right)-Down(EKeys::Left))*DT*1.95f;
        Cmd.pitch+=Dy*(P.InvertLook?-K:K)+(Down(EKeys::Up)-Down(EKeys::Down))*DT*1.45f;
    }
    Cmd.drive=float(Down(EKeys::W))-float(Down(EKeys::S));
    Cmd.strafe=float(Down(EKeys::D))-float(Down(EKeys::A));
    if(Self.vehicle>=0&&S->vehicles[Self.vehicle].jet()){
        const auto& Jet=S->vehicles[Self.vehicle];
        Cmd.yaw+=Cmd.strafe*DT*1.45f;
        Cmd.yaw=Jet.yaw+tf::clamp(tf::angleDelta(Jet.yaw,Cmd.yaw),-.89f,.89f);
        Cmd.pitch=tf::clamp(Cmd.pitch,-.99f,.84f);
    }
    Cmd.buttons=0;
    auto Hold=[&](uint32 B,bool On){if(On)Cmd.buttons|=B;};
    auto Edge=[&](uint32 B,const FKey& Key){if(Press(Key))Cmd.pressed|=B;};
    Hold(tf::Zoom,!ObservePass&&Down(EKeys::RightMouseButton));
    Hold(tf::Run,Down(EKeys::LeftShift));Hold(tf::Duck,Ctrl||Down(EKeys::C));
    Hold(tf::Prone,Down(EKeys::Z));Hold(tf::Jump,Down(EKeys::SpaceBar));Hold(tf::Brake,Down(EKeys::SpaceBar));
    Hold(tf::LeanLeft,Down(EKeys::Q));Hold(tf::LeanRight,Down(EKeys::E));
    Hold(tf::Utility,Down(EKeys::Four));Hold(tf::Service,Down(EKeys::R));
    if(!IgnoreClick&&!BigMap&&!Table&&!ObservePass&&ObserveWeight<.05f){
        Hold(tf::Fire,Down(EKeys::LeftMouseButton));
        Edge(tf::Trigger,EKeys::LeftMouseButton);
        if(Press(EKeys::LeftMouseButton)&&Self.vehicle<0&&!Self.carrying()&&!Self.ammo[Self.slot]&&!Self.reserve[Self.slot])Chime(7,.78f);
    }
    Edge(tf::Jump|tf::Skip,EKeys::SpaceBar);Edge(tf::Slide,EKeys::LeftControl);Edge(tf::Slide,EKeys::C);
    Edge(tf::Primary,EKeys::One);Edge(tf::Sidearm,EKeys::Two);Edge(tf::Gadget,EKeys::Three);Edge(tf::Utility,EKeys::Four);Edge(tf::CallAir,EKeys::Five);
    if(Press(EKeys::Six)){
        if(Remote)Toast(TEXT("白昼由房主启动，落下时按住观察键可跟拍"));
        else if(S->world.white.used())Toast(TEXT("本局已使用白昼"));
        else if(Self.vehicle>=0)Toast(TEXT("下车后可取出白昼终端"));
        else Cmd.pressed|=tf::CallFinale;
    }
    Edge(tf::UseKey,EKeys::F);Edge(tf::Reload,EKeys::R);Edge(tf::Grenade,EKeys::G);Edge(tf::FireMode,EKeys::B);
    Edge(tf::Seat,EKeys::X);Edge(tf::Ping,EKeys::MiddleMouseButton);
    if(Press(EKeys::MouseScrollUp)||Press(EKeys::MouseScrollDown)){
        bool Second=Self.vehicle>=0?S->vehicles[Self.vehicle].weapon!=0:Self.slot!=0;
        Cmd.pressed|=Second?tf::Primary:tf::Sidearm;
    }
    Cmd.clampInput();
}
