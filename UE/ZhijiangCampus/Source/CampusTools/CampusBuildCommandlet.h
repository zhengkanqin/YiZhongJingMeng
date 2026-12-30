#pragma once
#include "CoreMinimal.h"
#include "Commandlets/Commandlet.h"
#include "CampusBuildCommandlet.generated.h"

/** Editor-only scene builder. Requires the static data from PrepareCampus.py. */
UCLASS()
class UCampusBuildCommandlet : public UCommandlet
{
    GENERATED_BODY()
public:
    UCampusBuildCommandlet();
    virtual int32 Main(const FString& Params) override;
};

