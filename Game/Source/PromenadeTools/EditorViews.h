#pragma once
#include "CoreMinimal.h"
#include "../ZQView/Places.h"

class UWorld;
namespace ZQStudio
{
    inline const TCHAR* MainMap=TEXT("/Game/Zhongqiao");
    inline FVector Metric(const FVector& M) {return FVector(M.X,-M.Y,M.Z)*100.;}
    inline FVector Location(int32 Index) {return Metric(ZQ::Place(Index).Eye);}
    inline FRotator Rotation(int32 Index)
    {
        const auto& View=ZQ::Place(Index);
        return Metric(View.Target-View.Eye).Rotation();
    }
    void SetBookmarks(UWorld* World);
    int32 CheckMap(bool AddToExisting);
}
