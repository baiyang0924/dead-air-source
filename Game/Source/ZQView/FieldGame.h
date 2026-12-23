#pragma once
#include "CoreMinimal.h"
#include "InputCoreTypes.h"
#include "Promenade.h"
#include "PromenadeHUD.h"
THIRD_PARTY_INCLUDES_START
#pragma push_macro("PI")
#undef PI
#include "session.hpp"
#pragma pop_macro("PI")
THIRD_PARTY_INCLUDES_END

struct FFieldScene;
struct FFieldSound;
class UCanvas;
namespace shore {
    inline FVector Pos(tf::V p){return FVector((p.x+32.)*100.,-(p.z+256.)*100.,p.y*100.);}
    inline FVector Dir(tf::V p){return FVector(p.x,-p.z,p.y);}
    inline tf::V From(FVector p){return {float(p.X*.01-32.),float(p.Z*.01),float(-p.Y*.01-256.)};}
    inline FRotator Rot(float yaw,float pitch=0){return FRotator(pitch/tf::DEG,yaw/tf::DEG-90,0);}
    inline FString Data(const FString& name){return FPaths::ProjectContentDir()/TEXT("FieldData")/name;}
    inline FString U(const std::string& str){return UTF8_TO_TCHAR(str.c_str());}
    inline std::string A(const FString& str){return TCHAR_TO_UTF8(*str);}
    inline float Ease(float t){return tf::smooth(0,1,t);}
    enum class Page:uint8 { Home,Prepare,Rooms,Connecting,Outfit,Live,Pause,Settings,Help,Quit,Results,Tools,Leave,About,Preview };
    enum Key:int {
        Back=1,Local,Create,Find,Options,Guide,Exit,ExitNow,Deploy,Confirm,GoHome,Begin,Join,Refresh,Resume,Again,Mods,Abandon,
        Audio,Invert,Sway,Fullscreen,ToggleMap,Nick,Ip,UsePaste,UseName,About,Recommend,Second,PreviewWeather,NextWeather,NextAddress,PrevRooms,NextRooms,VisitSuite,Theatre,Viewpoint=40,RoleFirst=60,
        Mode=100,Zone=110,Sky=120,Size=140,Side=150,Time=160,Bots=170,
        KitMain=200,KitSecond=210,KitScope=220,KitMuzzle=230,KitGrip=240,KitMag=250,
        Quality=270,Mouse=280,Volume=300,FOV=330,MapSize=350,Spawn=400,Room=500,Mod=700,Order=720,Velocity=740,ToolSide=760,Controls=805,RestoreKeys=806,Assign=820,LiveSky=860,SkyPace=880,ShowChart=900,ShowInspect,InspectPrimary,InspectSecondary,InspectReset,InspectArea,NormalSeason,FestiveSeason,WalkCampus,WalkNoel
    };
    constexpr int Sizes[]={8,16,32,48,64};
    constexpr int RoundSeconds[]={0,300,600,900,1800,3600};
    constexpr const TCHAR* TeamNames[]={TEXT("潮汐"),TEXT("岬角")};
    constexpr const TCHAR* Gear[]={TEXT("遥控炸药"),TEXT("火箭筒"),TEXT("弹药箱"),TEXT("感应器")};
    constexpr const TCHAR* Tool[]={TEXT("急救"),TEXT("维修"),TEXT("医疗箱"),TEXT("侦测")};
    constexpr const TCHAR* Guns[]={TEXT("m4a1"),TEXT("scarl"),TEXT("ak47"),TEXT("shotgun"),TEXT("mp5a5"),TEXT("m4a1"),TEXT("mp5a5"),TEXT("shotgun"),TEXT("ak47"),TEXT("scarl"),TEXT("ak47"),TEXT("vss"),TEXT("vss"),TEXT("m24"),TEXT("awm"),TEXT("scarl"),TEXT("p226"),TEXT("m1911")};
    constexpr const TCHAR* Vehicle[]={TEXT("Tank"),TEXT("APC"),TEXT("MRAP"),TEXT("Heli"),TEXT("Gunship"),TEXT("Scout"),TEXT("Jet")};
    static_assert(UE_ARRAY_COUNT(Vehicle)==tf::DRIVE_KINDS);
    struct Alert {FString Text;float At;int Points;};
}
struct FFieldGame {
    APromenadePawn& P;
    TUniquePtr<tf::Sim> S;
    TUniquePtr<tf::net::Host> Host;
    TUniquePtr<tf::net::Remote> Remote;
    TUniquePtr<tf::net::Browser> Rooms;
    TSharedPtr<FFieldScene> Scene;
    TSharedPtr<FFieldSound> Audio;
    tf::Rules Setup;
    tf::Weather EverydaySky=tf::Weather::Mixed;
    tf::Command Cmd;
    tf::Kit Kit,Presets[4];
    shore::Page Page=shore::Page::Home, ReturnPage=shore::Page::Home,LastGame=shore::Page::Live;
    FString Nickname=TEXT("北辰"),Address,RoomAddr,Notice,QAPath,Proof;
    TArray<FString> Addresses;
    int RoomOffset=0,AddressIndex=0;
    TMap<FKey,FKey> Bindings;
    bool HelpFromSettings=false;
    int Rebinding=-1;
    void ResetKeys();
    FString WriteKeys()const;
    bool ReadKeys(const FString& Data);
    void CaptureKey(APlayerController& PC);
    FKey KeyFor(const FKey& Default)const;
    FString KeyName(const FKey& Default)const;
    int SpawnAt=-1,NumSlot=4,Duration=0,Editing=0,Fov=90,LastRound=0,Seat=-1,ScreenNo=0,ModsTarget=0,MapZoom=0;
    bool ObservePass=false;
    float ObserveWeight=0;
    bool InGame=false,CreateLan=false,MatchAlive=false,Chase=true,BigMap=false,Table=false,Paused=false,Hide=false,IgnoreClick=false,LiveEdit=false;
    float Clock=0,Accum=0,Zoom=0,Stride=0,Pace=0,Bob=0,Dip=0,NoticeTime=0,LastSpawn=-10,StartPage=0,LastAction=-1,ReloadAt=-1,Firing=0;
    float ScoreAt=-10,HurtAt=-10,HitAt=-10,FragAt=-10,BlastAt=-10,Rumble=0,ChaseRange=-1,Frames=60,UntilScan=0;
    float IncomingAt=-10,IncomingYaw=0,IncomingRange=0;
    int LastPoints=0,LastHp=100,DeathCount=0;
    FVector Camera=FVector::ZeroVector;
    FRotator Facing=FRotator::ZeroRotator;
    TArray<shore::Alert> Alerts;
    bool QA=false,Direct=false,NoInput=false,InputSuspended=false;
    int WhiteAngle=-1;
    int Chapter=0,TakeAngle=-1;
    float TheatreHelp=0;
    bool Frozen=false;
    void RunChapter(int Number);
    void ChapterFrame(APlayerController& PC,float DT);
    void ChapterCheck();
    void SteadyCheck();
    FTransform FixedView{},FixedGun{},FixedBone{};
    tf::V FixedPosition{};
    int FreezeTick=0;
    void WhiteCamera(APlayerController& PC,int View=0);
    int QAStage=0,QATime=0;
    double QAStart=0,QAWhen=0;
    // Available only for unattended, off-screen playback tests.
    bool MakingMovie=false,FeedbackRoll=false,SheetOnly=false,TakeSample=false;
    int CaptureFrames=0,MovieCut=-1,Preroll=0;
    TArray<uint8> Soundtrack;
    void Showcase();
    TSharedPtr<struct FSpot> Spot;
    bool FilmEye=false;
    float FilmRadio=0,FilmHead=0;
    void CutTrailer();
    void FilmCamera(APlayerController& PC);
    void SampleMatch(int Frame);
    void CaptureMix();
    void LinkCheck();
    void InteractionCheck(float DT);
    void MatchCheck(float DT);
    void FeedbackCheck();
    bool HomeTest()const{return Proof==TEXT("residence")||Proof==TEXT("entry")||Proof==TEXT("study")||Proof==TEXT("evening")||Proof==TEXT("dispatch")||Proof==TEXT("portrait")||Proof==TEXT("stilllife");}
    void HomeCheck();
    void HomeCamera(APlayerController& PC);
    bool ClockTest()const{return Proof==TEXT("chime")||Proof==TEXT("peal")||Proof==TEXT("eave");}
    void ClockCheck();
    void ClockCamera(APlayerController& PC);
    bool WhiteTest()const{return Proof==TEXT("blackout")||Proof==TEXT("daybreak")||Proof==TEXT("fallout")||Proof==TEXT("ash");}
    void WhiteCheck();
    bool AirTest()const{return Proof==TEXT("steady")||Proof==TEXT("gallery")||WhiteTest()||ClockTest()||HomeTest()||Proof==TEXT("sortie")||Proof==TEXT("lookout")||Proof==TEXT("flightdeck")||Proof==TEXT("traffic");}
    void AirCheck();
    void AirCamera(APlayerController& PC);
    void RecordFeedback();
    bool SoundHealthy()const;
    void VehiclesCheck();
    void TrooperCheck();
    void StructuresCheck();
    void ShelterCheck();
    void WeatherMenuCheck();
    void ChristmasCheck(float DT);
    void ForecastCheck();
    int Failures=0,Passed=0;
    TArray<float> Costs;
    void Expect(bool Good,const TCHAR* Test);
    FString QAReport;
    explicit FFieldGame(APromenadePawn& Pawn):P(Pawn){}
    bool Init();
    void Close();
    void Reset();
    void LoadSettings();
    void SaveSettings();
    void Start();
    bool ShowKit=false,InspectPistol=false,DragKit=false;
    FVector2D LastPointer{},KitTurn{-107.,18.};
    double KitZoom=1.;
    void ResetInspection();
    void InspectCheck();
    int PreviewPoint=0,ActivePoint=-1,SamplePhase=0;
    int PendingSky=-1,PendingPace=1;
    void ResolveForecast();
    float SampleStart=0,SamplePercent=0;
    void SkyDemo();
    int PreviewSky()const{return int(Setup.weatherAt(0).current);}
    void JoinRoom(tf::net::Address Target);
    void StartRound();
    void Leave();
    void Respawn();
    tf::Player& Me(){return S->players[FMath::Clamp(S->localId,0,tf::PLAYERS-1)];}
    bool Local()const{return !Remote&&!Host;}
    bool IsLive()const{return Page==shore::Page::Live;}
    void SetPage(shore::Page Next);
    void Back();
    void Select(int Code);
    void Input(APlayerController& PC,float DT);
    void Tick(APlayerController& PC,float DT);
    void View(APlayerController& PC,float DT);
    void Events(float DT);
    void Draw(APromenadeHUD& H,UCanvas* C);
    void InitSound();
    void Mix(int16* Buf,int FramesCount);
    void Cue(const tf::Effect& E);
    void Chime(int Sfx,float Level=1.f);
    void Toast(const FString& Msg,float Seconds=3.f){Notice=Msg;NoticeTime=Clock+Seconds;}
    void Alert(const FString& Msg,int Points=0);
    FString Name(int Id)const;
    FString SpawnName(int At)const;
    void Check(float DT);
    void Record(const FString& Mark,bool Screenshot=false);
};
