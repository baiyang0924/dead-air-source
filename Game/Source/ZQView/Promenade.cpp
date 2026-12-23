#include "Promenade.h"
#include "NoelCampus.h"
#include "FieldGame.h"
#include "ResidenceScene.h"
#include "Kismet/GameplayStatics.h"
#include "HAL/IConsoleManager.h"
#include "Places.h"
#include "PromenadeHUD.h"
#include "Route.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/SceneComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/HUD.h"
#include "Engine/World.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/DirectionalLight.h"
#include "Engine/StaticMeshActor.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInterface.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/SkyLight.h"
#include "Engine/PostProcessVolume.h"
#include "Engine/ExponentialHeightFog.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/VolumetricCloudComponent.h"
#include "EngineUtils.h"
#include "CollisionQueryParams.h"
#include "Kismet/KismetSystemLibrary.h"
#include "HAL/FileManager.h"
#include "Misc/Paths.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "UnrealClient.h"
#include "InputCoreTypes.h"
#include "HAL/IConsoleManager.h"

APromenadeMode::APromenadeMode()
{
    DefaultPawnClass=APromenadePawn::StaticClass();
    HUDClass=APromenadeHUD::StaticClass();
}
APromenadePawn::APromenadePawn()
{
    PrimaryActorTick.bCanEverTick=true;
    Stand=CreateDefaultSubobject<USceneComponent>(TEXT("Tripod"));
    SetRootComponent(Stand);
    Lens=CreateDefaultSubobject<UCameraComponent>(TEXT("Lens"));
    Lens->SetupAttachment(Stand);
    Lens->bUsePawnControlRotation=false;
    Lens->bConstrainAspectRatio=false;
    Lens->bOverrideAspectRatioAxisConstraint=true;
    Lens->SetAspectRatioAxisConstraint(EAspectRatioAxisConstraint::AspectRatio_MaintainXFOV);
    Lens->SetFieldOfView(74.f);
}
void APromenadePawn::OpenResidence(bool Visit)
{
    // Load a fresh instance of the same campus. Match state and the offline
    // tour never share players, network connections or a damaged atlas.
    if(Visit&&(!Tide||Tide->InGame||Tide->Page!=shore::Page::Home))return;
    if(!Visit&&(Tide||(!EnteredResidence&&!EnteredCampus)))return;
    UGameplayStatics::OpenLevel(this,FName(TEXT("/Game/Zhongqiao")),true,
        FString(Visit?TEXT("VisitSuite"):TEXT("GameMenu"))+(Christmas?TEXT("?Festive"):TEXT("?Everyday")));
}
void APromenadePawn::BeginPlay()
{
    Super::BeginPlay();
    const TCHAR* Options=FCommandLine::Get();
    ReturningHome=GetWorld()->URL.HasOption(TEXT("GameMenu"));
    const bool CampusLink=GetWorld()->URL.HasOption(TEXT("VisitCampus"));
    const bool SuiteLink=GetWorld()->URL.HasOption(TEXT("VisitSuite"));
    // A command-line shortcut only chooses the first destination. Later visits
    // from the menu must honour its buttons, even after a direct dorm launch.
    const bool WalkStart=!ReturningHome&&!CampusLink&&!SuiteLink&&FParse::Param(Options,TEXT("ZQWalk"));
    EnteredResidence=SuiteLink||(WalkStart&&FParse::Param(Options,TEXT("Suite")));
    WantChristmas=GetWorld()->URL.HasOption(TEXT("Festive"))||
        (!GetWorld()->URL.HasOption(TEXT("Everyday"))&&FParse::Param(Options,TEXT("Christmas")));
    EnteredCampus=CampusLink||(WalkStart&&!EnteredResidence&&WantChristmas);
    const bool WalkMode=EnteredResidence||EnteredCampus||WalkStart;
    const bool Inspect=FParse::Param(Options,TEXT("SuiteTest"))&&FParse::Param(Options,TEXT("Unattended"))&&
                       FParse::Param(Options,TEXT("RenderOffscreen"));
    HolidayTravel=FParse::Param(Options,TEXT("NoelTravel"))&&FParse::Param(Options,TEXT("Unattended"))&&
                  FParse::Param(Options,TEXT("RenderOffscreen"));
    CheckingPortal=Inspect&&FParse::Param(Options,TEXT("SuitePortalTest"));
    for(TActorIterator<AActor> Item(GetWorld());Item;++Item)
        if(Item->ActorHasTag(TEXT("ZQWelcome")))WelcomePieces.Add(*Item);
    ShowWelcome();
    Travel(0);
    SetupSurvey();
    if(!IsSurveying()||FParse::Param(FCommandLine::Get(),TEXT("ZQWeather"))){
        extern void AddCampusPlates(AActor*);
        AddCampusPlates(this);
    }
    Environment(0);
    for(TActorIterator<AStaticMeshActor> I(GetWorld());I;++I){
        bool IsHour=I->ActorHasTag(TEXT("Clock_Hour"));
        if(IsHour||I->ActorHasTag(TEXT("Clock_Minute")))ClockHands.Add({*I,I->GetActorQuat(),IsHour});
    }
    SetTimepieces();
    InputTest=IsSurveying()&&FParse::Param(FCommandLine::Get(),TEXT("ZQInputCheck"));
    if(InputTest)ChangeScreen(3);
    BeginFilm();
    if(!IsSurveying()){
        ReadPreferences();
        ApplyPreferences(true);
        StartAmbience();
        if(!WalkMode){
            Tide=MakeShared<FFieldGame>(*this);
            if(Tide->Init())return;
            Tide.Reset();
        }
        ChangeScreen(WalkMode?0:3);
    }
    Residence=MakeShared<FResidenceScene>(*this);
    if(Residence->Init()&&EnteredResidence)Residence->Shortcut();
    if(!Tide&&!IsSurveying()&&EnteredResidence&&Inspect)Residence->Trial=0;
    if(WantChristmas)SetChristmas(true);
    if(Christmas&&Noel&&EnteredResidence&&!Inspect&&
        (SuiteLink||(!FParse::Param(Options,TEXT("SuiteHall"))&&!FParse::Param(Options,TEXT("SuiteCourt")))))Noel->AtDoor();
    if(EnteredCampus){
        if(Christmas&&Noel)GoTo(Site(0,-30.1,2.74),Site(0,1.2,8.86),Noel->ViewAngle(70),true);
        if(Christmas&&Noel&&(GetWorld()->URL.HasOption(TEXT("NoelTour"))||(WalkStart&&FParse::Param(Options,TEXT("SnowTrail")))))Noel->TrailStep(1);
        else Toast(Christmas?TEXT("圣诞中侨   K 夜游   J 雪橇   F5 大草坪   F6 宿舍   F9 雪景球   F10 首页"):TEXT("校园漫游    F6 智慧宿舍    F10 游戏首页"),7.f);
    }
}
void APromenadePawn::GoTo(FVector Eye,FVector Look,float Angle,bool Fly)
{
    Aerial=Fly;
    VelocityWS=FVector::ZeroVector;
    Aim=(Look-Eye).Rotation();
    Aim.Roll=0;
    SetActorLocationAndRotation(Eye,Aim,false,nullptr,ETeleportType::TeleportPhysics);
    Lens->SetRelativeLocationAndRotation(FVector::ZeroVector,FRotator::ZeroRotator);
    Lens->SetFieldOfView(Angle);
    Zoom=TargetZoom=Angle;
    Bob=0;
    if(auto* PC=Cast<APlayerController>(GetController())){
        PC->SetControlRotation(Aim);
        if(PC->PlayerCameraManager)PC->PlayerCameraManager->SetGameCameraCutThisFrame();
    }
}
void APromenadePawn::ShowWelcome()
{
    // Keep the existing welcome installation intact beneath the Christmas layer.
    WelcomeOn=!Christmas;
    for(auto& Item:WelcomePieces)if(auto* Part=Item.Get()){
        Part->SetActorHiddenInGame(Christmas);
        Part->SetActorEnableCollision(WelcomeOn);
    }
}
void APromenadePawn::Travel(int32 Id)
{
    const auto& P=ZQ::Place(Id);
    auto Coord=[](const FVector& V){return Site(V.X,V.Y,V.Z);};
    // The ordinary forum camera is inside the trunk of the winter fir.
    if(Christmas&&Id==2)GoTo(Site(-6.3,122.4,1.72),Site(-9.,202.4,23.),79.,false);
    else GoTo(Coord(P.Eye),Coord(P.Target),P.Angle,P.bFlying);
    if(!P.bFlying)LastCheckpoint=GetActorLocation();
    PlaceOrigin=GetActorLocation();
    CurrentSpot=Id;
}
void APromenadePawn::SetSkyBias()
{
    const float Frames=109.f-LightingRefresh;
    const float Recover=LightingRefresh==0?0.f:FMath::Max(0.f,FMath::Exp(-FMath::Max(Frames-SkyHold,0.f)/22.f)-.0146f);
    for(TActorIterator<APostProcessVolume> I(GetWorld());I;++I)
        I->Settings.AutoExposureBias=.1f-PreviousLuminance*Recover;
}
void APromenadePawn::SetCaptureCadence(bool Fast)
{
    // When the panorama and exposure are changing together, a time-sliced
    // irradiance map can be many frames out of date. Restore the prior setting
    // as soon as lighting stabilises, including when leaving a PIE session.
    if((Fast&&(!Tide||CaptureSlicing>=0))||(!Fast&&CaptureSlicing<0))return;
    if(auto* V=IConsoleManager::Get().FindConsoleVariable(TEXT("r.SkyLight.RealTimeReflectionCapture.TimeSlice"))){
        if(Fast)CaptureSlicing=V->GetInt();
        V->SetWithCurrentPriority(Fast?0:CaptureSlicing);
        if(!Fast)CaptureSlicing=-1;
    }
}
void APromenadePawn::RefreshIllumination(bool Fast)
{
    SetCaptureCadence(Fast);
    for(TActorIterator<APostProcessVolume> I(GetWorld());I;++I){
        auto& P=I->Settings;
        P.bOverride_LumenSceneLightingUpdateSpeed=true;
        P.bOverride_LumenFinalGatherLightingUpdateSpeed=true;
        P.LumenSceneLightingUpdateSpeed=Fast?4.f:1.f;
        P.LumenFinalGatherLightingUpdateSpeed=Fast?4.f:1.f;
        P.AutoExposureSpeedUp=Fast?10.f:3.5f;
        P.AutoExposureSpeedDown=Fast?9.f:2.f;
    }
}
void APromenadePawn::Environment(int Preset)
{
    const int Previous=Light;
    Light=FMath::Clamp(Preset,0,int(ZQ::WeatherCount)-1);
    FrontSource=FrontStep=-1;
    SetCampusLight(Previous,1.f,true);
    if(Previous!=Light)ChangeWeather(Previous);
}
void APromenadePawn::BlendSky(int From,int Elapsed,int Duration)
{
    if(Duration<=0||Elapsed>=Duration){
        if(FrontSource>=0)Environment(Light);
        return;
    }
    const bool Begin=From!=FrontSource;
    if(!Begin&&FrontStep==Elapsed)return;
    FrontSource=From;FrontStep=Elapsed;
    SetCampusLight(From,shore::Ease(float(Elapsed)/Duration),Begin);
}
void APromenadePawn::SetCampusLight(int Previous,float T,bool Begin)
{
    struct FHour { float Pitch,Yaw,Lux,EV,Strength,Temperature,Mist; FLinearColor Sun; };
    static const FHour Hours[]={
        {-47.9f,-52,81000,13.06f,1.51f,6470,.0117f,{1,.975f,.926f}},
        {-9.15f,-142.43f,42400,11.62f,1.47f,6370,.014f,{1,.776f,.507f}},
        {-19.16f,-29.91f,57900,12.49f,1.48f,6560,.012f,{1,.837f,.657f}},
        {-28,-115,5600,10.78f,1.34f,6400,.016f,{.88f,.928f,1}},
        {-2.12f,3.75f,21900,9.61f,2.12f,6870,.0069f,{1,.414f,.135f}},
        {-23.2f,-112,7100,11.67f,1.34f,6480,.027f,{1,.939f,.898f}},
        {-17,103,99,6.50f,1.38f,6470,.011f,{.565f,.733f,1}},
        {-9.15f,-74,17600,10.97f,1.52f,6450,.049f,{1,.72f,.48f}},
        {-28,-115,4620,10.91f,1.43f,6150,.041f,{.84f,.928f,1}},
        {-19.16f,-29.91f,55200,12.40f,1.62f,6530,.015f,{1,.842f,.678f}}
    };
    static_assert(UE_ARRAY_COUNT(Hours)==ZQ::WeatherCount);
    static const FLinearColor Horizon[]={
        {5630,6620,8040},{3360,3580,3750},{3980,4270,4630},{1130,1270,1490},{1338,781,476},
        {1940,2060,2360},{10,16,32},{2180,1910,1890},{823,1040,1265},{4180,4230,4510}
    };
    static_assert(UE_ARRAY_COUNT(Horizon)==ZQ::WeatherCount);
    const auto& A=Hours[Previous];
    const auto& B=Hours[Light];
    const bool Blending=FrontSource>=0;
    const auto Haze=[](int I){return I==ZQ::Rain||I==ZQ::Mist||I==ZQ::Snow;};
    const auto Wet=[](int I){return I==ZQ::Rain||I==ZQ::AfterRain;};
    const bool Night=Light==ZQ::Moonlight;
    const float EV=FMath::Lerp(A.EV,B.EV,T);
    SceneEV=EV;
    const float Left=(1.f-T)*FMath::Exp2(EV-A.EV);
    const float Right=T*FMath::Exp2(EV-B.EV);
    auto Merge=[&](auto Func){return FMath::Lerp(Func(Previous),Func(Light),T);};
    if(Begin||Blending){
        // Lumen needs a few frames for the new irradiance. A continuous lighting
        // transition does not require the instant-cut exposure compensation.
        static constexpr float EVStep[]={1.924f,1.32f,1.537f,.836f,0.f,1.02f,0.f,.72f,.58f,1.52f};
        static_assert(UE_ARRAY_COUNT(EVStep)==ZQ::WeatherCount);
        SkyHold=Previous==0?32.f:(Previous==2?22.f:19.f);
        PreviousLuminance=(!Blending&&Light==4&&Previous!=4)?EVStep[Previous]:0.f;
        if(!Blending&&Night&&Previous!=ZQ::Moonlight){
            PreviousLuminance=FMath::Clamp(A.EV-B.EV-1.1f,1.f,5.5f);
            SkyHold=9.f;
        }
        LightingRefresh=109;
        if(Begin){RefreshIllumination(true);SetSkyBias();}
    }
    if(!Dome.IsValid())for(TActorIterator<AStaticMeshActor> I(GetWorld());I;++I)
        if(I->ActorHasTag(TEXT("SkyDome"))){Dome=*I;break;}
    if(auto* Sky=Dome.Get()){
        static constexpr float Az[]={214.19f,216.04f,216.04f,209.35f,217.62f};
        static constexpr int Source[]={0,1,2,3,4,3,0,1,3,2};
        static_assert(UE_ARRAY_COUNT(Source)==ZQ::WeatherCount);
        auto Meridian=[](int I){return Hours[I].Yaw+90-Az[Source[I]];};
        auto Look=[this](int I)->UMaterialInterface*{
            if(UMaterialInterface* Existing=Panoramas.FindRef(I))return Existing;
            const int Base=Source[I];
            const FString Path=FString::Printf(TEXT("/Game/Promenade/Finishes/MI_Air%d.MI_Air%d"),Base,Base);
            auto* M=LoadObject<UMaterialInterface>(nullptr,*Path);
            if(M&&Base!=I){
                auto* Special=UMaterialInstanceDynamic::Create(M,this);
                Special->SetScalarParameterValue(TEXT("SkyPreset"),float(I));
                M=Special;
            }
            Panoramas.Add(I,M);
            return M;
        };
        if(Begin){
            Sky->SetActorRotation(FRotator(0,Meridian(Light),0));
            UMaterialInterface* M=Look(Light);
            if(Blending&&M){
                if(!Front){
                    auto* Mix=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Field/M_Front.M_Front"));
                    if(Mix)Front=UMaterialInstanceDynamic::Create(Mix,this);
                }
                if(Front){
                    auto SetMap=[this](UMaterialInterface* Pano,int I,bool Old){
                        if(!Pano)return;
                        UTexture* Texture=nullptr;
                        float Power=17400;
                        Pano->GetScalarParameterValue(FMaterialParameterInfo(TEXT("Radiance")),Power);
                        Pano->GetTextureParameterValue(FMaterialParameterInfo(TEXT("Environment")),Texture);
                        if(Texture)Front->SetTextureParameterValue(Old?TEXT("FormerEnvironment"):TEXT("Environment"),Texture);
                        Front->SetScalarParameterValue(Old?TEXT("FormerRadiance"):TEXT("Radiance"),Power);
                        Front->SetScalarParameterValue(Old?TEXT("FormerSky"):TEXT("SkyPreset"),float(I));
                    };
                    SetMap(Look(Previous),Previous,true);
                    SetMap(M,Light,false);
                    Front->SetScalarParameterValue(TEXT("Turn"),(Meridian(Light)-Meridian(Previous))/360.f);
                    M=Front;
                }
            }
            if(!Blending&&Night&&Christmas&&Noel&&Noel->Sky)M=Noel->Sky;
            if(M)Sky->GetStaticMeshComponent()->SetMaterial(0,M);
        }
        if(Blending&&Front){
            Front->SetScalarParameterValue(TEXT("FormerWeight"),Left);
            Front->SetScalarParameterValue(TEXT("CurrentWeight"),Right);
        }
    }
    for(TActorIterator<ADirectionalLight> I(GetWorld());I;++I){
        if(I->ActorHasTag(TEXT("EveningBounce"))){
            I->GetLightComponent()->SetIntensity(2720.f*((Previous==4?Left:0.f)+(Light==4?Right:0.f)));
            continue;
        }
        const float Yaw=A.Yaw+FMath::FindDeltaAngleDegrees(A.Yaw,B.Yaw)*T;
        I->SetActorRotation(FRotator(FMath::Lerp(A.Pitch,B.Pitch,T),Yaw,0));
        auto* C=CastChecked<UDirectionalLightComponent>(I->GetLightComponent());
        C->SetIntensity(A.Lux*Left+B.Lux*Right);
        C->SetLightColor(FMath::Lerp(A.Sun,B.Sun,T));
        C->SetLightSourceAngle(Merge([](int K){return K==6?1.9f:K==5?7.f:K==7?4.f:(K==3||K==8)?5.f:1.08f;}));
    }
    // Limit the difference between direct lighting and Lumen's temporal
    // irradiance history during accelerated previews. At gameplay cadence
    // the correction tends to zero, with identical end point illumination.
    float Gain=1.f;
    if(Blending&&!Begin){
        const float Frames=FMath::Max(1.f,(Age-LastLightAge)*60.f);
        const float Rate=(EV-LastStepEV)/Frames;
        LightDrift=FMath::Lerp(LightDrift,Rate,.46f);
        Gain=FMath::Exp2(FMath::Clamp(19.f*LightDrift,-1.0f,1.35f));
    }else LightDrift=0;
    LastLightAge=Age;LastStepEV=EV;
    for(TActorIterator<ASkyLight> I(GetWorld());I;++I)I->GetLightComponent()->SetIntensity(FMath::Lerp(A.Strength,B.Strength,T)*Gain);
    for(TActorIterator<APostProcessVolume> I(GetWorld());I;++I){
        auto& P=I->Settings;
        P.AutoExposureMinBrightness=EV;
        P.AutoExposureMaxBrightness=EV+.90f;
        P.WhiteTemp=FMath::Lerp(A.Temperature,B.Temperature,T);
        P.BloomIntensity=Merge([&](int K){return K==6?.67f:K==4?.414f:Wet(K)?.328f:.275f;});
        P.LumenReflectionQuality=Merge([&](int K){return Wet(K)?2.2f:1.25f;});
        P.LumenFinalGatherQuality=Merge([&](int K){return Wet(K)||K==6?1.42f:1.1f;});
        P.LumenSceneDetail=Merge([&](int K){return Wet(K)?1.96f:1.25f;});
        P.LocalExposureHighlightContrastScale=Merge([](int K){return K==4?.971f:.88f;});
        P.LocalExposureShadowContrastScale=Merge([](int K){return K==4?.746f:.85f;});
        P.ColorSaturation=FVector4(1.f,1.f,1.f,Merge([](int K){return K==4?1.053f:K==8?.923f:K==5?.89f:1.014f;}));
    }
    for(TActorIterator<AExponentialHeightFog> I(GetWorld());I;++I){
        auto* F=I->GetComponent();
        F->SetFogDensity(FMath::Lerp(A.Mist,B.Mist,T));
        F->SetStartDistance(Merge([&](int K){return Haze(K)?650.f:2100.f;}));
        F->SetFogCutoffDistance(Light==4||Night||Haze(Light)||Wet(Light)?480000.f:0.f);
        F->SetFogHeightFalloff(Merge([&](int K){return K==7?.23f:Haze(K)?.091f:.051f;}));
        F->SetFogMaxOpacity(.978f);
        F->SetFogInscatteringColor(Horizon[Previous]*Left+Horizon[Light]*Right);
    }
}
void APromenadePawn::SetTimepieces(double TimeLapse)
{
    if(ClockHands.IsEmpty()){WhenClock=Age+60.f;return;}
    const FDateTime LocalTime=FDateTime::Now();
    const double Minutes=IsSurveying()?23.41:LocalTime.GetMinute()+LocalTime.GetSecond()/60.;
    const double Hours=(IsSurveying()?(Light==4?5.:Light==1?7.:10.):double(LocalTime.GetHour()%12))+Minutes/60.;
    const double Cycle=TimeLapse>=0.?7.+23.41/60.+10.*TimeLapse:Hours;
    for(const auto& Hand:ClockHands){
        if(auto* Object=Hand.Object.Get()){
            const double Angle=2.*UE_DOUBLE_PI*(Hand.Hour?Cycle/12.:Cycle);
            Object->SetActorRotation(Hand.Pose*FQuat(FVector::RightVector,Angle));
        }
    }
    WhenClock=Age+5.f;
}
void APromenadePawn::PauseView(bool Open)
{
    Menu=Open;VelocityWS=FVector::ZeroVector;
    auto* PC=Cast<APlayerController>(GetController());
    if(!PC)return;
    PC->SetShowMouseCursor(Menu);
    PC->CurrentMouseCursor=EMouseCursor::Default;
    if(Menu)PC->SetInputMode(FInputModeGameAndUI().SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock).SetHideCursorDuringCapture(false));
    else PC->SetInputMode(FInputModeGameOnly().SetConsumeCaptureMouseDown(true));
}
void APromenadePawn::Field(float DT,APlayerController* PC)
{
    auto Down=[&](const FKey& K){return PC->IsInputKeyDown(K)?1.f:0.f;};
    float MX=0,MY=0;
    PC->GetInputMouseDelta(MX,MY);
    float Sens=.108f*(Zoom/74)*FMath::Pow(1.21f,float(LookSetting-5));
    if(InvertLook)MY=-MY;
    // During a Christmas walk these keys select a stop on key-down. Holding
    // one must not rotate the new view before the player releases the key.
    const float Turn=Christmas&&Noel?0.f:Down(EKeys::Right)-Down(EKeys::Left);
    Aim.Yaw=FRotator::NormalizeAxis(Aim.Yaw+MX*Sens+Turn*DT*85);
    Aim.Pitch=FMath::Clamp(Aim.Pitch+MY*Sens+(Down(EKeys::Up)-Down(EKeys::Down))*DT*65,-88.8,88.8);
    const float Wheel=PC->GetInputAnalogKeyState(EKeys::MouseWheelAxis);
    if(!Christmas||!Noel||Wheel!=0.f){
        const float Limit=Christmas&&Noel?Noel->ViewAngle(98.f):98.f;
        TargetZoom=FMath::Clamp(TargetZoom-Wheel*5,24.f,Limit);
    }
    Zoom=FMath::FInterpTo(Zoom,Down(EKeys::RightMouseButton)>0?FMath::Max(19.f,TargetZoom*.51f):TargetZoom,DT,11.f);
    Lens->SetFieldOfView(Zoom);
    SetActorRotation(Aim);PC->SetControlRotation(Aim);
    FVector F=(Aerial?Aim:FRotator(0,Aim.Yaw,0)).Vector();
    FVector R=FRotator(0,Aim.Yaw+90,0).Vector();
    const bool Fast=Down(EKeys::LeftShift)>0;
    FVector Move=F*(Down(EKeys::W)-Down(EKeys::S))+R*(Down(EKeys::D)-Down(EKeys::A));
    if(Aerial)Move.Z+=Down(EKeys::SpaceBar)+Down(EKeys::E)-Down(EKeys::LeftControl)-Down(EKeys::Q);
    float Speed=Aerial?(Fast?2650:810):(Fast?607:225);
    if(Down(EKeys::LeftAlt)>0)Speed*=.32f;
    VelocityWS=FMath::VInterpTo(VelocityWS,Move.GetClampedToMaxSize(1.)*Speed,DT,Aerial?5.f:13.5f);
    Step(DT,VelocityWS*DT);
}
// Allow low photography over the water. The gentle transition at the bank
// is continuous, including when crossing back to the path in slow flight.
static double LakeFlightFloor(const FVector& P)
{
    if(P.Z>=.65 || P.X<155. || P.X>250. || P.Y<285. || P.Y>380.)return 65.;
    static const FVector2D Boundary[]={
        #include "LakeShore.inl"
    };
    const FVector2D X(P.X,P.Y);
    double D2=4.;
    bool In=false;
    for(int I=0,J=UE_ARRAY_COUNT(Boundary)-1;I<UE_ARRAY_COUNT(Boundary);J=I++){
        const auto& A=Boundary[I];const auto& B=Boundary[J];
        const FVector2D L=B-A;
        if((A.Y>X.Y)!=(B.Y>X.Y)&&X.X<A.X+(X.Y-A.Y)*L.X/L.Y)In=!In;
        const double T=FMath::Clamp(FVector2D::DotProduct(X-A,L)/FMath::Max(1.e-9,L.SizeSquared()),0.,1.);
        D2=FMath::Min(D2,(X-A-L*T).SizeSquared());
    }
    if(!In)return 65.;
    const double Blend=FMath::Clamp((FMath::Sqrt(D2)-.24)/1.32,0.,1.);
    return 65.-106.*(Blend*Blend*(3.-2.*Blend));
}
void APromenadePawn::Step(float DT,const FVector& Walk)
{
    FVector P=GetActorLocation(),Q=P+Walk;
    if(Aerial){
        Q.Z=FMath::Clamp(Q.Z,LowerPlaza(Q)?-261.:LakeFlightFloor(Local(Q)),28500.);
        Lens->SetRelativeLocation(FVector::ZeroVector);
    }else if(Residence&&Residence->Step(Q,Walk,DT)){
        Distance+=(Q-P).Size2D();
        Lens->SetRelativeLocation(FVector::ZeroVector);
        LastCheckpoint=Q;
    }else{
        UWorld* W=GetWorld();
        FCollisionQueryParams Params(SCENE_QUERY_STAT(ZQWalk),true,this);
        constexpr double Height=167.;
        const FVector Up=FVector::UpVector;
        Q=P;
        if(!Walk.IsNearlyZero()){
            FVector R=Walk;
            const FVector FromEye(0,0,-55.);
            for(int K=0;K<3;K++){
                FHitResult H;
                if(!W->SweepSingleByChannel(H,Q+FromEye,Q+FromEye+R,FQuat::Identity,ECC_Visibility,
                    FCollisionShape::MakeCapsule(27.f,70.f),Params)){Q+=R;break;}
                if(H.bStartPenetrating&&H.PenetrationDepth>0){
                    Q+=FVector(H.Normal.X,H.Normal.Y,0).GetSafeNormal()*FMath::Min(4.,H.PenetrationDepth+1.);
                }
                if(H.Normal.Z>.58) {Q+=R;break;}
                Q+=R*FMath::Max(0.f,H.Time-.01f);
                FVector Flat(H.ImpactNormal.X,H.ImpactNormal.Y,0);
                R=FVector::VectorPlaneProject(R*(1.f-H.Time),Flat.GetSafeNormal());
                if(R.SizeSquared()<.05)break;
            }
        }
        if(InPool(Q)){
            // Slide along the deck. Flight may still cross the water.
            const FVector TangentX(P.X,Q.Y,Q.Z);
            const FVector TangentY(Q.X,P.Y,Q.Z);
            Q=!InPool(TangentX)?TangentX:(!InPool(TangentY)?TangentY:P);
        }
        // Resolve nearly vertical nosings with a small footprint around the sole.
        // Avoid treating a single bevel normal on an otherwise walkable tread as a wall.
        auto Probe=[&](FVector Offset,double& Z){
            FHitResult Floor;
            const FVector Foot=Q+Offset-Up*Height;
            if(!W->LineTraceSingleByChannel(Floor,Foot+Up*43.,Foot-Up*30000.,ECC_Visibility,Params))return false;
            Z=Floor.ImpactPoint.Z+Height;
            return Floor.ImpactNormal.Z>.52f && !Floor.bStartPenetrating && Z>(LowerPlaza(Foot)?-194.:115.) && Z<=P.Z+44;
        };
        double Ground=0;
        bool HasFloor=Probe(FVector::ZeroVector,Ground);
        if(!HasFloor){
            for(auto Offset : {FVector(5,0,0),FVector(-5,0,0),FVector(0,5,0),FVector(0,-5,0)}){
                double Candidate=0.;
                if(Probe(Offset,Candidate)&&(!HasFloor||Ground<Candidate)){
                    Ground=Candidate;HasFloor=true;
                }
            }
        }
        if(HasFloor)Q.Z=FMath::FInterpTo(P.Z,Ground,DT,P.Z>Ground+60?4.5:18.);
        else Q=P;
        double Speed=(Q-P).Size2D()/FMath::Max(DT,.0001f);
        Distance+=Speed*DT;
        Bob=FMath::FInterpTo(Bob,float(FMath::Clamp(Speed/360.,0.,1.)),DT,9.f);
        Lens->SetRelativeLocation(AllowSway?FVector(0,.72*FMath::Sin(Distance*.036)*Bob,1.28*FMath::Sin(Distance*.072)*Bob):FVector::ZeroVector);
        if(HasFloor&&FMath::Abs(Q.Z-Ground)<5.)LastCheckpoint=Q;
    }
    Q.X=FMath::Clamp(Q.X,-39000.,55000.);Q.Y=FMath::Clamp(Q.Y,-61000.,6200.);
    SetActorLocation(Q);
}
void APromenadePawn::Photo()
{
    FString Dir=IsSurveying()?CapturePath:PhotoFolder();
    IFileManager::Get().MakeDirectory(*Dir,true);
    const FString File=Dir/(TEXT("Zhongqiao_")+FDateTime::Now().ToString(TEXT("%Y%m%d_%H%M%S_%s"))+TEXT(".png"));
    FScreenshotRequest::RequestScreenshot(File,false,false);
    PhotoUntil=Age+.12f;
    LastPhoto=File;
    Reach=Age+3.2f;
}
void APromenadePawn::SetupSurvey()
{
    if(!FParse::Value(FCommandLine::Get(),TEXT("ZQCapture="),Series))return;
    for(TCHAR C:Series)if(!FChar::IsAlnum(C)&&C!='_')return;
    const FString Base=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Survey"));
    CapturePath=Base/Series;
    IFileManager::Get().MakeDirectory(*CapturePath,true);
    TArray<FString> Lines;
    FFileHelper::LoadFileToStringArray(Lines,*(Base/(Series+TEXT(".txt"))));
    for(const FString& Line:Lines){
        TArray<FString> A;
        Line.ParseIntoArrayWS(A);
        if(A.Num()<8||A[0].StartsWith(TEXT("#")))continue;
        FZQView V;
        V.Tag=FPaths::GetCleanFilename(A[0]);
        auto Val=[&](int I,double Default=0.){return A.IsValidIndex(I)?FCString::Atod(*A[I]):Default;};
        V.Eye=Site(Val(1),Val(2),Val(3));V.Look=Site(Val(4),Val(5),Val(6));
        V.Fov=float(Val(7,74));V.Light=int(Val(8));V.Frames=FMath::Max(3,int(Val(9,60)));
        V.UI=int(Val(27));
        V.Layer=int(Val(10));V.Welcome=int(Val(11))==1;
        V.Length=FMath::Max(1,int(Val(12,90)));
        V.EndEye=A.Num()>19?Site(Val(13),Val(14),Val(15)):V.Eye;
        V.EndLook=A.Num()>19?Site(Val(16),Val(17),Val(18)):V.Look;
        V.EndFov=float(Val(19,V.Fov));
        V.Level=float(Val(26,1.));
        V.Bulge=Site(Val(20),Val(21),Val(22));V.Accent=Site(Val(23),Val(24),Val(25));
        Views.Add(V);
    }
    if(!Views.Num())FPlatformMisc::RequestExit(false);
}
bool APromenadePawn::Survey(float DT)
{
    if(Views.IsEmpty())return false;
    if(InputTest)return DriveCheck();
    if(Recorder)return RecordFilm();
    if(ViewIdx<0 && FParse::Param(FCommandLine::Get(),TEXT("ZQWalkCheck"))){
        CheckWalks();ViewIdx=Views.Num();Settle=INT_MAX/2;
        return true;
    }
    ++FrameCounter;
    if(ViewIdx<0||FrameCounter>Settle+8){
        if(FScreenshotRequest::IsScreenshotRequested())return true;
        double Now=FPlatformTime::Seconds();
        if(ViewIdx>=0){
            FString Perf=FString::Printf(TEXT("%s %.3f s %d frames %.2f fps\n"),*Views[ViewIdx].Tag,Now-StartTime,FrameCounter,FrameCounter/(Now-StartTime));
            FFileHelper::SaveStringToFile(Perf,*(CapturePath/TEXT("timing.txt")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM,&IFileManager::Get(),FILEWRITE_Append);
        }
        if(++ViewIdx>=Views.Num()){
            FFileHelper::SaveStringToFile(TEXT("ok"),*(CapturePath/TEXT("finished.txt")));
            FPlatformMisc::RequestExit(false);Settle=INT_MAX/2;return true;
        }
        const auto& V=Views[ViewIdx];
        StartTime=Now;
        FrameCounter=0;Settle=V.Frames;
        Hide=!V.UI;Page=V.UI>1?V.UI-1:0;
        GoTo(V.Eye,V.Look,V.Fov,true);
        Guiding=false;ModeAge=3;HintUntil=Age+12;
        AtlasTab=0;OriginPage=0;CurrentSpot=0;
        if(V.UI==8){Page=2;AtlasTab=1;}
        if(V.UI==13){Page=2;AtlasTab=2;}
        if(V.UI==14){Page=2;AtlasTab=3;}
        if(V.UI==15){Page=2;AtlasTab=4;}
        if(V.UI==16){Page=2;AtlasTab=5;}
        if(V.UI>=9&&V.UI<=11){Page=3;HeroIndex=V.UI-9;TitleAge=0;CoverCamera(0);}
        if(V.UI==12){Page=0;Aerial=false;HintUntil=0;}
        if(V.UI>=20){Page=0;Guiding=true;GuideIndex=(V.UI-20)%ZQ::Legs();LegTime=3.7f;}
        if(FParse::Param(FCommandLine::Get(),TEXT("ZQWeather"))){
            if(Light!=V.Light)Environment(V.Light);
        }else Dress(V);
        return true;
    }
    if(FrameCounter==Settle){
        auto& V=Views[ViewIdx];
        FScreenshotRequest::RequestScreenshot(CapturePath/(V.Tag+TEXT(".png")),V.UI>0,false);
    }
    return true;
}
