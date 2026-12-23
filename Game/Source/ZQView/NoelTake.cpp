#include "NoelCampus.h"
#include "Promenade.h"
#include "FieldScene.h"
#include "ResidenceScene.h"
#include "Places.h"
#include "Camera/CameraComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "UnrealClient.h"

// Offscreen camera dailies read numbers only. Filenames and destinations are confined
// to the temporary game profile. The normal player loop never reads a shot list.
void FNoelCampus::PrepareTake(){
    const auto* Args=FCommandLine::Get();
    if(P.Tide||!FParse::Param(Args,TEXT("Unattended"))||!FParse::Param(Args,TEXT("RenderOffscreen"))||!FParse::Param(Args,TEXT("NoelTake")))return;
    Out=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Noel"));
    TArray<FString> Lines;
    FFileHelper::LoadFileToStringArray(Lines,*(Out/TEXT("camera.txt")));
    int32 Rate=60;FParse::Value(Args,TEXT("NoelRate="),Rate);
    FApp::SetUseFixedTimeStep(true);FApp::SetFixedDeltaTime(1./FMath::Clamp(Rate,24,60));
    for(auto& Line:Lines){
        TArray<FString> V;Line.ParseIntoArrayWS(V);
        const bool Ordinary=V.Num()==3+FCue::Width&&V.Last()==TEXT("Ordinary");
        if(V.Num()!=2+FCue::Width&&!Ordinary)continue;
        bool OK=V[0].Len()>0&&V[0].Len()<44;
        for(auto Ch:V[0])if(!FChar::IsAlnum(Ch)&&Ch!='_')OK=false;
        if(!OK)continue;
        FCue C;C.Ordinary=Ordinary;C.Photo=V[0];C.Hold=FMath::Clamp(FCString::Atoi(*V[1]),1,350);
        for(int I=0;I<FCue::Width;I++){C.Data[I]=FCString::Atod(*V[I+2]);OK&=FMath::IsFinite(C.Data[I]);}
        if(OK)Cues.Add(C);
    }
    if(Missing||!Cues.Num()||Cues.Num()!=Lines.Num()){
        FFileHelper::SaveStringToFile(TEXT("missing assets or invalid camera table"),*(Out/TEXT("error.txt")));
        FPlatformMisc::RequestExit(false);return;
    }
    P.SetQuality(2);P.Hide=true;P.Page=0;P.Guiding=false;
    UE_LOG(LogTemp,Display,TEXT("Noel dailies %d samples at %d fps"),Cues.Num(),Rate);
}
bool FNoelCampus::Take(){
    if(FScreenshotRequest::IsScreenshotRequested())return true;
    if(Playhead>=Cues.Num()){
        FFileHelper::SaveStringToFile(FString::Printf(TEXT("frames=%d props=%d balconies=%d missing=%d"),Cues.Num(),Placed,Windows,Missing),
            *(Out/TEXT("done.txt")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
        FPlatformMisc::RequestExit(false);return true;
    }
    const auto& C=Cues[Playhead];const auto* A=C.Data;
    // Matched day/night plates use the real seasonal switch, with a cut to
    // invalidate temporal history. No preferences are changed during a take.
    const bool Change=P.Christmas==C.Ordinary;
    if(Change)P.SetChristmas(!C.Ordinary);
    const bool Cut=!Elapsed&&(Playhead==0||C.Hold>1||Change);
    P.FrameCamera({A[0],A[1],A[2]},{A[3],A[4],A[5]},float(A[6]),Cut);
    P.Lens->SetRelativeRotation(FRotator(0.,0.,A[7]));
    auto& PP=P.Lens->PostProcessSettings;
    P.Lens->PostProcessBlendWeight=1.f;
    PP.bOverride_MotionBlurAmount=true;PP.MotionBlurAmount=float(A[25]);
    PP.bOverride_MotionBlurMax=true;PP.MotionBlurMax=1.6f;
    PP.bOverride_BloomIntensity=true;PP.BloomIntensity=float(A[26]);
    PP.bOverride_VignetteIntensity=true;PP.VignetteIntensity=.32f;
    PP.bOverride_DepthOfFieldEnabled=true;PP.DepthOfFieldEnabled=A[8]>0;
    PP.bOverride_DepthOfFieldSensorWidth=true;PP.DepthOfFieldSensorWidth=float(A[27]);
    PP.bOverride_DepthOfFieldFocalDistance=true;PP.DepthOfFieldFocalDistance=FMath::Max(.1f,float(A[8]))*100;
    PP.bOverride_DepthOfFieldFstop=true;PP.DepthOfFieldFstop=float(A[9]);
    PP.bOverride_AutoExposureBias=true;PP.AutoExposureBias=float(A[28]);
    if(A[24]>=0)P.SetTimepieces((A[24]-7.-23.41/60.)/10.);
    if(P.Christmas){
        Night(float(A[10]),float(A[11]),float(A[12]),float(A[13]),float(A[14]),float(A[15]));
        Flight(A[10],{A[16],A[17],A[18]},A[19],A[20],A[21],A[22]);
        LightTree(float(A[23]));
        Post({A[29],A[30],A[31]},FRotator(A[33],A[34],A[35]),A[32],A[10]);
        if(Snow)Snow->SetScalarParameterValue(TEXT("Intensity"),FMath::Clamp(float(A[37]),0.f,1.f));
    }
    if(auto* Dome=P.Dome.Get())Dome->SetActorLocation(P.GetActorLocation());
    if(P.Residence&&P.Residence->World){
        // Take the same hinge, handle and obstruction state as the playable room.
        auto& World=*P.Residence->World;
        const double Want=FMath::Clamp(A[36],0.,1.);
        double Step=1./60.;
        if(Want>0||LastDoor>0.){
            if(DoorId==INDEX_NONE){
                auto Eye=FResidenceScene::ModelRoom().point(tf::home::doorX,-1.127f,1.22f);
                DoorId=World.doorNear(Eye,{0.f,0.f,1.f});
            }
            if(DoorId>=0)World.openDoor(DoorId,Want>=LastDoor&&Want>0.);
            World.effects.clear();
            Step=FMath::Abs(Want-LastDoor)/1.67;
            LastDoor=Want;
        }
        P.Residence->Update(float(FMath::Max(Step,.000001)),P.GetActorLocation());
    }
    if(++Elapsed>=C.Hold){
        FScreenshotRequest::RequestScreenshot(Out/(C.Photo+TEXT(".png")),false,false);
        ++Playhead;Elapsed=0;
    }
    return true;
}
