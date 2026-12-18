// Deterministic, HUD-free capture of the real-time walk. Available in local editor builds.
// The screenshot delegate returns the post-tonemap viewport. No player settings are saved.
#include "Promenade.h"
#include "Route.h"
#include "Soundscape.h"
#include "Camera/CameraComponent.h"
#include "Engine/GameViewportClient.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformProcess.h"
#include "Misc/Paths.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Serialization/Archive.h"
#include "UnrealClient.h"

#if !UE_BUILD_SHIPPING
namespace ZQ
{
    struct Film
    {
        TUniquePtr<FArchive> Pixels,Audio;
        AmbienceMix Mix;
        TArray<int16> Samples;
        FDelegateHandle Handle;
        int32 Width=0,Height=0;
        int32 Fps=30,First=0,Last=0,Limit=0,Preroll=95;
        int32 Scene=-1,Index=0,N=0,Written=0,Wait=0;
        int32 Pending=0;
        double Started=0.;
        bool Fault=false,Done=false,Flight=false;
        // Optional editor-only stream. Keep full camera frames off disk while making
        // an uncompressed 84x48 sampling grid for the same per-frame checks.
        FString StreamFolder;
        FProcHandle Encoder;
        void* Input=nullptr;
        TArray<FColor> Probe;
        bool StartStream()
        {
            const FString Binary=FPlatformMisc::GetEnvironmentVariable(TEXT("ZQ_FFMPEG"));
            if(FPaths::IsRelative(Binary)||FPaths::GetCleanFilename(Binary)!=TEXT("ffmpeg.exe")||
               !IFileManager::Get().FileExists(*Binary))return false;
            const bool Speed=FParse::Param(FCommandLine::Get(),TEXT("FilmGPU"));
            const TCHAR* Codec=Speed?
                TEXT("h264_nvenc -preset p7 -tune hq -rc vbr -cq 14 -b:v 0 -bf 3 -spatial_aq 1 -temporal_aq 1 -rc-lookahead 14"):
                TEXT("libx264 -threads 11 -preset medium -crf 14.65");
            const FString Args=FString::Printf(
                TEXT("-hide_banner -nostats -loglevel error -nostdin -n -threads 2 -f rawvideo -pixel_format bgra -video_size %dx%d -framerate %d -i pipe:0 -an -sn -vf scale=iw:ih:out_color_matrix=bt709:flags=lanczos+accurate_rnd,format=yuv420p -c:v %s -g %d -pix_fmt yuv420p -colorspace bt709 -color_primaries bt709 -color_trc bt709 silent.mp4"),
                Width,Height,Fps,Codec,Fps);
            void* Read=nullptr;
            if(!FPlatformProcess::CreatePipe(Read,Input,true))return false;
            uint32 Process=0;
            Encoder=FPlatformProcess::CreateProc(*Binary,*Args,false,true,true,&Process,-1,*StreamFolder,nullptr,Read);
            FPlatformProcess::ClosePipe(Read,nullptr);
            Probe.SetNumUninitialized(84*48);
            return Encoder.IsValid();
        }
        bool Send(const TArray<FColor>& Bitmap)
        {
            if(!Input&&!StartStream())return false;
            int Amount=0;
            const int32 Bytes=Bitmap.Num()*int32(sizeof(FColor));
            if(!FPlatformProcess::WritePipe(Input,reinterpret_cast<const uint8*>(Bitmap.GetData()),Bytes,&Amount)||Amount!=Bytes)return false;
            for(int Y=0;Y<48;++Y)
                for(int X=0;X<84;++X)
                    Probe[Y*84+X]=Bitmap[((2*Y+1)*Height/96)*Width+((2*X+1)*Width/168)];
            Pixels->Serialize(Probe.GetData(),int64(Probe.Num())*sizeof(FColor));
            return !Pixels->IsError();
        }
        void FlushStream()
        {
            if(Input){
                FPlatformProcess::ClosePipe(nullptr,Input);
                Input=nullptr;
            }
            if(Encoder.IsValid()){
                FPlatformProcess::WaitForProc(Encoder);
                int32 Code=-1;
                if(!FPlatformProcess::GetProcReturnCode(Encoder,&Code)||Code)Fault=true;
                FPlatformProcess::CloseProc(Encoder);
            }
        }
        ~Film(){FlushStream();}
        void Frame(int32 W,int32 H,const TArray<FColor>& Bitmap)
        {
            if(!Pending||Fault)return;
            if(!Width){Width=W;Height=H;}
            if(W!=Width||H!=Height||W<1||H<1||Bitmap.Num()!=W*H||!Pixels||!Audio){Fault=true;return;}
            if(StreamFolder.IsEmpty())Pixels->Serialize(const_cast<FColor*>(Bitmap.GetData()),int64(W)*int64(H)*sizeof(FColor));
            else if(!Send(Bitmap)){Fault=true;return;}
            // The fractional audio samples roll over across cuts.
            const int64 End=int64(Written+1)*AmbienceMix::Hz/Fps;
            const int32 Amount=int32(End-Mix.Samples);
            if(Amount<1||Amount>AmbienceMix::Hz){Fault=true;return;}
            Samples.SetNumUninitialized(Amount*2);
            Mix.Render(Samples.GetData(),Amount);
            Audio->Serialize(Samples.GetData(),int64(Samples.Num())*sizeof(int16));
            Fault=Pixels->IsError()||Audio->IsError();
            Pending=0;Written++;Index++;
        }
    };
}
#endif

void APromenadePawn::BeginFilm()
{
#if !UE_BUILD_SHIPPING
    if(!IsSurveying()||!FParse::Param(FCommandLine::Get(),TEXT("ZQFilm")))return;
    Recorder=MakeShared<ZQ::Film>();
    auto& R=*Recorder;
    const TCHAR* Cmd=FCommandLine::Get();
    R.Last=Views.Num()-1;
    R.Flight=FParse::Param(Cmd,TEXT("ZQFlight"));
    FParse::Value(Cmd,TEXT("ZQFirst="),R.First);
    FParse::Value(Cmd,TEXT("ZQLast="),R.Last);
    FParse::Value(Cmd,TEXT("ZQFrames="),R.Limit);
    FParse::Value(Cmd,TEXT("ZQRate="),R.Fps);
    FParse::Value(Cmd,TEXT("ZQSettle="),R.Preroll);
    R.Fps=FMath::Clamp(R.Fps,24,60);
    R.Preroll=FMath::Clamp(R.Preroll,15,450);
    R.First=FMath::Clamp(R.First,0,Views.Num()-1);
    R.Last=FMath::Clamp(R.Last,R.First,Views.Num()-1);
    if(FParse::Param(Cmd,TEXT("ZQStream")))R.StreamFolder=FPaths::ConvertRelativePathToFull(CapturePath);
    const FString FrameFile=R.StreamFolder.IsEmpty()?TEXT("frames.bgra"):TEXT("samples.bgra");
    R.Pixels.Reset(IFileManager::Get().CreateFileWriter(*(CapturePath/FrameFile)));
    R.Audio.Reset(IFileManager::Get().CreateFileWriter(*(CapturePath/TEXT("ambient.s16"))));
    R.Fault=!R.Pixels||!R.Audio;
    TWeakPtr<ZQ::Film> Ref=Recorder;
    R.Handle=UGameViewportClient::OnScreenshotCaptured().AddLambda([Ref](int32 W,int32 H,const TArray<FColor>& Frame)
    {
        if(auto Target=Ref.Pin())Target->Frame(W,H,Frame);
    });
    R.Started=FPlatformTime::Seconds();
    Lens->PostProcessSettings.bOverride_MotionBlurAmount=true;
    Lens->PostProcessSettings.MotionBlurAmount=R.Flight?.335f:.246f;
    Lens->PostProcessSettings.bOverride_MotionBlurMax=true;
    Lens->PostProcessSettings.MotionBlurMax=R.Flight?1.60f:.92f;
    FFileHelper::SaveStringToFile(TEXT("ZQ film\n"),*(CapturePath/TEXT("timing.txt")));
    Guiding=false;Page=0;Hide=true;
#endif
}
void APromenadePawn::EndFilm()
{
#if !UE_BUILD_SHIPPING
    if(!Recorder||Recorder->Done)return;
    auto& R=*Recorder;
    R.Done=true;
    if(R.Handle.IsValid())UGameViewportClient::OnScreenshotCaptured().Remove(R.Handle);
    R.Handle.Reset();
    R.FlushStream();
    if(R.Pixels&&!R.Pixels->Close())R.Fault=true;
    if(R.Audio&&!R.Audio->Close())R.Fault=true;
    R.Pixels.Reset();R.Audio.Reset();
#endif
}
bool APromenadePawn::RecordFilm()
{
#if !UE_BUILD_SHIPPING
    if(!Recorder)return false;
    auto& R=*Recorder;
    if(R.Done)return true;
    auto Log=[&](const FString& Message)
    {
        FFileHelper::SaveStringToFile(Message,*(CapturePath/TEXT("timing.txt")),
            FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM,&IFileManager::Get(),FILEWRITE_Append);
    };
    if(R.Pending&&++R.Pending>12)R.Fault=true;
    if(!R.Fault&&(R.Pending||FScreenshotRequest::IsScreenshotRequested()))return true;
    if(R.Fault||(R.Scene==R.Last&&R.Index>=R.N)){
        EndFilm();
        const auto Result=FString::Printf(TEXT("%s %d x %d, %d frames, %d fps, %lld audio frames, %.2f s\n"),
            R.Fault?TEXT("FAIL"):TEXT("OK"),R.Width,R.Height,R.Written,R.Fps,R.Mix.Samples,FPlatformTime::Seconds()-R.Started);
        Log(Result);
        if(!R.Fault)FFileHelper::SaveStringToFile(Result,*(CapturePath/TEXT("finished.txt")));
        FPlatformMisc::RequestExit(false);
        return true;
    }
    // One world-space sample per frame. Each weather pass is prerolled once
    // at the head, then follows an uninterrupted move with temporal history.
    if(R.Flight){
        bool Jump=false;
        if(R.Scene<0 || R.Index>=1){
            R.Scene=R.Scene<0?R.First:R.Scene+1;
            R.Index=0; R.N=1;
            const auto& V=Views[R.Scene];
            Jump=R.Scene==R.First || V.Light!=Light;
            if(Jump){
                R.Wait=R.Preroll+((R.Scene==R.First)?50:0);
                Environment(V.Light);
                SetTimepieces();
                Lens->PostProcessSettings.bOverride_DepthOfFieldEnabled=true;
                Lens->PostProcessSettings.DepthOfFieldEnabled=false;
                Log(FString::Printf(TEXT("Pass %d sky=%d first=%d %.2f s\n"),R.Scene,V.Light,R.Written,FPlatformTime::Seconds()-R.Started));
            }else if((R.Written%400)==0){
                Log(FString::Printf(TEXT("At %d  %.2f s\n"),R.Written,FPlatformTime::Seconds()-R.Started));
            }
        }
        const auto& V=Views[R.Scene];
        FrameCamera(Local(V.Eye),Local(V.Look),V.Fov,Jump);
        Lens->SetRelativeRotation(FRotator(0.,0.,V.Level));
        FollowShower();
        if(R.Wait>0){R.Wait--;return true;}
        R.Mix.UpdateSources(Local(V.Eye),Light,.93f,false);
        R.Pending=1;
        FScreenshotRequest::RequestScreenshot(CapturePath/TEXT("flight.png"),false,false);
        return true;
    }
    const bool Cut=R.Scene<0||R.Index>=R.N;
    if(Cut){
        R.Scene=R.Scene<0?R.First:R.Scene+1;
        R.Index=0;
        const auto& Stop=Views[R.Scene];
        R.N=Stop.Length;
        if(R.Limit>0)R.N=FMath::Min(R.Limit,R.N);
        R.Wait=R.Preroll+(R.Scene==R.First?31:0)+(Stop.Light!=Light?32:0);
        R.Wait+=(Stop.Layer!=ActiveLayer)?24:0;
        Dress(Stop);
        SetTimepieces();
        Log(FString::Printf(TEXT("Leg %02d  first=%d count=%d, sky=%d, %.2f s\n"),R.Scene,R.Written,R.N,Stop.Light,FPlatformTime::Seconds()-R.Started));
    }
    const auto& S=Views[R.Scene];
    const double U=(R.Index+.5)/R.N,Alpha=.72*U+.28*U*U*(3.-2.*U),Arch=4.*Alpha*(1.-Alpha);
    const FVector Eye=Local(FMath::Lerp(S.Eye,S.EndEye,Alpha)+S.Bulge*Arch);
    const FVector Look=Local(FMath::Lerp(S.Look,S.EndLook,Alpha)+S.Accent*Arch);
    const float FOV=FMath::Lerp(S.Fov,S.EndFov,float(Alpha));
    // Focal pulls use subject distance in centimetres. Keep the circle of
    // confusion constant across the full sensor and the portrait gate.
    if(S.Tag.StartsWith(TEXT("chronos"))) SetTimepieces(Alpha);
    auto& PP=Lens->PostProcessSettings;
    const float Subject=100.f*static_cast<float>(FVector::Dist(Eye,Look));
    const float K=FMath::SmoothStep(.17f,.83f,static_cast<float>(Alpha));
    float Fstop=0.f,Focus=Subject;
    if(S.Tag.StartsWith(TEXT("single"))||S.Tag.StartsWith(TEXT("leaflight"))) { Fstop=4.6f; Focus=Subject*.98f; }
    if(S.Tag.StartsWith(TEXT("hydrangea"))) { Fstop=1.6f; Focus=1.f/FMath::Lerp(1.f/92.f,1.f/Subject,K); }
    if(S.Tag==TEXT("dawn")) { Fstop=1.4f; Focus=1.f/FMath::Lerp(1.f/181.f,1.f/Subject,K); }
    if(S.Tag==TEXT("firstdrops")||S.Tag==TEXT("rim")) { Fstop=1.25f; Focus=Subject; }
    if(S.Tag==TEXT("waterline")){ Fstop=1.35f; Focus=FMath::Lerp(320.f,930.f,K); }
    if(S.Tag==TEXT("flash_bell")) { Fstop=1.4f; Focus=Subject*.93f; }
    if(S.Tag==TEXT("letters")) {Fstop=1.26f;}
    if(S.Tag==TEXT("motto")) {Fstop=1.3f;Focus=510.f;}
    if(S.Tag==TEXT("lectureclose")){Fstop=1.6f;Focus=1.f/FMath::Lerp(1.f/Subject,1.f/490.f,K);}
    PP.bOverride_DepthOfFieldEnabled=true;
    PP.DepthOfFieldEnabled=Fstop>0.f;
    PP.bOverride_DepthOfFieldFocalDistance=PP.bOverride_DepthOfFieldFstop=Fstop>0.f;
    PP.bOverride_DepthOfFieldSensorWidth=PP.bOverride_DepthOfFieldBladeCount=Fstop>0.f;
    if(Fstop>0.f){
        PP.DepthOfFieldSensorWidth=FParse::Param(FCommandLine::Get(),TEXT("ZQPortrait"))?20.25f:36.f;
        PP.DepthOfFieldBladeCount=8;
        PP.DepthOfFieldFstop=Fstop;
        PP.DepthOfFieldFocalDistance=Focus;
    }
    FrameCamera(Eye,Look,FOV,Cut);
    FollowShower();
    if(R.Wait>0){R.Wait--;return true;}
    R.Mix.UpdateSources(Eye,Light,.93f,false);
    R.Pending=1;
    FScreenshotRequest::RequestScreenshot(CapturePath/TEXT("monitor.png"),false,false);
    return true;
#else
    return false;
#endif
}

