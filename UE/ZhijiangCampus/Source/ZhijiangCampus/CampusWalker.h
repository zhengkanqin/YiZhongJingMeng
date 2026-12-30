#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "CampusWalker.generated.h"

class UCameraComponent;

UCLASS()
class ZHIJIANGCAMPUS_API ACampusWalker : public ACharacter
{
    GENERATED_BODY()
public:
    ACampusWalker();
    UPROPERTY(BlueprintReadOnly,VisibleAnywhere,Category="Campus")
    TObjectPtr<UCameraComponent> Lens;

    void Navigate(float Forward, float Right, float Lift, bool Fast);
    void SetFreeCamera(bool bFree);
    bool FindStandingPlace(FVector At, FVector& Out) const;
    void Place(const FVector& At, const FRotator& Look);
    void Halt();
    virtual void FellOutOfWorld(const UDamageType& DmgType) override;
};

