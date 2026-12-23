#include "Promenade.h"
#include "FieldGame.h"
#include "FieldScene.h"
#include "NoelCampus.h"
#include "ResidenceScene.h"
#include "Places.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "InputKeyEventArgs.h"
#include "GameFramework/PlayerController.h"
#include "HAL/FileManager.h"
#include "Misc/CommandLine.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/FileHelper.h"
#include "UnrealClient.h"

// Seven levels after the title. Also exercise starting in a walk and then
// visiting the title. No previous pawn survives an OpenLevel call.
void APromenadePawn::CheckHolidayTravel(APlayerController& PC){
    static int Leg=-1,Failures=0;
    int N=++PortalFrame;
    if(N==1)++Leg;
    const bool Stored=FParse::Param(FCommandLine::Get(),TEXT("NoelSaved"));
    const bool HolidayStart=Stored||FParse::Param(FCommandLine::Get(),TEXT("Christmas"));
    const bool Direct=HolidayStart&&FParse::Param(FCommandLine::Get(),TEXT("ZQWalk"));
    const int Stage=Leg-int(Direct);
    const FString Out=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("NoelTravel"));
    if(N==1)IFileManager::Get().MakeDirectory(*Out,true);
    auto Save=[&](const FString& Path,const FString& Value,bool Append=false){
        FFileHelper::SaveStringToFile(Value,*(Out/Path),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM,
            &IFileManager::Get(),Append?FILEWRITE_Append:0);
    };
    auto Confirm=[&](bool Valid,const TCHAR* Caption){
        if(!Valid)++Failures;
        Save(TEXT("route.txt"),FString::Printf(TEXT("%s %d.%03d %s\n"),Valid?TEXT("OK"):TEXT("FAIL"),Leg,N,Caption),true);
    };
    auto Finish=[&](){
        Save(TEXT("done.txt"),FString::Printf(TEXT("legs=%d failures=%d"),Leg+1,Failures));
        FPlatformMisc::RequestExit(false);
    };
    if(N>605+(Stage==1&&Stored&&Noel?Noel->Stops.Num()*5+20:0)||Stage>6){
        Confirm(false,TEXT("unexpected route, timed out"));Finish();return;
    }
    auto Key=[&](int Start,FKey K){
        if(N!=Start&&N!=Start+3)return;
        auto* V=GetWorld()->GetGameViewport();
        FInputKeyEventArgs Event(V?V->Viewport:nullptr,FInputDeviceId::CreateFromInternalId(0),K,N==Start?IE_Pressed:IE_Released,
            N==Start?1.f:0.f,false,FPlatformTime::Cycles64());
        PC.InputKey(Event);
    };
    auto Capture=[&](const TCHAR* Name){
        FScreenshotRequest::RequestScreenshot(Out/(FString(Name)+TEXT(".png")),false,false);
    };
    auto CheckPreference=[&](bool Expected){
        FConfigFile Disk;
        const FString File=FConfigCacheIni::GetDestIniFilename(TEXT("GameUserSettings"),nullptr,*FPaths::GeneratedConfigDir());
        Disk.Read(File);
        bool Setting=!Expected;
        Confirm(Disk.GetBool(TEXT("Tidefront.Atelier"),TEXT("Christmas"),Setting)&&Setting==Expected,
            Expected?TEXT("saved Christmas preference"):TEXT("saved ordinary preference"));
    };
    auto Home=[&](){return Tide&&Tide->Page==shore::Page::Home&&!Tide->InGame;};
    auto Winter=[&](){return Christmas&&!WelcomeOn&&Light==ZQ::Moonlight&&Noel&&Noel->On&&!Noel->Missing;};
    auto Suite=[&](){return !Tide&&Residence&&Residence->Ready&&!Aerial&&FVector::DistSquared(
        GetActorLocation(),shore::Pos(FResidenceScene::ModelRoom().point(0,-1.12f,1.67f)))<40000.;};
    const bool Prime=FParse::Param(FCommandLine::Get(),TEXT("NoelPrime"));
    if(!Leg&&N==1)Save(TEXT("route.txt"),Prime?TEXT("Choose winter and quit\n"):TEXT("Holiday travel\n"),Stored);
    if(Prime){
        if(N==44)Confirm(Home()&&!Christmas,TEXT("fresh profile defaults to ordinary"));
        Key(51,EKeys::F5);
        if(N==156){
            Confirm(Home()&&Winter(),TEXT("chose Christmas before restart"));
            CheckPreference(true);
            Save(TEXT("primed.txt"),Failures?TEXT("FAIL"):TEXT("PASS"));
            FPlatformMisc::RequestExit(false);
        }
        return;
    }
    switch(Stage){
    case -1:
        if(N==106){
            const bool Dorm=FParse::Param(FCommandLine::Get(),TEXT("Suite"));
            Confirm(Winter()&&(Dorm?(Suite()&&EnteredResidence&&!EnteredCampus):
                (!Tide&&EnteredCampus&&!EnteredResidence&&Aerial)),TEXT("direct Christmas walk"));
            if(FParse::Param(FCommandLine::Get(),TEXT("SnowTrail")))
                Confirm(Noel&&Noel->TrailIndex==0&&Noel->Stops.Num()>0&&
                    FVector::Dist(GetActorLocation(),Noel->Stops[0].Eye)<30.,TEXT("shortcut opens the first stop"));
            Capture(TEXT("00_direct"));
        }
        Key(119,EKeys::F10);
        break;
    case 0:
        if(N==44){
            Confirm(Home()&&(HolidayStart?Winter():!Christmas),Stored?TEXT("remembered Christmas on restart"):TEXT("requested start"));
            if(Failures){Finish();return;}
        }
        if(!HolidayStart)Key(51,EKeys::F5);
        if(N==156){
            Confirm(Home()&&Winter(),TEXT("winter cover"));
            if(!HolidayStart||Stored)CheckPreference(true);
            Capture(TEXT("01_title"));
        }
        Key(169,Stored?EKeys::K:EKeys::F8);
        break;
    case 1:
        if(Stored&&Noel){
            // In the restart test, visit all stops and wrap to the first before continuing.
            const int Count=Noel->Stops.Num();
            if(N==10)Confirm(Count>=12&&Noel->TrailIndex==0,TEXT("K from the title starts at the lake"));
            for(int I=0;I<Count;++I){
                const int At=16+I*5;
                Key(At,EKeys::Right);
                const int Next=(I+1)%Count;
                if(N==At+2)Confirm(Noel->TrailIndex==Next&&FVector::Dist(GetActorLocation(),Noel->Stops[Next].Eye)<30.&&
                    Aim.Vector().Equals((Noel->Stops[Next].Look-Noel->Stops[Next].Eye).GetSafeNormal(),.001)&&
                    FMath::Abs(TargetZoom-Noel->ViewAngle(Noel->Stops[Next].Fov))<.01f,
                    TEXT("trail location"));
            }
            N-=Count*5+20;
            if(N<=0)break;
        }
        if(N==87){
            Confirm(!Tide&&EnteredCampus&&!EnteredResidence&&Aerial&&Winter(),Stored?TEXT("campus at night"):TEXT("F8 through the gate"));
            if(!Stored)Confirm(Noel&&Noel->TrailIndex<0&&FVector::Dist(GetActorLocation(),Site(0,-30.1,2.74))<30.,
                TEXT("F8 still opens the gate after a shortcut launch"));
            Capture(Stored?TEXT("02_trail"):TEXT("02_gate"));
        }
        Key(89,EKeys::K);Key(93,EKeys::Right);Key(96,EKeys::Left);
        if(N==98)Confirm(Noel&&Noel->TrailIndex==int(Stored)&&Noel->Stops.Num()>=12&&
            FVector::Dist(GetActorLocation(),Noel->Stops[int(Stored)].Eye)<30.,TEXT("K starts the trail and arrows step forward and back"));
        Key(99,EKeys::F5);
        if(N==157){Confirm(Winter()&&FVector::Dist(GetActorLocation(),Site(-4.82,78.942,2.572))<120.,TEXT("F5 tree"));Capture(TEXT("03_tree"));}
        Key(162,EKeys::F9);
        if(N==239){Confirm(Winter()&&FVector::Dist(GetActorLocation(),Noel->Ball)<60.,TEXT("F9 desktop"));Capture(TEXT("04_globe"));}
        Key(251,EKeys::F6);
        if(N==307){Confirm(Suite()&&Winter(),TEXT("F6 from a walk"));Capture(TEXT("05_door"));}
        Key(318,EKeys::J);
        if(N==346){
            Confirm(Winter()&&Noel->Riding&&Aerial&&Noel->RideView==0,TEXT("J boards the Christmas circuit"));
            Capture(TEXT("11_chase"));
        }
        Key(348,EKeys::SpaceBar);Key(354,EKeys::Right);
        if(N==373){
            Confirm(Noel&&Noel->RidePaused&&Noel->RideView==1,TEXT("hold and change camera"));
            Capture(TEXT("12_side"));
        }
        Key(378,EKeys::Right);
        if(N==396){Confirm(Noel&&Noel->RideView==2,TEXT("rider camera"));Capture(TEXT("13_seat"));}
        Key(398,EKeys::Right);Key(405,EKeys::SpaceBar);
        if(N==425){Confirm(Noel&&!Noel->RidePaused&&Noel->RideView==3,TEXT("lead camera and resume"));Capture(TEXT("14_lead"));}
        Key(434,EKeys::Escape);
        if(N==456)Confirm(Suite()&&Winter()&&!Noel->Riding,TEXT("Esc restores the room and movement"));
        Key(461,EKeys::E);
        if(N==547)Confirm(Suite()&&Residence->World&&Residence->World->nDoor>0,TEXT("E interacts after riding"));
        Key(556,EKeys::F10);
        break;
    case 2:
        if(N==83){Confirm(ReturningHome&&Home()&&Winter(),TEXT("return from winter campus"));Capture(TEXT("06_back"));}
        Key(91,EKeys::F6);
        break;
    case 3:
        if(N==119){Confirm(Suite()&&EnteredResidence&&Winter(),TEXT("direct winter dorm"));Capture(TEXT("07_home"));}
        Key(129,EKeys::E);
        if(N==188){
            Confirm(Residence&&Residence->World&&Residence->World->nDoor>0,TEXT("the festive entrance reaches a working door"));
        }
        Key(194,EKeys::F10);
        break;
    case 4:
        if(N==53)Confirm(ReturningHome&&Home()&&Winter(),TEXT("return from dorm"));
        Key(69,EKeys::F5);
        if(N==166){
            Confirm(Home()&&!Christmas&&WelcomeOn,TEXT("F5 ordinary again"));
            CheckPreference(false);
            Capture(TEXT("08_title"));
        }
        Key(176,EKeys::F8);
        break;
    case 5:
        if(N==75){
            const auto& Start=ZQ::Place(0);
            Confirm(!Tide&&EnteredCampus&&!EnteredResidence&&!Christmas&&WelcomeOn&&Aerial==Start.bFlying&&
                FVector::Dist(GetActorLocation(),Site(Start.Eye.X,Start.Eye.Y,Start.Eye.Z))<100.,TEXT("ordinary campus at main gate"));
            Capture(TEXT("09_campus"));
        }
        Key(90,EKeys::F10);
        break;
    case 6:
        if(N==97){Confirm(ReturningHome&&Home()&&!Christmas&&WelcomeOn,TEXT("ordinary home after all travel"));Capture(TEXT("10_end"));}
        if(N==125)Finish();
        break;
    }
}
