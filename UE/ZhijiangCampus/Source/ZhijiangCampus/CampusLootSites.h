#pragma once
#include "CoreMinimal.h"

class UWorld;

namespace CampusLootSites
{
    struct FSite
    {
        FVector Surface; // Bottom centre of the item, in world centimetres.
        float Yaw;       // Degrees, with the long side along local X.
        int32 Slot;
    };
    void Generate(UWorld* World,int32 Seed,TArray<FSite>& Out);
}
