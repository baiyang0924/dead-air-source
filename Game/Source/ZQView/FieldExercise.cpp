#include "FieldGame.h"
#include "FieldScene.h"
#include "FieldTitle.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "InputKeyEventArgs.h"
#include "GameFramework/PlayerController.h"

using Pg=shore::Page;
void FFieldGame::Expect(bool Good,const TCHAR* Test){
    if(Good)++Passed;
    else{++Failures;Record(FString::Printf(TEXT("FAIL %s"),Test));}
}
void FFieldGame::InteractionCheck(float DT){
    auto* PC=CastChecked<APlayerController>(P.GetController());
    auto* HUD=CastChecked<APromenadeHUD>(PC->GetHUD());
    int N=QATime;
    auto Push=[&](int At,const FKey& K,int Length=3){
        if(N!=At&&N!=At+Length)return;
        auto* Port=P.GetWorld()->GetGameViewport();
        FInputKeyEventArgs Key(Port?Port->Viewport:nullptr,FInputDeviceId::CreateFromInternalId(0),K,N==At?IE_Pressed:IE_Released,N==At?1.f:0.f,false,FPlatformTime::Cycles64());
        PC->InputKey(Key);
    };
    auto Click=[&](int At,int Code,bool Execute=true){
        if(N!=At)return;
        bool Found=false;
        FVector2D Center={-100,-100};
        for(auto& B:HUD->Choices)if(B.Code==Code){Found=true;Center=.5*(B.A+B.B);break;}
        int Pick=0;
        for(int J=HUD->Choices.Num()-1;J>=0;J--)if(HUD->Choices[J].Has(Center)){Pick=HUD->Choices[J].Code;break;}
        Expect(HUD->DrawnPage==P.Page&&Found&&Pick==Code,*FString::Printf(TEXT("button %d got %d"),Code,Pick));
        if(Found&&Execute)Select(Code);
    };
    Input(*PC,DT);
    Push(12,EKeys::Down);
    if(N==17)Expect(HUD->HomeFocus==1,TEXT("select host by keyboard"));
    Push(20,EKeys::Up);
    if(N==25)Expect(HUD->HomeFocus==0,TEXT("return to solo by keyboard"));
    if(N==40){
        Expect(Page==Pg::Home&&HUD->Choices.Num()>=7&&PC->bShowMouseCursor,TEXT("home"));
        for(int Code:{shore::Local,shore::Create,shore::Find,shore::Options,shore::Guide,shore::About,shore::Exit})
            Click(N,Code,false);
        auto& Stage=HUD->HomeStage;
        Expect(Stage&&Stage->Active&&Stage->Performer.Visible&&P.Light==ZQ::Sunset,TEXT("home preview"));
    }
    if(N==48){
        auto& Stage=HUD->HomeStage;
        Expect(Stage&&!Stage->Active&&!Stage->Performer.Visible&&P.Light==ZQ::Clear,TEXT("close home preview"));
        if(Stage)for(auto* Light:Stage->Lamps)Expect(!Light||!Light->IsVisible(),TEXT("disable portrait lights"));
    }
    Click(43,shore::Options);Click(50,shore::FOV+5);Click(55,shore::Mouse+4);Click(60,shore::Volume+8);
    Click(65,shore::Sway);Click(70,shore::Nick);
    Push(74,EKeys::Delete);Push(80,EKeys::T);Push(86,EKeys::Five);Push(93,EKeys::Enter);
    if(N==102){
        Expect(Page==Pg::Settings&&Editing==0&&Nickname.Equals(TEXT("T5"),ESearchCase::IgnoreCase)&&Fov==100&&P.LookSetting==4&&P.Volume==8,TEXT("settings"));
        Record(TEXT("01-settings"),true);
    }
    Push(108,EKeys::Escape);Click(117,shore::Guide);
    if(N==125){Expect(Page==Pg::Help,TEXT("help"));Record(TEXT("02-controls"),true);}
    Push(129,EKeys::Escape);Click(141,shore::About);
    if(N==147)Record(TEXT("03-credits"),true);
    Push(151,EKeys::Escape);Click(162,shore::Find);
    if(N==172){Address=TEXT("999.123.1.234");Select(shore::Join);Expect(!Remote&&Page==Pg::Rooms,TEXT("reject invalid LAN address"));}
    if(N==183)Record(TEXT("04-browser"),true);
    Push(190,EKeys::Escape);Push(204,EKeys::Enter);
    Click(214,shore::Mode+1);Click(221,shore::Zone+2);Click(225,shore::Size+4);Click(230,shore::Sky+5);
    Click(245,shore::Time+3);Click(249,shore::Sky+10);Click(253,shore::Bots);Click(256,shore::SkyPace+2);
    if(N==259){Expect(Setup.weather==tf::Weather::Mixed&&Setup.pace==2&&P.Light==0&&Setup.map==2&&!Setup.bots&&NumSlot==4,TEXT("rules"));Record(TEXT("05-options"),true);}
    Push(267,EKeys::Enter);Click(273,shore::ShowInspect);Push(280,EKeys::Two);
    if(N==282)Expect(ShowKit&&Scene->DisplayKey>=0,TEXT("equipment browser"));
    Push(282,EKeys::D,5);
    if(N==288)Expect(KitTurn.X>-106.98,TEXT("rotate preview"));
    Push(288,EKeys::R);Click(290,shore::KitMain+3);
    Click(294,shore::KitSecond+1);Click(298,shore::KitScope+2);Click(302,shore::KitGrip+1);
    Click(306,shore::KitMag+2);Click(310,shore::KitMuzzle+2);
    if(N==311){Expect(!InspectPistol&&KitTurn.X==-107.,TEXT("reset and main preview"));Record(TEXT("06-inspect"),true);}
    Push(312,EKeys::I);Click(316,shore::MapSize);
    if(N==322){Expect(Kit.role==1&&Kit.main==7&&Kit.scope==2&&Kit.grip==1&&Kit.mag==2&&Kit.muzzle==2&&Kit.pistol==1,TEXT("loadout"));Record(TEXT("06-deployment"),true);}
    Push(332,EKeys::Enter);
    if(N==355)Expect(Page==Pg::Live&&Me().alive()&&!PC->bShowMouseCursor,TEXT("deployment"));
    Push(364,EKeys::W,50);Push(364,EKeys::LeftShift,50);
    if(N==415)Expect((Me().p-S->world.bases[0]).len()>.25f,TEXT("motion"));
    Push(420,EKeys::M,14);
    if(N==429){Expect(BigMap,TEXT("map"));Record(TEXT("07-map"),true);}
    Push(444,EKeys::Tab,13);
    if(N==451){Expect(Table&&!BigMap,TEXT("score"));Record(TEXT("08-score"),true);}
    Push(465,EKeys::Escape);
    if(N==479){Expect(Paused&&Page==Pg::Pause,TEXT("local pause"));Record(TEXT("09-paused"),true);}
    Click(486,shore::Mods);Click(493,shore::Mod+1);Click(500,shore::Mod);Click(509,shore::Velocity+3);
    Click(512,shore::SkyPace);Click(515,shore::LiveSky+7);
    if(N==518){
        Expect(S->rules.pace==0&&S->rules.weather==tf::Weather::Mist&&P.Light==7&&Paused,TEXT("weather while paused"));
        Expect(Me().effect(tf::Shield)&&Me().effect(tf::Infinite)&&Me().moveScale==20,TEXT("local bonus"));Record(TEXT("10-tools"),true);}
    Push(525,EKeys::F1);
    if(N==533)Expect(Page==Pg::Live&&!Paused,TEXT("resume"));
    Push(546,EKeys::Three);
    if(N==664){Expect(Me().launcher(),TEXT("launcher"));Record(TEXT("11-launcher"),true);}
    Push(673,EKeys::One);
    Push(746,EKeys::LeftMouseButton,14);
    if(N==771){Expect(S->metrics.shots>0,TEXT("shoot"));Record(TEXT("12-action"),true);}
    Push(781,EKeys::Escape);Click(790,shore::Abandon);
    if(N==795){Expect(Page==Pg::Leave,TEXT("confirm"));Record(TEXT("13-leave"),true);}
    Push(799,EKeys::Escape);
    if(N==806)Expect(Page==Pg::Pause,TEXT("return to pause"));
    Click(812,shore::Resume);
    if(N==820)S->end(0);
    if(N==833){Expect(Page==Pg::Results,TEXT("results"));Record(TEXT("14-results"),true);}
    Push(843,EKeys::Enter);
    if(N==854){Expect(Page==Pg::Outfit&&S->world.nBreak==0&&!Scene->Holes&&P.Light==0,TEXT("new match"));Leave();}
    Push(862,EKeys::Escape);
    if(N==874){Expect(Page==Pg::Quit,TEXT("quit dialog"));Record(TEXT("15-quit"),true);}
    Push(878,EKeys::Escape);
    if(N==890)Expect(Page==Pg::Home,TEXT("cancel quit"));
    Click(894,shore::Options);Click(901,shore::Controls);Click(908,shore::Assign+24);
    if(N==912){Expect(Rebinding==24,TEXT("keyboard capture"));Record(TEXT("16-rebind"),true);}
    Push(916,EKeys::H);
    if(N==924)Expect(KeyFor(EKeys::M)==EKeys::H&&KeyFor(EKeys::H)==EKeys::M,TEXT("duplicate keys swap"));
    Click(930,shore::Assign+18);Push(937,EKeys::ThumbMouseButton);
    Click(946,shore::Assign+9);Push(953,EKeys::Escape);
    if(N==961){
        Expect(Page==Pg::Help&&Rebinding==-1&&KeyFor(EKeys::LeftMouseButton)==EKeys::LeftMouseButton,TEXT("cancel key capture"));
        Expect(KeyFor(EKeys::F)==EKeys::ThumbMouseButton,TEXT("side mouse button"));
        const FString Encoded=WriteKeys();
        ResetKeys();
        Expect(ReadKeys(Encoded)&&WriteKeys()==Encoded,TEXT("save and restore layout"));
        Expect(!ReadKeys(TEXT("foo|bar"))&&WriteKeys()==Encoded,TEXT("reject malformed binding"));
        Record(TEXT("17-custom"),true);
    }
    Push(971,EKeys::Escape);
    if(N==978)Expect(Page==Pg::Settings,TEXT("return to settings"));
    Push(984,EKeys::Escape);
    if(N==991){Expect(Page==Pg::Home,TEXT("back to menu"));Select(shore::Local);Start();Respawn();}
    Push(1007,EKeys::H,19);
    if(N==1015){Expect(BigMap&&IsLive(),TEXT("programmed map key"));Record(TEXT("18-remapped"),true);}
    Push(1031,EKeys::M);
    if(N==1040){Expect(!BigMap&&Hide,TEXT("programmed hide key"));Leave();}
    Click(1048,shore::Guide);Push(1057,EKeys::F8);
    if(N==1068){Expect(KeyFor(EKeys::F)==EKeys::F&&KeyFor(EKeys::M)==EKeys::M,TEXT("restore keys"));QAStage=99;}
}
void FFieldGame::MatchCheck(float DT){
    if(QATime==20){
        Select(shore::Local);Select(shore::Size+4);Select(shore::Sky+10);
        Duration=3;Kit={};Setup.bots=true;Start();Respawn();
    }
    if(!InGame||!Me().alive()){
        if(QATime>250){Expect(false,TEXT("local player lost"));QAStage=99;}
        return;
    }
    auto& Q=Me();
    Q.mods=tf::Shield|tf::Infinite|tf::Endless;
    const float T=S->time;
    if(T>4.f)Costs.Add(1000.f*DT);
    Cmd.drive=0;Cmd.strafe=0;Cmd.buttons=0;
    if(T<6.4f){
        Cmd.drive=1;Cmd.strafe=T<2.f?.78f:0.f;Cmd.buttons=tf::Run;
    }
    if(T>6.7f&&T<7.5f)Cmd.pressed|=tf::Jump;
    if(T>8.2f&&T<8.95f)Cmd.buttons=tf::Zoom|tf::Fire;
    if(T>10&&T<10.15f)Cmd.pressed|=tf::Reload;
    if(T>12.5f&&T<16.25f){Cmd.drive=.8f;Cmd.strafe=-.6f;}
    if(T>17.f&&T<17.3f)Cmd.pressed|=tf::Sidearm;
    if(T>18.7f&&T<19.1f)Cmd.buttons=tf::Zoom|tf::Fire;
    if(T>20&&T<20.2f)Cmd.pressed|=tf::Primary;
    if(T>22&&T<33)Cmd.yaw=(T-22)*.566f;
    if(T>36&&T<40){Cmd.drive=.78f;Cmd.buttons=tf::Run;}
    if(T>42&&T<43)Cmd.buttons=tf::Duck;
    if(T>46&&T<48)Cmd.buttons=tf::Prone;
    BigMap=T>25&&T<26;
    Table=T>29&&T<30;
    static constexpr float Marks[]={1,4,8.6f,10.8f,16,19,25.5f,29.5f,37,43,47,50.5f,53,59,67,80,97,101,112};
    if(QAStage<int(UE_ARRAY_COUNT(Marks))&&T>=Marks[QAStage]){
        Record(FString::Printf(TEXT("%02d-round"),QAStage),true);++QAStage;
    }
    if(T<114.f&&S->phase!=tf::Phase::Results&&FPlatformTime::Seconds()-QAStart<172.)return;
    const auto& M=S->metrics;
    Costs.Sort();
    if(Costs.Num()>0){
        auto Percent=[&](double F){return Costs[int((Costs.Num()-1)*F)];};
        Record(FString::Printf(TEXT("frame_ms p50=%.2f p95=%.2f p99=%.2f n=%d"),Percent(.5),Percent(.95),Percent(.99),Costs.Num()));
    }
    Record(FString::Printf(TEXT("shots=%d hits=%d rides=%d spawns=%d caps=%d broken=%d"),M.shots,M.hits,M.vehicleUse,M.spawned,M.flagChanges,S->world.nBreak));
    Expect(M.shots>80&&M.hits>1&&M.vehicleUse>0&&M.spawned>=64,TEXT("battlefield populated"));
    Expect(M.badPosition==0&&Scene->Holes>0&&Scene->Missing.IsEmpty(),TEXT("valid field"));
    Expect(T>=110&&P.Light==9,TEXT("weather play-through"));
    Expect(Q.p.finite()&&Q.vel.finite(),TEXT("valid motion"));
    QAStage=99;
}

