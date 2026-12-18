#pragma once
#include "CoreMinimal.h"

namespace ZQ
{
    struct RouteStop
    {
        const TCHAR* Name;
        const TCHAR* Caption;
        FVector A,B,LookA,LookB;
        float FovA,FovB,Duration;
        int32 Daylight;
    };
    const RouteStop& Leg(int32 Index);
    int32 Legs();
    void Pose(const RouteStop& Stop, float T, FVector& Eye, FVector& Look, float& Field);
}

