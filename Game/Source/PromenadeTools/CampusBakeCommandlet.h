#pragma once
#include "CoreMinimal.h"
#include "Commandlets/Commandlet.h"
#include "CampusBakeCommandlet.generated.h"

UCLASS()
class UCampusBakeCommandlet : public UCommandlet
{
    GENERATED_BODY()
public:
    UCampusBakeCommandlet();
    virtual int32 Main(const FString& Params) override;
};

