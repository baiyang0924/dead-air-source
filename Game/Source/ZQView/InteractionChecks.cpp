// Local, deterministic regression exercise. It sends input only to this world's controller.
#include "Promenade.h"
#include "PromenadeHUD.h"
#include "Places.h"
#include "Engine/GameViewportClient.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/World.h"
#include "InputKeyEventArgs.h"
#include "GameFramework/PlayerController.h"
#include "Misc/FileHelper.h"
#include "HAL/FileManager.h"
#include "UnrealClient.h"

bool APromenadePawn::DriveCheck()
{
    APlayerController* PC=Cast<APlayerController>(GetController());
    if(!PC)return false;
    auto* HUD=Cast<APromenadeHUD>(PC->GetHUD());
    const int E=++CheckFrame;
    auto Test=[&](bool OK,const TCHAR* Label){
        CheckLog+=FString::Printf(TEXT("%s  %s    screen=%d  xyz=%.2f %.2f %.2f\n"),OK?TEXT("PASS"):TEXT("FAIL"),Label,Page,GetActorLocation().X*.01,-GetActorLocation().Y*.01,GetActorLocation().Z*.01);
        if(!OK)Faults++;
    };
    auto Push=[&](int N,const FKey& Key,int Length=3){
        if(E!=N&&E!=N+Length)return;
        auto* GameViewport=GetWorld()->GetGameViewport();
        FInputKeyEventArgs Event(GameViewport?GameViewport->Viewport:nullptr,FInputDeviceId::CreateFromInternalId(0),Key,E==N?IE_Pressed:IE_Released,E==N?1.f:0.f,false,FPlatformTime::Cycles64());
        PC->InputKey(Event);
    };
    auto Click=[&](int N,double X,double Y,int Expected){
        if(E!=N||!HUD)return;
        FVector2D A(X,Y);int Code=0;
        for(int I=HUD->Choices.Num()-1;I>=0;I--)if(HUD->Choices[I].Has(A)){Code=HUD->Choices[I].Code;break;}
        Test(Code==Expected,*FString::Printf(TEXT("click at %.0f,%.0f found=%d expected=%d"),X,Y,Code,Expected));
        if(Code==Expected)Dispatch(Code,A);
    };
    if(E==92){
        Test(Page==3&&PC->bShowMouseCursor&&HUD&&HUD->Choices.Num()>5,TEXT("home"));
        Test(ClockHands.Num()==8,TEXT("four dials"));
    }
    Push(98,EKeys::Right);
    if(E==104)Test(HeroIndex==1,TEXT("second cover"));
    Click(107,148,614,ZQ::ShowAtlas);
    if(E==113)Test(Page==2&&AtlasTab==0,TEXT("map"));
    Push(117,EKeys::Tab);
    if(E==123)Test(Page==2&&AtlasTab==1,TEXT("map group"));
    Click(126,1311,702,ZQ::SelectPlace+18);
    if(E==133)Test(!Aerial&&Page==0&&CurrentSpot==18&&FMath::Abs(GetActorLocation().Z-671.)<20&&!PC->bShowMouseCursor,TEXT("reading room"));
    Push(136,EKeys::F);
    if(E==143)Test(Aerial,TEXT("flying"));
    Push(147,EKeys::E,23);
    if(E==169)Test(GetActorLocation().Z>689,TEXT("rise"));
    Push(173,EKeys::F);
    if(E==179)Test(!Aerial&&FMath::Abs(GetActorLocation().Z-671.)<20,TEXT("landing"));
    Push(185,EKeys::Home);
    if(E==192)Test(!Aerial&&CurrentSpot==0,TEXT("return to south gate"));
    Push(195,EKeys::W,27);
    if(E==221)Test(GetActorLocation().Y<3350,TEXT("walk north"));
    Push(226,EKeys::Escape);
    if(E==232)Test(Page==1&&PC->bShowMouseCursor,TEXT("pause"));
    Click(236,149,545,ZQ::ShowSettings);
    Click(243,945,216,ZQ::SkyChoice+2);
    if(E==249)Test(Page==4&&Light==2,TEXT("afternoon"));
    Click(250,479,262,ZQ::FollowPlace);
    Click(253,794,309,ZQ::QualityChoice);
    Click(260,1160,465,ZQ::NextLook);
    if(E==266)Test(Quality==0&&LookSetting==6,TEXT("settings"));
    Click(270,1097,135,ZQ::Back);
    if(E==276)Test(Page==1,TEXT("back to pause"));
    Push(279,EKeys::F1);
    if(E==285)Test(Page==5,TEXT("instructions"));
    Push(288,EKeys::Escape);
    Push(295,EKeys::Escape);
    if(E==301)Test(Page==0,TEXT("resume"));
    Push(305,EKeys::G);
    if(E==311)Test(Guiding&&Light==0&&GuideIndex==0,TEXT("tour"));
    Push(314,EKeys::SpaceBar);
    Push(321,EKeys::Right);
    if(E==327)Test(Guiding&&GuidePaused&&GuideIndex==1&&LegTime==0,TEXT("next while paused"));
    Push(330,EKeys::Escape);
    if(E==336)Test(!Guiding&&Light==2&&!Aerial&&GetActorLocation().Y<3350,TEXT("restore pose"));
    Push(339,EKeys::M);
    Click(345,540,428,ZQ::MapFly);
    if(E==351)Test(Aerial&&Page==0&&FMath::Abs(GetActorLocation().Z-4900.)<25,TEXT("aerial map click"));
    Push(357,EKeys::One);
    Push(365,EKeys::T);
    if(E==374)Test(CurrentSpot==1&&Light==3,TEXT("motto stone cloudy"));
    Push(379,EKeys::H);
    if(E==385)Test(Hide,TEXT("hide hud"));
    Push(388,EKeys::H);
    Push(400,EKeys::P);
    if(E==434){
        TArray<FString> Shots;
        IFileManager::Get().FindFiles(Shots,*(CapturePath/TEXT("Zhongqiao_*.png")),true,false);
        Test(!Hide&&Shots.Num()&&!FScreenshotRequest::IsScreenshotRequested(),TEXT("photo saved"));
    }
    Push(442,EKeys::Escape);
    Click(449,223,762,ZQ::Main);
    if(E==455) Test(Page==3,TEXT("home again"));
    Click(460,129,814,ZQ::Exit);
    if(E==466) Test(Page==6,TEXT("confirm exit"));
    Push(470,EKeys::Escape);
    Click(478,117,476,ZQ::Start);
    if(E==485)Test(!Aerial&&Page==0&&CurrentSpot==0,TEXT("click start"));
    if(E==487){
        Test(KeepWeather&&Light==ZQ::Overcast,TEXT("manual weather survives menu and travel"));
        Dispatch(ZQ::FollowPlace);
        Test(!KeepWeather,TEXT("follow recommended photo lighting"));
    }
    Push(491,EKeys::V);
    if(E==499)Test(Page==0&&CurrentSpot==20&&Light==1&&Aerial,TEXT("scenic next"));
    Push(503,EKeys::M);
    if(E==509)Test(Page==2&&AtlasTab==2,TEXT("scenic tab"));
    Push(514,EKeys::Tab);
    if(E==521)Test(AtlasTab==3,TEXT("life next"));
    Push(526,EKeys::Left);
    if(E==531)Test(AtlasTab==2,TEXT("atlas back"));
    Push(535,EKeys::Seven);
    if(E==542)Test(Page==0&&CurrentSpot==27&&Light==4&&Aerial,TEXT("sunset angle"));
    Push(547,EKeys::M);
    Click(554,1175,178,ZQ::MapFirst);
    if(E==560)Test(Page==2&&AtlasTab==0,TEXT("classic tab click"));
    Click(565,1467,173,ZQ::MapScenic);
    if(E==571)Test(Page==2&&AtlasTab==2,TEXT("scenic tab click"));
    Click(577,1291,324,ZQ::SelectPlace+21);
    if(E==583)Test(Page==0&&CurrentSpot==21&&Light==0&&!Aerial,TEXT("palm garden"));
    Push(588,EKeys::Home);
    if(E==594)Test(CurrentSpot==0,TEXT("home from preset"));
    Push(602,EKeys::M);
    Push(610,EKeys::Left);
    if(E==616)Test(Page==2&&AtlasTab==5,TEXT("album wrap"));
    Push(621,EKeys::Tab);
    if(E==627)Test(AtlasTab==0,TEXT("atlas cycle"));
    Click(632,1196,218,ZQ::MapLife);
    if(E==638)Test(Page==2&&AtlasTab==3,TEXT("life tab click"));
    Push(643,EKeys::Zero);
    if(E==649)Test(CurrentSpot==30&&Page==0&&!Aerial,TEXT("canteen inside"));
    Push(654,EKeys::M);
    if(E==660)Test(Page==2&&AtlasTab==3,TEXT("keep life"));
    Push(665,EKeys::Nine);
    if(E==671)Test(Page==0&&CurrentSpot==39,TEXT("life nine"));
    Push(676,EKeys::V);
    if(E==682)Test(CurrentSpot==40&&Light==0&&Aerial&&GetActorLocation().Y>4870.,TEXT("postcard long lens"));
    Push(686,EKeys::M);
    if(E==691)Test(AtlasTab==4&&Page==2,TEXT("keep focus"));
    Push(695,EKeys::Two);
    if(E==701)Test(CurrentSpot==42&&Page==0&&!Aerial,TEXT("arched classroom"));
    Push(705,EKeys::M);
    Click(710,1196,218,ZQ::MapLife);
    if(E==716)Test(AtlasTab==3&&Page==2,TEXT("go life"));
    Click(720,1334,218,ZQ::MapFocus);
    if(E==726)Test(AtlasTab==4&&Page==2,TEXT("go focus"));
    Push(730,EKeys::Four);
    if(E==736)Test(CurrentSpot==44&&Page==0&&!Aerial,TEXT("dining east"));
    Push(740,EKeys::M);
    Push(745,EKeys::Nine);
    if(E==751)Test(CurrentSpot==49&&Aerial&&Light==4,TEXT("golden light"));
    Push(756,EKeys::V);
    if(E==762)Test(CurrentSpot==50&&Aerial,TEXT("album starts"));
    Push(766,EKeys::M);
    if(E==772)Test(Page==2&&AtlasTab==5,TEXT("keep album"));
    Push(776,EKeys::Tab);
    if(E==782)Test(AtlasTab==0,TEXT("return to classic"));
    Click(786,1469,218,ZQ::MapAlbum);
    if(E==792)Test(AtlasTab==5&&Page==2,TEXT("go album"));
    Push(796,EKeys::Five);
    if(E==802)Test(Page==0&&CurrentSpot==55,TEXT("stand panorama"));
    Push(806,EKeys::M);
    Click(814,1231,702,ZQ::SelectPlace+58);
    if(E==820)Test(Page==0&&CurrentSpot==58&&Aerial&&FMath::Abs(GetActorLocation().Z-100.*ZQ::Place(58).Eye.Z)<.4,TEXT("lotus portrait at published height"));
    Push(824,EKeys::M);
    Push(830,EKeys::Nine);
    if(E==836)Test(Page==0&&CurrentSpot==59&&Aerial,TEXT("album final"));
    Push(840,EKeys::V);
    if(E==846)Test(CurrentSpot==20&&Light==1,TEXT("scenic cycle"));
    auto CheckWelcome=[&](bool Shown){
        if(WelcomePieces.Num()<9||WelcomeOn!=Shown)return false;
        for(auto& Item:WelcomePieces)
            if(!Item.IsValid()||Item->IsHidden()==Shown||Item->GetActorEnableCollision()!=Shown)return false;
        return true;
    };
    if(E==850)Test(CheckWelcome(true),TEXT("ordinary campus"));
    Push(853,EKeys::B);
    if(E==859)Test(CheckWelcome(true),TEXT("welcome display"));
    Push(863,EKeys::B);
    if(E==869)Test(CheckWelcome(true),TEXT("welcome always visible"));
    if(E==872)PlaceShortcut(41);
    if(E==878)Test(CheckWelcome(true),TEXT("avenue on arrival day"));
    Push(880,EKeys::G);
    if(E==886)Test(Guiding&&CheckWelcome(true),TEXT("guide regular opening"));
    Push(889,EKeys::G);
    if(E==895)Test(!Guiding&&CheckWelcome(true),TEXT("restore welcome display"));
    if(E==899)PlaceShortcut(50);
    if(E==905)Test(CheckWelcome(true),TEXT("welcome aerial display"));
    Push(908,EKeys::Home);
    if(E==914)Test(CheckWelcome(true)&&CurrentSpot==0,TEXT("ordinary south gate"));
    Push(918,EKeys::F2);
    Click(925,718,262,ZQ::SkyChoice+ZQ::Snow);
    if(E==932)Test(KeepWeather&&Light==ZQ::Snow&&Snowfall&&DressedSurfaces.Num()>10,TEXT("snow layers"));
    Click(934,824,262,ZQ::SkyChoice+ZQ::Moonlight);
    if(E==940)Test(Light==ZQ::Moonlight&&DressedSurfaces.IsEmpty(),TEXT("moonlight clears snow"));
    Push(944,EKeys::Escape);
    if(E==952)PlaceShortcut(41);
    if(E==957)Test(CurrentSpot==41&&Light==ZQ::Moonlight,TEXT("keep night on avenue"));
    Push(961,EKeys::T);
    if(E==967)Test(Light==ZQ::Mist,TEXT("morning mist"));
    Push(971,EKeys::T);
    if(E==977)Test(Light==ZQ::Rain&&Rainfall&&DressedSurfaces.Num()>10,TEXT("rain and puddles"));
    Push(981,EKeys::T);
    if(E==986)Test(Light==ZQ::AfterRain&&DressedSurfaces.Num()>10,TEXT("after rain"));
    Push(989,EKeys::T);
    if(E==995)Test(Light==ZQ::Clear&&DressedSurfaces.IsEmpty(),TEXT("dry after rain"));
    if(E>=1000){
        CheckLog+=FString::Printf(TEXT("Failed %d\n"),Faults);
        FFileHelper::SaveStringToFile(CheckLog,*(CapturePath/TEXT("timing.txt")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
        FFileHelper::SaveStringToFile(TEXT("ok"),*(CapturePath/TEXT("finished.txt")));
        FPlatformMisc::RequestExit(false);return true;
    }
    return false;
}

