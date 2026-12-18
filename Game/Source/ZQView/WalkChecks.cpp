#include "Promenade.h"
#include "Misc/Paths.h"
#include "Misc/FileHelper.h"

void APromenadePawn::CheckWalks()
{
    FString Report;
    int Failed=0;
    for(const auto& Test:Views){
        GoTo(Test.Eye,Test.Look,75,false);
        const float Dt=1.f/FMath::Max(20.f,Test.Fov);
        for(int K=0;K<24;K++)Step(Dt,FVector::ZeroVector);
        auto To=Test.Look-Test.Eye;
        auto Len=To.Size2D();
        const auto Steps=FMath::Max(1,FMath::CeilToInt(Len/(Test.Tag.Contains(TEXT("_fast"))?607.*Dt:225.*Dt)));
        auto Delta=To.GetSafeNormal2D()*Len/Steps;
        for(int K=0;K<Steps;K++)Step(Dt,Delta);
        for(int K=0;K<30;K++)Step(Dt,FVector::ZeroVector);
        auto End=GetActorLocation();
        auto Diff=(Test.Look-End).Size2D();
        auto Pos=Local(End);
        const bool WantStop=Test.Tag.StartsWith(TEXT("stop_"));
        const bool Pass=WantStop?Diff>=25:(Diff<26&&FMath::Abs(Test.Look.Z-End.Z)<38);
        if(!Pass)Failed++;
        Report+=FString::Printf(TEXT("%s  %s  final (%.2f %.2f %.2f) error %.3f m\n"),Pass?TEXT("PASS"):TEXT("FAIL"),*Test.Tag,Pos.X,Pos.Y,Pos.Z,.01*Diff);
    }
    Report+=FString::Printf(TEXT("Total %d  Failed %d\n"),Views.Num(),Failed);
    FFileHelper::SaveStringToFile(Report,*(CapturePath/TEXT("timing.txt")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
    FFileHelper::SaveStringToFile(TEXT("ok"),*(CapturePath/TEXT("finished.txt")));
    FPlatformMisc::RequestExit(false);
}

