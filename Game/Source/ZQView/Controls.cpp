#include "Promenade.h"
#include "NoelCampus.h"
#include "FieldGame.h"
#include "ResidenceScene.h"
#include "PromenadeHUD.h"
#include "Places.h"
#include "Route.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/GameUserSettings.h"
#include "HAL/PlatformProcess.h"
#include "HAL/FileManager.h"
#include "HAL/IConsoleManager.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/Paths.h"
#include "Misc/FileHelper.h"
#include "InputCoreTypes.h"
#include "CollisionQueryParams.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Camera/CameraComponent.h"

namespace ZQ
{
    static const TCHAR* Settings=TEXT("Zhongqiao.Promenade");
    static const FKey Keys[]={EKeys::Zero,EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five,EKeys::Six,EKeys::Seven,EKeys::Eight,EKeys::Nine};
}
void APromenadePawn::ReadPreferences()
{
    if(!GConfig)return;
    auto Read=[&](const TCHAR* K,int32& V,int Lo,int Hi){
        int32 N=V;
        if(GConfig->GetInt(ZQ::Settings,K,N,GGameUserSettingsIni))V=FMath::Clamp(N,Lo,Hi);
    };
    Read(TEXT("Resolution"),Quality,0,2);
    Read(TEXT("Mouse"),LookSetting,1,9);
    Read(TEXT("Sound"),Volume,0,10);
    GConfig->GetBool(ZQ::Settings,TEXT("Reverse"),InvertLook,GGameUserSettingsIni);
    GConfig->GetBool(ZQ::Settings,TEXT("Sway"),AllowSway,GGameUserSettingsIni);
    GConfig->GetBool(ZQ::Settings,TEXT("Ambience"),Ambience,GGameUserSettingsIni);
}
void APromenadePawn::SavePreferences()
{
    if(!GConfig||IsSurveying())return;
    GConfig->SetInt(ZQ::Settings,TEXT("Resolution"),Quality,GGameUserSettingsIni);
    GConfig->SetInt(ZQ::Settings,TEXT("Mouse"),LookSetting,GGameUserSettingsIni);
    GConfig->SetInt(ZQ::Settings,TEXT("Sound"),Volume,GGameUserSettingsIni);
    GConfig->SetBool(ZQ::Settings,TEXT("Reverse"),InvertLook,GGameUserSettingsIni);
    GConfig->SetBool(ZQ::Settings,TEXT("Sway"),AllowSway,GGameUserSettingsIni);
    GConfig->SetBool(ZQ::Settings,TEXT("Ambience"),Ambience,GGameUserSettingsIni);
    GConfig->Flush(false,GGameUserSettingsIni);
}
void APromenadePawn::SetQuality(int32 InQuality)
{
    Quality=FMath::Clamp(InQuality,0,2);
    const float Percent[]={65.f,82.f,100.f};
    if(auto* C=IConsoleManager::Get().FindConsoleVariable(TEXT("r.ScreenPercentage")))
        C->Set(Percent[Quality],ECVF_SetByCode);
}
void APromenadePawn::ApplyPreferences(bool Initial)
{
    SetQuality(Quality);
    if(!Initial)SavePreferences();
}
void APromenadePawn::Toast(const FString& Value,float Seconds)
{
    Notice=Value;
    NoticeUntil=Age+Seconds;
}
FString APromenadePawn::PhotoFolder() const
{
    return FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Photos"));
}
FString APromenadePawn::LocationName() const
{
    const auto Pos=Local(GetActorLocation());
    if(Christmas&&Noel){
        const FString Label=Noel->TrailLabel();
        if(!Label.IsEmpty())return Label;
    }
    if(CurrentSpot>=0&&(PlaceOrigin-GetActorLocation()).Size2D()<520.)return ZQ::Place(CurrentSpot).Title;
    if(Pos.X>118.7&&Pos.X<144.21&&Pos.Y>83.52&&Pos.Y<100.131&&Pos.Z>4.33&&Pos.Z<8.23)return TEXT("公共教室");
    if(Pos.X>214.3&&Pos.X<228.56&&Pos.Y>223.2&&Pos.Y<239.82&&Pos.Z>5.04&&Pos.Z<8.48)return TEXT("共享阅读角");
    if(Pos.X>295.83&&Pos.X<335.9&&Pos.Y>206.14&&Pos.Y<230.61&&Pos.Z<5.28)return TEXT("悦活餐厅");
    if(Pos.X<-247&&Pos.X>-342&&Pos.Y>78&&Pos.Y<198&&FMath::Abs((Pos.X+317.92)*.848+(Pos.Y-161.83)*.53-13.5)<9.)return TEXT("西门小吃街");
    if(Pos.Z>70)return TEXT("校园上空");
    if(Pos.Y<9&&FMath::Abs(Pos.X)<72)return TEXT("南门");
    if(Pos.Y<17)return TEXT("漕廊公路");
    if(Pos.Y>250&&Pos.Y<406&&Pos.X>=-112&&Pos.X<-13)return TEXT("运动场");
    if(Pos.Y>250&&Pos.Y<413&&Pos.X>=-13&&Pos.X<71)return TEXT("球场");
    if(Pos.Y>280&&Pos.Y<415&&Pos.X>=71&&Pos.X<=145)return TEXT("体育馆");
    if(Pos.X>=127&&Pos.X<=247&&Pos.Y>183&&Pos.Y<276)return TEXT("图书馆");
    if(Pos.X>143&&Pos.X<250&&Pos.Y>=107&&Pos.Y<=182)return TEXT("东区花园");
    if(Pos.X>=-66&&Pos.X<=66&&Pos.Y>=181&&Pos.Y<=246)return TEXT("图文楼");
    if(FMath::Abs(Pos.X)<18&&Pos.Y>9&&Pos.Y<181)return TEXT("大草坪");
    if(FMath::Abs(Pos.X)<28&&Pos.Y>9&&Pos.Y<181)return TEXT("林荫道");
    if(Pos.X<-276&&Pos.Y>99&&Pos.Y<146)return TEXT("西门");
    if(Pos.X<-98&&Pos.X>-134&&Pos.Y<273)return TEXT("柳岸");
    if(Pos.X>249.1&&Pos.X<286.4&&Pos.Y>203.1&&Pos.Y<252.4)return TEXT("下沉庭院");
    if(Pos.X>=286.4&&Pos.X<355&&Pos.Y>185.1&&Pos.Y<256.2)return TEXT("悦活生活广场");
    if(Pos.X>152&&Pos.X<200&&Pos.Y>394&&Pos.Y<431)return TEXT("北园看台");
    if(Pos.X>149&&Pos.X<252&&Pos.Y>=282&&Pos.Y<395)return TEXT("景观湖");
    if(Pos.X>-233.1&&Pos.X<-133.3&&Pos.Y>243&&Pos.Y<297)return TEXT("第一食堂");
    if(Pos.X<-308.8&&Pos.Y>210&&Pos.Y<279)return TEXT("国际交流中心");
    if(Pos.Y>419)return TEXT("北区");
    if(Pos.Y>=275&&Pos.X>149)return TEXT("东区公寓");
    if(Pos.X<-120)return TEXT("校园西区");
    if(Pos.X>290)return TEXT("东侧教学区");
    if(Pos.Y<130&&Pos.X>=150&&Pos.X<237)return TEXT("教学广场");
    return TEXT("教学区");
}
void APromenadePawn::ChangeScreen(int32 NewPage)
{
    LastPage=Page;
    if(NewPage>=2&&Page<=1)OriginPage=Page;
    if(Page==ZQ::Title)OriginPage=ZQ::Title;
    Page=NewPage;ModeAge=0;
    if(Page==ZQ::Explore){OriginPage=0;HintUntil=Age+7.6f;}
    if(Page==ZQ::Title){TitleAge=0;OriginPage=ZQ::Title;CoverCamera(0.f);}
    if(Page==ZQ::Atlas)AtlasTab=FMath::Clamp(CurrentSpot/10,0,(ZQ::Count()-1)/10);
    PauseView(Page!=0);
}
void APromenadePawn::Return()
{
    if(Guiding){EndGuide();return;}
    switch(Page){
        case ZQ::Title:ChangeScreen(ZQ::Quit);break;
        case ZQ::Quit:ChangeScreen(LastPage==ZQ::Title?ZQ::Title:ZQ::Pause);break;
        case ZQ::Explore:ChangeScreen(ZQ::Pause);break;
        case ZQ::Pause:ChangeScreen(0);break;
        default:ChangeScreen(OriginPage);break;
    }
}
void APromenadePawn::ShowHelp(){ ChangeScreen(ZQ::Help); }
void APromenadePawn::PlaceShortcut(int32 Id)
{
    if(Guiding)EndGuide(false);
    ChangeScreen(ZQ::Explore);
    Travel(Id);
    if(const int32 Sky=ZQ::PhotoSky(Id);!KeepWeather&&Sky>=0&&Sky!=Light)Environment(Sky);
    Hide=false; NoticeUntil=0;
}
void APromenadePawn::SelectWeather(int32 Preset)
{
    KeepWeather=true;
    if(Guiding)RestoreSky=Preset;
    if(Preset!=Light)Environment(Preset);
    if(!Menu)Toast(FString::Printf(TEXT("天气    %s"),ZQ::LightName(Light)));
}
void APromenadePawn::ToggleFlight()
{
    VelocityWS=FVector::ZeroVector;
    Lens->SetRelativeLocation(FVector::ZeroVector);
    if(!Aerial){
        LastCheckpoint=GetActorLocation();Aerial=true;
        Toast(TEXT("自由飞行    E 上升    Q 下降"));HintUntil=Age+6;
        return;
    }
    FCollisionQueryParams Params(SCENE_QUERY_STAT(ZQLanding),true,this);
    UWorld* W=GetWorld();
    const FVector P=GetActorLocation(),Up=FVector::UpVector;
    FVector Landing=LastCheckpoint;
    bool Found=false;
    // Project onto the nearest accessible tier. Reject parapets, water, and tall roofs.
    for(int Radius:{0,120,245,450,800,1250,1800,2450,3100,4000,5100}){
        const int Steps=Radius?20:1;
        for(int K=0;K<Steps;K++){
            auto Spot=P+FRotator(0,Aim.Yaw+360.*K/Steps,0).Vector()*Radius;
            if(Spot.X<-38990.||Spot.X>54990.||Spot.Y<-60990.||Spot.Y>6190.)continue;
            FHitResult Floor;
            if(!W->LineTraceSingleByChannel(Floor,Spot+Up*16.,FVector(Spot.X,Spot.Y,LowerPlaza(Spot)?-366.:-130.),ECC_Visibility,Params))continue;
            if(Floor.ImpactNormal.Z<.72||Floor.ImpactPoint.Z<(LowerPlaza(Spot)?-352.:-28.)||Floor.ImpactPoint.Z>542.)continue;
            FVector Eye=Floor.ImpactPoint+Up*167.;
            if(InPool(Eye))continue;
            if(W->OverlapBlockingTestByChannel(Eye-Up*60.,FQuat::Identity,ECC_Visibility,FCollisionShape::MakeCapsule(31.f,77.f),Params))continue;
            Landing=Eye;Found=true;
            break;
        }
        if(Found)break;
    }
    Aim.Pitch=FMath::Clamp(Aim.Pitch,-21.,28.);
    GoTo(Landing,Landing+Aim.Vector()*1200.,FMath::Clamp(TargetZoom,53.f,91.f),false);
    LastCheckpoint=Landing;
    Toast(Found?TEXT("步行模式"):TEXT("已回到上一个步行位置"));
    HintUntil=Age+5.f;
}
void APromenadePawn::Dispatch(int32 Id,FVector2D Cursor)
{
    if(!Id)return;
    if(Id>=ZQ::HeroChoice&&Id<ZQ::HeroChoice+3){
        HeroIndex=Id-ZQ::HeroChoice;TitleAge=0;CoverCamera(0);return;
    }
    if(Id>=ZQ::SelectPlace&&Id<ZQ::SelectPlace+ZQ::Count()){PlaceShortcut(Id-ZQ::SelectPlace);return;}
    if(Id>=ZQ::SkyChoice&&Id<ZQ::SkyChoice+ZQ::WeatherCount){SelectWeather(Id-ZQ::SkyChoice);return;}
    if(Id>=ZQ::QualityChoice&&Id<ZQ::QualityChoice+3){Quality=Id-ZQ::QualityChoice;ApplyPreferences();return;}
    switch(Id){
        case ZQ::Start:
            if(Page==ZQ::Title)PlaceShortcut(0);else ChangeScreen(0);
            return;
        case ZQ::Back:Return();return;
        case ZQ::ShowAtlas:ChangeScreen(ZQ::Atlas);return;
        case ZQ::ShowSettings:ChangeScreen(ZQ::Options);return;
        case ZQ::ShowHelp:ShowHelp();return;
        case ZQ::Main:
            if(EnteredResidence||EnteredCampus){OpenResidence(false);return;}
            Hide=false;ChangeScreen(ZQ::Title);return;
        case ZQ::Guide:StartGuide();return;
        case ZQ::Exit:ChangeScreen(ZQ::Quit);return;
        case ZQ::ExitNow:
            if(!IsSurveying())UKismetSystemLibrary::QuitGame(this,Cast<APlayerController>(GetController()),EQuitPreference::Quit,false);
            return;
        case ZQ::TakePhoto:ChangeScreen(0);Photo();return;
        case ZQ::Album:{
            if(IsSurveying())return;
            const FString Path=PhotoFolder();
            IFileManager::Get().MakeDirectory(*Path,true);
            FPlatformProcess::ExploreFolder(*Path);
            return;
        }
        case ZQ::FollowPlace:
            KeepWeather=!KeepWeather;
            if(const int32 Sky=ZQ::PhotoSky(CurrentSpot);!KeepWeather&&Sky>=0&&Sky!=Light)Environment(Sky);
            return;
        case ZQ::PrevSky:SelectWeather((Light+ZQ::WeatherCount-1)%ZQ::WeatherCount);return;
        case ZQ::NextSky:SelectWeather((Light+1)%ZQ::WeatherCount);return;
        case ZQ::MapFirst:AtlasTab=0;return;
        case ZQ::MapNext:AtlasTab=1;return;
        case ZQ::MapScenic:AtlasTab=2;return;
        case ZQ::MapLife:AtlasTab=3;return;
        case ZQ::MapFocus:AtlasTab=4;return;
        case ZQ::MapAlbum:AtlasTab=5;return;
        case ZQ::MapFly:{
            auto* PC=Cast<APlayerController>(GetController());
            auto* HUD=PC?Cast<APromenadeHUD>(PC->GetHUD()):nullptr;
            if(!HUD)return;
            const auto Point=HUD->DesignToMap(Cursor);
            const double X=FMath::Clamp(Point.X,-390.,550.),Y=FMath::Clamp(Point.Y,-62.,610.);
            ChangeScreen(0);
            FrameCamera(FVector(X,FMath::Max(-62.,Y-26.),49.),FVector(X,Y+3.,4.),75.f,true);
            CurrentSpot=-1;Hide=false;
            Toast(TEXT("俯瞰所选位置    按 F 步行"));
            return;
        }
        case ZQ::NextLook:LookSetting=FMath::Min(9,LookSetting+1);break;
        case ZQ::PrevLook:LookSetting=FMath::Max(1,LookSetting-1);break;
        case ZQ::LookReset:LookSetting=5;AllowSway=true;InvertLook=false;break;
        case ZQ::Invert:InvertLook=!InvertLook;break;
        case ZQ::Sway:AllowSway=!AllowSway;break;
        case ZQ::Audio:Ambience=!Ambience;break;
        case ZQ::QualityDown:Quality=FMath::Max(0,Quality-1);break;
        case ZQ::QualityUp:Quality=FMath::Min(2,Quality+1);break;
        case ZQ::VolumeDown:Volume=FMath::Max(0,Volume-1);break;
        case ZQ::VolumeUp:Volume=FMath::Min(10,Volume+1);break;
        case ZQ::Fullscreen:{
            if(IsSurveying())return;
            if(auto* G=UGameUserSettings::GetGameUserSettings()){
                const bool Full=G->GetFullscreenMode()!=EWindowMode::Windowed;
                const FIntPoint Screen=G->GetDesktopResolution();
                if(Screen.X<320||Screen.Y<240)return;
                G->SetFullscreenMode(Full?EWindowMode::Windowed:EWindowMode::WindowedFullscreen);
                G->SetScreenResolution(Full?FIntPoint(FMath::Min(1760,int(Screen.X*.85)),FMath::Min(990,int(Screen.Y*.85))):Screen);
                G->ApplyResolutionSettings(false);
                G->ConfirmVideoMode();G->SaveSettings();
            }
            return;
        }
        default:return;
    }
    ApplyPreferences();
}


void APromenadePawn::Tick(float DT)
{
    Super::Tick(DT);
    Age+=DT;ModeAge+=DT;
    if(LightingRefresh>0){
        --LightingRefresh;
        if(PreviousLuminance>0.f)SetSkyBias();
        if(!LightingRefresh)RefreshIllumination(false);
    }
    if(auto* Sky=Dome.Get()) Sky->SetActorLocation(GetActorLocation());
    if(Age>WhenClock)SetTimepieces();
    if(Noel&&!Noel->Cues.IsEmpty()&&Noel->Take())return;
    if(Christmas&&Noel)Noel->Tick();
    if(!Tide&&Residence)Residence->Update(DT,GetActorLocation());
    if(Survey(DT))return;
    if(!Tide)PumpAudio();
    auto* PC=Cast<APlayerController>(GetController());
    if(!PC)return;
    if(!InputReady){
        PauseView(Menu);InputReady=true;
    }
    if(HolidayTravel)CheckHolidayTravel(*PC);
    if(Tide){
        if(CheckingPortal&&++PortalFrame==60){
            const FString Out=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("SuiteCheck"));
            IFileManager::Get().MakeDirectory(*Out,true);
            FScreenshotRequest::RequestScreenshot(Out/(ReturningHome?TEXT("home.png"):TEXT("start.png")),false,false);
        }
        if(CheckingPortal&&PortalFrame==80){
            if(ReturningHome){
                const FString Out=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("SuiteCheck/portal.txt"));
                FFileHelper::SaveStringToFile(Tide->Page==shore::Page::Home&&!Tide->InGame?TEXT("PASS"):TEXT("FAILED"),*Out);
                FPlatformMisc::RequestExit(false);
            }else Tide->Select(shore::VisitSuite);
            return;
        }
        Tide->Tick(*PC,DT);
        if(Tide->TakeSample)Tide->CaptureMix();
        else if(!Tide->MakingMovie)PumpAudio();
        return;
    }
    if(Residence&&Residence->Trial>=0&&Residence->CheckWalk())return;
    if(!LastPhoto.IsEmpty()&&Age>PhotoUntil&&!FScreenshotRequest::IsScreenshotRequested()){
        if(IFileManager::Get().FileSize(*LastPhoto)>0){
            Toast(TEXT("照片已保存    可在暂停菜单打开相册"),3.1f);LastPhoto.Reset();
        }else if(Age>Reach){Toast(TEXT("未能保存照片，请检查磁盘空间")); LastPhoto.Reset();}
    }
    auto Press=[&](const FKey& K){return PC->WasInputKeyJustPressed(K);};
    if((EnteredResidence||EnteredCampus)&&Press(EKeys::F10)){OpenResidence(false);return;}
    if(Christmas&&!Page&&Noel){
        if(Press(EKeys::K)){Noel->TrailStep(PC->IsInputKeyDown(EKeys::LeftShift)?-1:1);return;}
        if(Noel->RideInput(*PC,DT))return;
        if(!Guiding&&(Press(EKeys::Left)||Press(EKeys::Right))){
            Noel->TrailStep(Press(EKeys::Left)?-1:1);return;
        }
    }
    if(Christmas&&!Page&&Noel&&Residence&&Press(EKeys::F6)&&
        !PC->IsInputKeyDown(EKeys::LeftControl)&&!PC->IsInputKeyDown(EKeys::RightControl)&&
        !PC->IsInputKeyDown(EKeys::LeftAlt)&&!PC->IsInputKeyDown(EKeys::RightAlt)&&
        !PC->IsInputKeyDown(EKeys::LeftShift)&&!PC->IsInputKeyDown(EKeys::RightShift)){
        if(Guiding)EndGuide(false);
        Residence->Shortcut();
        Noel->AtDoor();return;
    }
    if(Christmas&&!Page&&Press(EKeys::F9)&&Noel){
        if(Guiding)EndGuide(false);
        KeepWeather=true;
        if(Light!=ZQ::Moonlight)Environment(ZQ::Moonlight);
        Noel->InspectGift();return;
    }
    if(Christmas&&!Page&&Press(EKeys::F5)){
        if(Guiding)EndGuide(false);
        KeepWeather=true;
        if(Light!=ZQ::Moonlight)Environment(ZQ::Moonlight);
        Noel->LightStart=Age;
        GoTo(Site(-4.82,78.942,2.572),Site(-6.927,111.648,10.31),Noel->ViewAngle(70),true);
        Toast(TEXT("圣诞树    J 乘雪橇    E / Q 升降    H 隐藏界面    F6 宿舍    F9 雪景球"),5.f);return;
    }
    if(Press(EKeys::Escape)){Return();return;}
    if(Page==ZQ::Title)CoverCamera(DT);
    if(Menu&&Press(EKeys::LeftMouseButton)){
        if(auto* HUD=Cast<APromenadeHUD>(PC->GetHUD())){
            FVector2D Cursor;
            int32 Code=HUD->ActionAt(&Cursor);
            if(HUD->DrawnPage==Page&&Code){Dispatch(Code,Cursor);return;}
        }
    }
    if(Page==ZQ::Quit){
        if(Press(EKeys::Enter))Dispatch(ZQ::ExitNow);
        return;
    }
    if(Page==ZQ::Options||Page==ZQ::Help){
        if(Press(EKeys::BackSpace)||Press(EKeys::Enter)||Press(EKeys::F1)||Press(EKeys::F2))Return();
        else if(Page==ZQ::Options&&Press(EKeys::T))Dispatch(ZQ::NextSky);
        return;
    }
    if(Press(EKeys::H)&&!Menu)Hide=!Hide;
    if(Press(EKeys::P)&&!Menu&&!FScreenshotRequest::IsScreenshotRequested())Photo();
    if(Press(EKeys::V)){PlaceShortcut(CurrentSpot>=20?20+(CurrentSpot-19)%(ZQ::Count()-20):20);return;}
    if(Press(EKeys::Home)){PlaceShortcut(0);return;}
    for(int I=0;I<10;I++)if(Press(ZQ::Keys[I])){
        PlaceShortcut(I+(Page==ZQ::Atlas?10*AtlasTab:0));return;
    }
    if(Press(EKeys::M)||Press(EKeys::Tab)){
        if(Page==ZQ::Atlas){
            if(Press(EKeys::Tab))AtlasTab=(AtlasTab+1)%(ZQ::Count()/10);
            else Return();
        }else{
            if(Guiding)EndGuide();
            ChangeScreen(ZQ::Atlas);
        }
        return;
    }
    if(Page==ZQ::Atlas){
        if(Press(EKeys::Left)||Press(EKeys::Right))AtlasTab=(AtlasTab+(Press(EKeys::Left)?ZQ::Count()/10-1:1))%(ZQ::Count()/10);
        if(Press(EKeys::BackSpace))Return();
        return;
    }
    if(Press(EKeys::G)){if(Guiding)EndGuide();else StartGuide();return;}
    if(Press(EKeys::T)){
        Dispatch(PC->IsInputKeyDown(EKeys::LeftShift)?ZQ::PrevSky:ZQ::NextSky);
    }
    if(Guiding){
        if(Press(EKeys::SpaceBar)){GuidePaused=!GuidePaused;HintUntil=Age+4.f;}
        if(Press(EKeys::Left)||Press(EKeys::Right)){NextLeg(Press(EKeys::Left)?-1:1);HintUntil=Age+3.f;}
        if(Press(EKeys::F)||Press(EKeys::W)){EndGuide(false);Toast(TEXT("已切换至自由飞行"));return;}
        MoveGuide(FMath::Min(DT,.10f));
        return;
    }
    if(Press(EKeys::F1)){ShowHelp();return;}
    if(Press(EKeys::F2)){ChangeScreen(ZQ::Options);return;}
    if(Menu){
        if(Press(EKeys::Enter)||Press(EKeys::SpaceBar)||Press(EKeys::W)){Dispatch(ZQ::Start);return;}
        if(Page==ZQ::Title&&(Press(EKeys::Left)||Press(EKeys::Right))){
            Dispatch(ZQ::HeroChoice+(HeroIndex+(Press(EKeys::Left)?2:1))%3);
        }
        return;
    }
    if(Residence&&Press(EKeys::F6)){Residence->Shortcut();return;}
    if(Residence&&!Aerial&&Press(EKeys::E))Residence->Interact();
    if(Press(EKeys::F))ToggleFlight();
    // Input verification holds keys for a known number of simulated frames.
    Field(InputTest?1.f/60.f:FMath::Min(DT,.05f),PC);
}
