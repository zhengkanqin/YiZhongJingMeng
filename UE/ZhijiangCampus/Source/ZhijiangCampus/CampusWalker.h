#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "GameFramework/DamageType.h"
#include "CampusWalker.generated.h"

class UCameraComponent;
class UDreamGear;

// Keep landing damage distinct from projectiles and environmental hits in flight.
UCLASS()
class ZHIJIANGCAMPUS_API UCampusFallDamage : public UDamageType
{
    GENERATED_BODY()
};

UCLASS()
class ZHIJIANGCAMPUS_API ACampusWalker : public ACharacter
{
    GENERATED_BODY()
public:
    ACampusWalker();
    virtual void BeginPlay() override;
    virtual void MoveBlockedBy(const FHitResult& Impact) override;
    virtual void CalcCamera(float DeltaTime,FMinimalViewInfo& OutResult) override;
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
    bool bRacketMoving=false;
    UFUNCTION()
    void TrackRacketMove(float DeltaSeconds,FVector OldLocation,FVector OldVelocity);
    void TryCrossWall(const FVector& Direction);
    void ChangeStance(float HalfHeight);
};
