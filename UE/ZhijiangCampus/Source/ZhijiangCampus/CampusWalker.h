#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "CampusWalker.generated.h"

class UCameraComponent;
class UDreamGear;

UCLASS()
class ZHIJIANGCAMPUS_API ACampusWalker : public ACharacter
{
    GENERATED_BODY()
public:
    ACampusWalker();
    UPROPERTY(BlueprintReadOnly,VisibleAnywhere,Category="Campus")
    TObjectPtr<UCameraComponent> Lens;

    UPROPERTY(BlueprintReadOnly,VisibleAnywhere,Category="Campus")
    TObjectPtr<UDreamGear> Gear;
    virtual float TakeDamage(float Amount,const FDamageEvent& Event,AController* InstigatorController,AActor* Source) override;
    void Navigate(float Forward, float Right, float Lift, bool Fast);
    void SetFreeCamera(bool bFree);
    void ToggleCrouch();
    void SetProne(bool Pressed);
    bool IsProne() const;
    float BaseAdjustment() const;
    virtual void OnStartCrouch(float HalfHeightAdjust,float ScaledHalfHeightAdjust) override;
    virtual void OnEndCrouch(float HalfHeightAdjust,float ScaledHalfHeightAdjust) override;
    bool FindStandingPlace(FVector At, FVector& Out) const;
    void Place(const FVector& At, const FRotator& Look);
    void Halt();
    virtual void FellOutOfWorld(const UDamageType& DmgType) override;
private:
    void ChangeStance(float HalfHeight);
};
