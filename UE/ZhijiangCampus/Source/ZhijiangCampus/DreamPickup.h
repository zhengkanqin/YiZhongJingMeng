#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "DreamPickup.generated.h"

UCLASS(Transient)
class ZHIJIANGCAMPUS_API ADreamPickup final : public AActor
{
    GENERATED_BODY()
public:
    ADreamPickup();

    // Full local XYZ clearance in cm. Surface is the bottom centre, yaw turns +X.
    static FVector Footprint(int32 InSlot);
    bool Place(int32 InSlot,const FVector& Surface,float Yaw);
    FVector FocusPoint() const {return GetActorTransform().TransformPosition(LocalBounds.GetCenter());}
    FBox ItemBounds() const {return LocalBounds.TransformBy(GetActorTransform());}
    const FBox& LocalItemBounds() const {return LocalBounds;}
    int32 Slot=0;

private:
    FBox LocalBounds{ForceInit};
};
