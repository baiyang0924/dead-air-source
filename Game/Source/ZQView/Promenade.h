#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/Pawn.h"
#include "Promenade.generated.h"

struct FFieldGame;
struct FNoelCampus;
struct FResidenceScene;
class UCameraComponent;
class USceneComponent;
namespace ZQ {struct AmbienceMix; struct Film;}
class APlayerController;
struct FZQView
{
    FVector Eye,Look;
    float Fov=74.f;
    int32 Light=0;
    int32 UI=0;
    int32 Frames=0;
    FString Tag;
    int Layer=0,Length=90;
    float Level=1.f;
    bool Welcome=false;
    FVector EndEye,EndLook,Bulge=FVector::ZeroVector,Accent=FVector::ZeroVector;
    float EndFov=72.f;
};
UCLASS()
class ZQVIEW_API APromenadeMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    APromenadeMode();
};

UCLASS()
class ZQVIEW_API APromenadePawn : public APawn
{
    GENERATED_BODY()
public:
    APromenadePawn();
    virtual void BeginPlay() override;
    virtual void Tick(float DT) override;
    virtual void EndPlay(const EEndPlayReason::Type Why) override;
    TSharedPtr<FFieldGame> Tide;
    TSharedPtr<FResidenceScene> Residence;
    void OpenResidence(bool Visit);
    void OpenCampus(bool Trail=false);
    void SetChristmas(bool Enabled);
    void CheckHolidayTravel(APlayerController& PC);
    bool HolidayTravel=false;
    TSharedPtr<FNoelCampus> Noel;
    bool Christmas=false,WantChristmas=false,EnteredCampus=false;
    bool EnteredResidence=false,ReturningHome=false,CheckingPortal=false;
    int PortalFrame=0;
    float SceneEV=13.06f;
    UPROPERTY(Transient) TArray<TObjectPtr<UObject>> FieldAssets;
    TSharedPtr<ZQ::AmbienceMix> SoundMix;
    UPROPERTY(Transient) TObjectPtr<class USoundWaveProcedural> Wave;
    UPROPERTY(Transient) TObjectPtr<class UAudioComponent> Voice;
    float NextHeel=33.f;
    void StartAmbience();
    void PumpAudio();
    void UpdateListener();
    void GameSamples(int16* Interleaved,int32 Count);
    UPROPERTY(VisibleAnywhere,Category=View) TObjectPtr<UCameraComponent> Lens;
    UPROPERTY(VisibleAnywhere,Category=View) TObjectPtr<USceneComponent> Stand;
    static FVector Site(double x,double y,double z){return FVector(x*100,-y*100,z*100);}
    static FVector Local(FVector P){return FVector(P.X,-P.Y,P.Z)*.01;}
    static bool LowerPlaza(FVector P)
    {
        return FMath::Abs(P.X-27023.8)<1562. && FMath::Abs(P.Y+22821.)<1942.;
    }
    static bool InPool(FVector Point)
    {
        return Point.Z<492. && FMath::Abs(Point.X-10420.)<2531. && FMath::Abs(Point.Y+39173.)<1081.;
    }
    bool IsSurveying() const{return Views.Num()>0;}
    FRotator Aim=FRotator(6.,-90.,0.);
    FVector VelocityWS=FVector::ZeroVector;
    int Light=0;
    bool KeepWeather=false;
    void SelectWeather(int32 Preset);
    void ChangeWeather(int32 Previous);
    UPROPERTY(Transient) TObjectPtr<class UInstancedStaticMeshComponent> Snowfall;
    UPROPERTY(Transient) TObjectPtr<class UInstancedStaticMeshComponent> Rainfall;
    UPROPERTY(Transient) TMap<FName,TObjectPtr<class UMaterialInterface>> WeatherMaterials;
    struct FSurfaceSlot {
        TWeakObjectPtr<class UStaticMeshComponent> Part;
        int32 Index;
    };
    TArray<FSurfaceSlot> DressedSurfaces;
    int32 LightingRefresh=0;
    int32 CaptureSlicing=-1;
    float LastLightAge=0, LastStepEV=0, LightDrift=0;
    void SetCaptureCadence(bool Fast);
    float PreviousLuminance=0.f, SkyHold=0.f;
    void SetSkyBias();
    void RefreshIllumination(bool Fast);
    float Zoom=74.f,TargetZoom=74.f;
    bool Aerial=false,Menu=false,Hide=false;
    float Age=0.f,Distance=0.f,Bob=0.f,Reach=0.f;
    FVector LastCheckpoint=Site(0,-33.63,1.67);
    void Travel(int32 Id);
    int32 Page=0;
    void GoTo(FVector Eye,FVector Look,float Angle,bool Fly);
    void Environment(int Preset);
    void BlendSky(int From,int Elapsed,int Duration);
    void SetCampusLight(int From,float Mix,bool Begin);
    int32 FrontSource=-1,FrontStep=-1;
    UPROPERTY(Transient) TObjectPtr<class UMaterialInstanceDynamic> Front;
    UPROPERTY(Transient) TMap<int32,TObjectPtr<class UMaterialInterface>> Panoramas;
    void PauseView(bool Open);
    void ChangeScreen(int32 State);
    void Field(float DT,APlayerController* PC);
    void Step(float DT,const FVector& Walk);
    void ToggleFlight();
    void Dispatch(int32 Id,FVector2D Cursor=FVector2D::ZeroVector);
    void Return();
    void PlaceShortcut(int32 Id);
    void SavePreferences();
    void ApplyPreferences(bool Initial=false);
    void ReadPreferences();
    void SetQuality(int32 InQuality);
    void Toast(const FString& Value,float Seconds=2.4f);
    FString PhotoFolder() const;
    FString LocationName() const;
    float TitleAge=0.f;
    int32 HeroIndex=0,OriginPage=0,LastPage=0,AtlasTab=0;
    int32 CurrentSpot=0,Quality=2,LookSetting=5,Volume=6;
    bool InvertLook=false,AllowSway=true,Ambience=true;
    float HintUntil=0.f,PhotoUntil=0.f,NoticeUntil=0.f,ModeAge=0.f;
    FString Notice, LastPhoto;
    bool InputReady=false;
    bool WelcomeOn=false;
    TArray<TWeakObjectPtr<AActor>> WelcomePieces;
    void ShowWelcome();
    FVector PlaceOrigin=FVector::ZeroVector;
    bool Guiding=false,GuidePaused=false;
    int32 GuideIndex=0,RestoreSky=0;
    float LegTime=0.f;
    FTransform ReturnPose=FTransform::Identity;
    float ReturnFov=74.f;
    bool ReturnAir=false;
    void StartGuide();
    void NextLeg(int32 Step);
    void EndGuide(bool Restore=true);
    void MoveGuide(float DT);
    void CoverCamera(float DT);
    void FrameCamera(FVector Eye,FVector Look,float Fov,bool Cut=false);
    void ShowHelp();
    void Photo();
    bool Survey(float DT);
    void SetupSurvey();
    TSharedPtr<ZQ::Film> Recorder;
    void BeginFilm();
    void EndFilm();
    bool RecordFilm();
    void CheckWalks();
    bool InputTest=false;
    bool DriveCheck();
    int32 CheckFrame=0,Faults=0;
    FString CheckLog;
    void SetTimepieces(double TimeLapse=-1.0);
    UPROPERTY(Transient) TObjectPtr<class UInstancedStaticMeshComponent> RainCloud;
    void Dress(const FZQView& V);
    void FollowShower();
    int ActiveLayer=-1;
    float RainLevel=-1.f;
    UPROPERTY(Transient) TObjectPtr<class UMaterialInstanceDynamic> RainLens;
    float WhenClock=0.f;
    struct DialHand {
        TWeakObjectPtr<class AStaticMeshActor> Object;
        FQuat Pose;
        bool Hour;
    };
    TArray<DialHand> ClockHands;
    TArray<FZQView> Views;
    int32 FrameCounter=0,ViewIdx=-1,Settle=0;
    FString Series,CapturePath;
    double StartTime=0;
    TWeakObjectPtr<class AStaticMeshActor> Dome;
};
