#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "DreamBook.generated.h"

class ACampusWalker;
class UPointLightComponent;
class USphereComponent;
class UStaticMeshComponent;

struct FBookSubject
{
    const TCHAR *Name,*Spell,*Counter,*Affliction,*Effect;
    uint32 Color;
    float Duration,Damage,Flight,Tempo;
};

UCLASS(Transient)
class ADreamBook final : public AActor
{
    GENERATED_BODY()
public:
    ADreamBook();
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    void Open(ACampusWalker* Reader,bool Campus=false);
    void Choose(int Which,bool Trial);
    void PlaceOnCampus(const FVector& Spot,bool Fixed,int Order);
    void ResetAttack();
    void Separate(const FVector& Push){Separation=Push;}
    void CycleTest();
    void Advance(float Dt);
    bool Strike(float Damage);
    const FBookSubject& Leaf() const;
    static const FBookSubject& SubjectInfo(int Which);
    bool Cursed(int Type) const {return Subject==Type&&Status>0;}
    bool Complete() const;
    static constexpr int Count=9;
    static constexpr float Wind=2.55f,Release=3.86f;
    enum class ETest : uint8 { Combat, Dummy, Range };
    ETest Test=ETest::Combat;
    int Subject=0;
    bool bTrial=false,bStruck=false,bEvaded=false,bFrozen=false;
    float Age=0,Status=0,HP=100,Down=0,Recoil=0,Turn=0,Impact=0;
    TArray<int32> SavedAmmo;
private:
    UPROPERTY() TObjectPtr<ACampusWalker> Player;
    UPROPERTY() TObjectPtr<AActor> Archive;
    UPROPERTY() TObjectPtr<USphereComponent> Body;
    UPROPERTY() TObjectPtr<USceneComponent> Hinge;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Cover;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Eye;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Wings[2];
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Tail[2];
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Leaves[12];
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Dial;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Circle;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Halo;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> AimPoint;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Nibs[12];
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Rays[12];
    UPROPERTY() TObjectPtr<UPointLightComponent> Lantern;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Tinted;
    float Moving=0,Poison=0;
    int StoredEnergy=0;
    FVector Lock=FVector::ZeroVector,Origin=FVector::ZeroVector;
    bool bMiss=false,bCampus=false;
    float FloorZ=0,Delay=0;
    FVector Anchor=FVector::ZeroVector,Separation=FVector::ZeroVector;
    TArray<FVector> Trail;
    void BuildArchive();
    FVector PlayerHeart() const;
    bool Visible(const FVector& Target) const;
    void Follow(float Dt);
    void Attack(float T,float Previous);
    void Inflict();
    void Position(float Dt);
    void Demonstrate();
    void ClearSpell();
};
