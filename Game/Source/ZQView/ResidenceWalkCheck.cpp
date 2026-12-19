#include "ResidenceScene.h"
#include "GameFramework/PlayerController.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "HAL/FileManager.h"
#include "UnrealClient.h"

// Run the actual walking component, using the same pawn, camera and
// interaction functions as the walk shortcut. No battle can enter this test.
bool FResidenceScene::CheckWalk(){
    using namespace tf::home;
    if(Trial<0||P.Tide)return false;
    if(FScreenshotRequest::IsScreenshotRequested())return true;
    const FString Out=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("SuiteCheck"));
    const auto R=ModelRoom();
    const int N=Trial++;
    if(N==0)IFileManager::Get().MakeDirectory(*Out,true);
    auto Stop=[&](const FString& Why){
        FFileHelper::SaveStringToFile(Why,*(Out/TEXT("finished.txt")));
        Trial=-1;
        if(P.CheckingPortal&&Why.StartsWith(TEXT("PASS")))P.OpenResidence(false);
        else FPlatformMisc::RequestExit(false);
        return true;
    };
    if(!Walk||!Ready||P.Aerial||P.Menu||P.Page||!P.WelcomeOn||P.WelcomePieces.Num()!=22||
       WallCount!=15||RoomCount!=rooms)return Stop(TEXT("FAILED walk or assets"));
    auto Snap=[&](const TCHAR* Tag){
        FScreenshotRequest::RequestScreenshot(Out/(FString(Tag)+TEXT(".png")),false,false);
    };
    auto Look=[&](float X,float Y,float Z){
        P.Aim=(shore::Pos(R.point(X,Y,Z))-P.GetActorLocation()).Rotation();
        P.SetActorRotation(P.Aim);
        if(auto* C=P.GetController())C->SetControlRotation(P.Aim);
    };
    auto Near=[&](float X,float Y){
        const auto Delta=shore::From(P.GetActorLocation())-R.point(X,Y,1.67f);
        return Delta.xz().len()<.04f&&FMath::Abs(Delta.y)<.192f;
    };
    if(N==60){
        if(!Near(doorX,-hall))return Stop(TEXT("FAILED F6 position"));
        Snap(TEXT("01_lock"));
    }
    if(N==66){
        P.Step(.016f,shore::Dir(R.point(doorX,.9f)-R.point(doorX,-hall))*100.);
        if(Near(doorX,.9f)||Walk->nDoor)return Stop(TEXT("FAILED closed door"));
        Shortcut();
    }
    if(N==72)Interact();
    if(N==122){
        if(Walk->nDoor!=1)return Stop(TEXT("FAILED E from hall"));
        Snap(TEXT("02_open"));
    }
    const FVector2f Route[]={
        {doorX,1.015f},{.51f,1.015f},{doorX,1.015f},{doorX,2.836f},
        {0,2.836f},{0,6.389f},{.429f,6.389f},{.429f,7.439f},{0,7.439f},
        {.429f,7.439f},{.429f,6.389f},{0,6.389f},{0,2.792f},
        {doorX,2.792f},{doorX,.814f},{doorX,-hall}
    };
    constexpr int Start=128,Frames=57;
    if(N<Start)return true;
    const int K=(N-Start)/Frames,J=(N-Start)%Frames;
    if(K<UE_ARRAY_COUNT(Route)){
        const auto& Goal=Route[K];
        if(J<40){
            const FVector By=shore::Pos(R.point(Goal.X,Goal.Y))-P.GetActorLocation();
            P.Step(1.f/60.f,FVector(By.X,By.Y,0)/(40.-J));
        }
        if(K==1)Look(.879f,.159f,1.386f);
        else if(K==7)Look(-1.31f,7.435f,1.12f);
        else if(K==8)Look(-2,19.33f,1.31f);
        else if(K>=9&&K<15)Look(doorX,.022f,1.28f);
        else Look(.053f,6.986f,1.316f);
        if(J==41&&K==8)P.SelectWeather(1);
        if(J==53){
            if(!Near(Goal.X,Goal.Y))return Stop(FString::Printf(TEXT("FAILED route %d"),K));
            if(K==1)Snap(TEXT("03_mirror"));
            if(K==4)Snap(TEXT("04_desks"));
            if(K==7)Snap(TEXT("05_balcony"));
            if(K==8)Snap(TEXT("06_weather"));
            if(K==14)Snap(TEXT("07_return"));
        }
        return true;
    }
    Look(doorX,0,1.3f);
    if(K==UE_ARRAY_COUNT(Route)&&J==2)Interact();
    if(J==53){
        if(P.Light!=1||Walk->nDoor!=2)return Stop(TEXT("FAILED weather or door close"));
        Snap(TEXT("08_closed"));
    }
    if(K>UE_ARRAY_COUNT(Route))return Stop(TEXT("PASS walk door bathroom room loggia weather return lock"));
    return true;
}
