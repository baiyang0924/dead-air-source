#pragma once
#include "CoreMinimal.h"
#include "Commandlets/Commandlet.h"
#include "FieldArtCommandlet.generated.h"

UCLASS()
class UFieldArtCommandlet : public UCommandlet
{
    GENERATED_BODY()
public:
    UFieldArtCommandlet();
    virtual int32 Main(const FString& Params) override;
};

