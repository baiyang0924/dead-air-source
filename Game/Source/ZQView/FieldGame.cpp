#include "FieldGame.h"
#include "ResidenceScene.h"
#include "FieldScene.h"
#include "Soundscape.h"
#include "Misc/App.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/GameUserSettings.h"
#include "Misc/FileHelper.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/CommandLine.h"
#include "HAL/PlatformApplicationMisc.h"
#include "InputCoreTypes.h"
#include "UnrealClient.h"

using Pg=shore::Page;
namespace {
    constexpr const TCHAR* Profile=TEXT("Tidefront.Atelier");
    bool UseSeasonProfile(const APromenadePawn& Pawn){
        const TCHAR* Args=FCommandLine::Get();
        if(!FParse::Param(Args,TEXT("Unattended")))return true;
        // Permit the travel check to exercise persistence only inside its own
        // explicitly isolated user directory, never the player's settings.
        FString TestDir;
        if(!Pawn.HolidayTravel||!FParse::Value(Args,TEXT("UserDir="),TestDir)||TestDir.IsEmpty())return false;
        // In UE 5.9 GGameUserSettingsIni is a cache key, not a filesystem path.
        const FString File=FConfigCacheIni::GetDestIniFilename(TEXT("GameUserSettings"),nullptr,*FPaths::GeneratedConfigDir());
        return FPaths::IsUnderDirectory(File,TestDir);
    }
    FString Clean(const FString& Input,int Max) {
        FString Text;
        for(const TCHAR C:Input){
            if(Text.Len()>=Max)break;
            if(FChar::IsAlnum(C)||(C>=0x4e00&&C<0xa000)||C==TEXT('_')||C==TEXT('-')||C==TEXT('.')||C==TEXT(' '))Text.AppendChar(C);
        }
        return Text.TrimStartAndEnd();
    }
}
void FFieldGame::LoadSettings(){
    ResetKeys();HelpFromSettings=false;
    int Role=0;
    for(int I=0;I<4;++I){Presets[I].role=I;Presets[I].main=I*4;Presets[I].scope=I==3?1:0;}
    if(GConfig){
        FString V;
        if(GConfig->GetString(Profile,TEXT("Bindings2"),V,GGameUserSettingsIni))ReadKeys(V);
        if(GConfig->GetString(Profile,TEXT("Nickname"),V,GGameUserSettingsIni))Nickname=Clean(V,12);
        GConfig->GetInt(Profile,TEXT("Sight"),Fov,GGameUserSettingsIni);
        Fov=FMath::Clamp(Fov,75,110);
        GConfig->GetInt(Profile,TEXT("Role"),Role,GGameUserSettingsIni);
        Role=FMath::Clamp(Role,0,3);
        for(int I=0;I<4;++I){
            int Packed;
            if(!GConfig->GetInt(Profile,*FString::Printf(TEXT("Loadout%d"),I),Packed,GGameUserSettingsIni))continue;
            auto& K=Presets[I];K.main=(Packed&15);K.pistol=(Packed>>4)&3;K.scope=(Packed>>6)&3;
            K.grip=(Packed>>8)&3;K.mag=(Packed>>10)&3;K.muzzle=(Packed>>12)&3;K.normalize(false);
        }
    }
    Kit=Presets[Role];
    if(Nickname.IsEmpty())Nickname=FString::Printf(TEXT("北辰 %03d"),int(tf::net::randomKey()%1000));
}
void FFieldGame::SaveSettings(){
    if(!GConfig||QA)return;
    if(Nickname.IsEmpty())Nickname=TEXT("北辰");
    if(UseSeasonProfile(P))GConfig->SetBool(Profile,TEXT("Christmas"),P.Christmas,GGameUserSettingsIni);
    GConfig->SetString(Profile,TEXT("Bindings2"),*WriteKeys(),GGameUserSettingsIni);
    GConfig->SetString(Profile,TEXT("Nickname"),*Nickname,GGameUserSettingsIni);
    GConfig->SetInt(Profile,TEXT("Sight"),Fov,GGameUserSettingsIni);
    GConfig->SetInt(Profile,TEXT("Role"),Kit.role,GGameUserSettingsIni);
    Presets[Kit.role]=Kit;
    for(int I=0;I<4;++I){
        auto& K=Presets[I];
        GConfig->SetInt(Profile,*FString::Printf(TEXT("Loadout%d"),I),K.main|(K.pistol<<4)|(K.scope<<6)|(K.grip<<8)|(K.mag<<10)|(K.muzzle<<12),GGameUserSettingsIni);
    }
    P.SavePreferences();
}
bool FFieldGame::Init(){
    const TCHAR* Args=FCommandLine::Get();
    QA=FParse::Value(Args,TEXT("FieldProof="),Proof)&&!Proof.IsEmpty();
    QAPath=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("FieldQA"));
    FString Id;
    QA&=FParse::Param(Args,TEXT("Unattended"))&&FParse::Param(Args,TEXT("RenderOffscreen"))&&FParse::Value(Args,TEXT("FieldID="),Id)&&Id.Len()<=40;
    if(QA)for(TCHAR Ch:Id)if(!FChar::IsAlnum(Ch)&&Ch!=TEXT('_'))QA=false;
    if(QA)QAPath/=Id;
    QAStart=FPlatformTime::Seconds();
    NoInput=QA;
    if(QA)IFileManager::Get().MakeDirectory(*QAPath,true);
    {
        TArray<uint8> Data,Trees;
        if(!FFileHelper::LoadFileToArray(Data,*shore::Data(TEXT("atlas.tfq")))||
           !FFileHelper::LoadFileToArray(Trees,*shore::Data(TEXT("grove.tfq")))||
           !tf::World::installAtlas(Data.GetData(),Data.Num(),Trees.GetData(),Trees.Num())){
            UE_LOG(LogTemp,Error,TEXT("Tidefront campus atlas is missing or invalid."));
            return false;
        }
        S=MakeUnique<tf::Sim>();
        tf::World::unloadAtlas();
    }
    Nickname.Empty();
    LoadSettings();
    if(GConfig&&!QA&&!P.ReturningHome&&!FParse::Param(Args,TEXT("Christmas"))&&!FParse::Param(Args,TEXT("Everyday"))&&UseSeasonProfile(P))
        GConfig->GetBool(Profile,TEXT("Christmas"),P.WantChristmas,GGameUserSettingsIni);
    Setup.capacity=shore::Sizes[NumSlot];Setup.party=true;Setup.weather=P.WantChristmas?tf::Weather::Moon:tf::Weather::Mixed;
    Scene=MakeShared<FFieldScene>(*this);Scene->Init();
    InitSound();
    P.Lens->SetEnableFirstPersonFieldOfView(true);
    P.Lens->SetEnableFirstPersonScale(true);
    P.Lens->SetFirstPersonScale(.34f);
    P.Lens->SetFirstPersonFieldOfView(78);
    P.HeroIndex=0;P.TitleAge=0;
    SetPage(Pg::Home);
    if(P.WantChristmas)P.SetChristmas(true);
    P.CoverCamera(0);
    if(!P.ReturningHome){
        if(FParse::Param(Args,TEXT("LocalPlay"))){Start();}
        if(FParse::Param(Args,TEXT("LocalNetwork"))){Select(shore::Find);}
        if(FParse::Param(Args,TEXT("CreateLan"))){Select(shore::Create);}
        if(FParse::Param(Args,TEXT("Screening"))&&Page==Pg::Home)RunChapter(1);
    }
    MakingMovie=QA&&(Proof==TEXT("season")||Proof==TEXT("reel")||Proof==TEXT("spot"));
    FeedbackRoll=QA&&FParse::Param(Args,TEXT("FieldRoll"))&&
        (Proof==TEXT("feedback")||Proof==TEXT("wetfx")||Proof==TEXT("duskfx")||AirTest());
    if(MakingMovie||FeedbackRoll){
        FApp::SetUseFixedTimeStep(true);FApp::SetFixedDeltaTime(FeedbackRoll?1./60.:1./30.);
        SheetOnly=FParse::Param(Args,TEXT("FieldSheet"));
        P.SoundMix=MakeShared<ZQ::AmbienceMix>();P.Volume=6;P.Ambience=true;
        Nickname=Proof==TEXT("spot")?TEXT("北辰"):TEXT("北辰 017");P.AllowSway=true;
    }
    if(QA)Record(TEXT("init"));
    return true;
}
void FFieldGame::Close(){
    SaveSettings();
    if(Remote)Remote->disconnect();
    if(Host)Host->shutdown();
    Rooms.Reset();Remote.Reset();Host.Reset();Scene.Reset();Audio.Reset();P.Residence.Reset();S.Reset();
}
void FFieldGame::Reset(){
    Accum=Zoom=Stride=Pace=Bob=Dip=Rumble=Firing=0;
    LastPoints=DeathCount=0;LastHp=100;Seat=-1;SpawnAt=-1;ModsTarget=0;
    IncomingAt=LastAction=LastSpawn=ReloadAt=HurtAt=HitAt=FragAt=BlastAt=-10;
    WhiteAngle=-1;InputSuspended=false;
    Cmd={};MatchAlive=false;Chase=true;ObservePass=false;ObserveWeight=0;Alerts.Reset();
    Scene->Reset();
}
void FFieldGame::Start(){
    Setup.capacity=shore::Sizes[NumSlot];Setup.maxHumans=FMath::Min(32,Setup.capacity);
    Setup.seed=QA?184:uint32(tf::net::randomKey());Setup.seconds=shore::RoundSeconds[Duration];Setup.party=true;
    if(CreateLan){
        tf::net::Settings Config;Config.rules=Setup;Config.name=shore::A(Nickname);
        if(QA)Config.bind=0x7f000001u;
        Host=MakeUnique<tf::net::Host>(*S);Host->autoRestart=false;
        for(int I=0;I<5&&!Host->started;++I){
            Config.port=tf::net::ROOM_PORT+I;
            Host->open(Config,0);
        }
        if(!Host->started){Host.Reset();Toast(TEXT("无法创建房间，请检查本机局域网端口。"));return;}
        Addresses.Reset();AddressIndex=0;
        if(QA)Addresses.Add(shore::U(tf::net::Address{Config.bind,Host->io.port}.str()));
        else for(const auto& Addr:tf::net::localAddresses(Host->io.port))Addresses.Add(shore::U(Addr.str()));
        RoomAddr=Addresses[0];
    }else S->start(Setup,0,false);
    StartRound();
}
void FFieldGame::JoinRoom(tf::net::Address Target){
    if(!Target.valid()||!tf::net::localPeer(Target.ip)||Target.port<tf::net::ROOM_PORT||Target.port>tf::net::ROOM_PORT+4){
        Toast(TEXT("请填写同一局域网的 IPv4 地址，可带端口 28460 至 28464"));return;
    }
    Remote=MakeUnique<tf::net::Remote>(*S);
    Remote->preferredTeam=LiveEdit?0:-1;
    if(!Remote->connect({Target,0},shore::A(Nickname))){
        Toast(shore::U(tf::net::reasonString(Remote->fail)));Remote.Reset();return;
    }
    RoomAddr=shore::U(Target.str());Address=RoomAddr;
    Rooms.Reset();SetPage(Pg::Connecting);
}
void FFieldGame::StartRound(){
    Reset();
    PendingSky=-1;PendingPace=1;
    LastRound=S->roundId;InGame=true;
    Scene->Forecast();
    Hide=false;
    Kit.normalize(false);
    SetPage(Pg::Outfit);
}
void FFieldGame::Leave(){
    Chapter=0;Frozen=false;FilmEye=false;Paused=false;TakeAngle=-1;
    if(Remote)Remote->disconnect();
    if(Host)Host->shutdown();
    Rooms.Reset();Remote.Reset();Host.Reset();
    Reset();InGame=false;CreateLan=false;Hide=false;LastRound=0;
    RoomAddr.Empty();Addresses.Reset();AddressIndex=RoomOffset=0;P.TitleAge=0;
    Scene->Weather(0,0,0,0);
    SetPage(Pg::Home);
}
void FFieldGame::Respawn(){
    if(!InGame||Me().alive()||Me().dead>0||S->phase==tf::Phase::Results)return;
    if(S->availableSpawn(Me(),SpawnAt)!=SpawnAt){
        SpawnAt=-1;Toast(TEXT("该位置暂不可用，已选回本队基地"));return;
    }
    Kit.normalize(Me().effect(tf::AllKits));SaveSettings();
    if(Remote){
        if(Clock-LastAction<.35f)return;
        Remote->deploy(Kit,SpawnAt);LastAction=Clock;
    }else S->deploy(S->localId,Kit,SpawnAt);
}
void FFieldGame::SetPage(Pg Next){
    if(Next!=Pg::Outfit&&ShowKit){
        ShowKit=false;InspectPistol=false;ResetInspection();
        Scene->Inspection();
    }
    if(Next==Pg::Home){
        const int Sky=P.Christmas?int(tf::Weather::Moon):0;
        Scene->Weather(Sky,Sky,0,0);
    }
    if(Next!=Page)NoticeTime=0;
    Rebinding=-1;Page=Next;P.Page=100+int(Page);StartPage=Clock;
    BigMap=Table=false;Editing=0;
    Cmd.pressed=Cmd.buttons=0;Cmd.strafe=Cmd.drive=0;
    IgnoreClick=true;
    P.PauseView(Page!=Pg::Live);
    if(Page!=Pg::Rooms)Rooms.Reset();
    if(Page==Pg::Rooms){
        RoomOffset=0;
        Rooms=MakeUnique<tf::net::Browser>();
        if(QA){
            std::vector<tf::net::Address> TestTargets;
            for(int I=0;I<5;++I)TestTargets.push_back({0x7f000001u,tf::U16(tf::net::ROOM_PORT+I)});
            Rooms->scan(TestTargets,false);
        }else Rooms->scan();
        UntilScan=Clock+6;
    }
}
void FFieldGame::Back(){
    if(Editing){
        Editing=0;
        if(Nickname.IsEmpty())Nickname=TEXT("北辰");
        SaveSettings();return;
    }
    switch(Page){
        case Pg::Home:SetPage(Pg::Quit);break;
        case Pg::Preview:Scene->Weather(PreviewSky(),PreviewSky(),0,0);SetPage(Pg::Prepare);P.CoverCamera(0);break;
        case Pg::Live:
            if(BigMap){BigMap=false;break;}
            LastGame=Page;SetPage(Pg::Pause);break;
        case Pg::Outfit:if(ShowKit){Select(shore::ShowChart);break;}LastGame=Page;SetPage(Pg::Pause);break;
        case Pg::Pause:SetPage(LastGame);break;
        case Pg::Tools:SetPage(LastGame);break;
        case Pg::Settings:SaveSettings();SetPage(ReturnPage);break;
        case Pg::Help:SaveSettings();SetPage(HelpFromSettings?Pg::Settings:ReturnPage);HelpFromSettings=false;break;
        case Pg::About:SetPage(ReturnPage);break;
        case Pg::Connecting:Leave();SetPage(Pg::Rooms);break;
        case Pg::Leave:SetPage(Pg::Pause);break;
        case Pg::Results:Leave();break;
        default:SetPage(Pg::Home);break;
    }
}
FString FFieldGame::Name(int ID)const{
    if(ID<0||ID>=tf::PLAYERS)return TEXT("环境");
    if(ID==S->localId)return Nickname;
    if(S->players[ID].human){
        if(Host||Remote){
            const auto& It=Host?Host->names[ID]:Remote->names[ID];
            FString Value=Clean(shore::U(It),12);if(!Value.IsEmpty())return Value;
        }
        return FString::Printf(TEXT("队员 %02d"),ID+1);
    }
    static const TCHAR* Call[]={TEXT("岚"),TEXT("帆"),TEXT("岩"),TEXT("隼"),TEXT("鸥"),TEXT("霁"),TEXT("鲨"),TEXT("弦")};
    return FString::Printf(TEXT("%s %02d"),Call[(ID/8)%8],ID+1);
}
FString FFieldGame::SpawnName(int At)const{
    if(At<0)return TEXT("本队基地");
    if(At<tf::FLAGS)return FString::Printf(TEXT("据点 %c"),TCHAR(65+At));
    if(At>=tf::VEHICLE_PICK){
        int Id=At-tf::VEHICLE_PICK;
        if(Id>=tf::BASE_VEH)return TEXT("本队基地");
        return tf::driveText(S->vehicles[Id].kind);
    }
    return Name(At-tf::FLAGS);
}
void FFieldGame::Alert(const FString& Msg,int Points){
    if(Alerts.Num()>=4)Alerts.RemoveAt(0);
    Alerts.Add({Msg,Clock,Points});
}
