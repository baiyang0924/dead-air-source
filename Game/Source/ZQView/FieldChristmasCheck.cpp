#include "FieldGame.h"
#include "FieldScene.h"
#include "FieldTitle.h"
#include "NoelCampus.h"
#include "CampusLights.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "InputKeyEventArgs.h"
#include "GameFramework/PlayerController.h"

void FFieldGame::ChristmasCheck(float DT){
    auto* PC=CastChecked<APlayerController>(P.GetController());
    auto* HUD=CastChecked<APromenadeHUD>(PC->GetHUD());
    const int N=QATime;
    auto Click=[&](int Code){
        bool Found=false;
        for(const auto& B:HUD->Choices)if(B.Code==Code){
            const auto Pos=.5*(B.A+B.B);
            int Top=0;
            for(auto& Box:HUD->Choices)if(Box.Has(Pos))Top=Box.Code;
            Found=Code==Top;break;
        }
        Expect(Found,TEXT("season control reachable"));if(Found)Select(Code);
    };
    auto Press=[&](int Start,FKey K){
        if(N!=Start&&N!=Start+3)return;
        auto* V=P.GetWorld()->GetGameViewport();
        FInputKeyEventArgs Event(V?V->Viewport:nullptr,FInputDeviceId::CreateFromInternalId(0),K,N==Start?IE_Pressed:IE_Released,N==Start?1.f:0.f,false,FPlatformTime::Cycles64());
        PC->InputKey(Event);
    };
    Input(*PC,DT);
    auto Normal=[&](){
        Expect(!P.Christmas&&P.Light==ZQ::Sunset&&P.WelcomeOn&&Scene->Cover==0&&HUD->HomeStage&&HUD->HomeStage->Performer.Visible,TEXT("regular cover and rig"));
        if(P.Noel)for(auto* C:P.Noel->Parts)Expect(!C->IsVisible(),TEXT("all Christmas pieces hidden"));
        Expect(!P.Snowfall->IsVisible()&&Setup.weather==tf::Weather::Mixed,TEXT("original sky and defaults"));
    };
    auto Seasonal=[&](){
        Expect(!P.GetWorld()->GetGameViewport()->EngineShowFlags.ShaderComplexity,TEXT("F5 preserves the lit view"));
        Expect(P.Christmas&&P.Light==ZQ::Moonlight&&!P.WelcomeOn&&Scene->Cover==2&&HUD->HomeStage&&!HUD->HomeStage->Performer.Visible,TEXT("winter cover and snow"));
        Expect(P.Noel&&P.Noel->Missing==0&&P.Noel->Placed>3000&&P.Noel->Stops.Num()>=12&&P.Noel->Lift&&P.Noel->LiftWall&&P.Noel->Trail&&P.Noel->Trail->GetInstanceCount()>150,TEXT("all Christmas assets including sleigh"));
        Expect(P.Snowfall->IsVisible()&&P.DressedSurfaces.Num()>100&&Scene->CampusNight&&!Scene->CampusNight->IsHidden()&&Setup.weather==tf::Weather::Moon,TEXT("activated lights and accumulation"));
    };
    // Exercise the PCM path even on an unattended machine with -NoSound.
    // Isolate the envelope and restore the listener's settings afterwards.
    auto MusicCheck=[&](bool Audible){
        if(!P.Noel)return;
        auto& Box=*P.Noel;
        const int32 Offset=Box.MusicCursor,Volume=P.Volume;
        const float Level=Box.MusicLevel;
        const bool Ambient=P.Ambience;
        auto Probe=[&](bool Atmosphere,int32 Gain){
            Box.MusicLevel=0;Box.MusicCursor=0;
            P.Ambience=Atmosphere;P.Volume=Gain;
            int Peak=0;
            for(int Block=0;Block<32;Block++){
                int16 PCM[1024]={};
                Box.Mix(PCM,512);
                for(auto Sample:PCM)Peak=FMath::Max(Peak,FMath::Abs(int(Sample)));
            }
            return Peak;
        };
        const int Loud=Probe(true,10),Soft=Probe(true,5);
        Expect(Audible?(Loud>256&&Loud<32000&&FMath::Abs(Loud-2*Soft)<=2):(Loud==0&&Soft==0),TEXT("music follows location and volume"));
        Expect(Probe(false,10)==0&&Probe(true,0)==0,TEXT("music respects mute and ambience"));
        P.Ambience=Ambient;P.Volume=Volume;
        Box.MusicCursor=Offset;Box.MusicLevel=Level;
    };
    if(N==95){Normal();Record(TEXT("ordinary"),true);}
    if(N==100)Click(shore::FestiveSeason);
    if(N==209){Seasonal();MusicCheck(true);Record(TEXT("christmas"),true);}
    if(N==303){Seasonal();Record(TEXT("flypast"),true);}
    if(N==307)Click(shore::NormalSeason);
    if(N==398){Normal();MusicCheck(false);Record(TEXT("return"),true);}
    Press(400,EKeys::F5);
    if(N==477){Seasonal();Select(shore::Local);}
    if(N==494){Expect(Page==shore::Page::Prepare&&P.Light==ZQ::Moonlight,TEXT("festive solo"));Select(shore::PreviewWeather);}
    if(N==505)Select(shore::Sky+int(ZQ::Rain));
    if(N==539){Expect(Scene->Cover==1&&!P.Snowfall->IsVisible(),TEXT("manual rain still works"));Select(shore::Sky+int(ZQ::Moonlight));}
    if(N==570){Expect(P.Snowfall->IsVisible()&&Scene->Cover==2,TEXT("restore aurora"));Back();}
    if(N==582){Start();Respawn();}
    if(N==703){MusicCheck(false);Expect(InGame&&P.Christmas&&P.Light==ZQ::Moonlight&&Scene->Cover==2&&Scene->Missing.IsEmpty()&&Me().alive(),TEXT("live match in snow"));Record(TEXT("match"),true);}
    if(N==715)Leave();
    if(N==796){Seasonal();Record(TEXT("afterplay"),true);}
    Press(800,EKeys::F5);
    if(N==900){Normal();QAStage=99;}
}
