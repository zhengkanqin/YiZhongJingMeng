#pragma once
#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "DreamGear.generated.h"

class ACharacter;
class UCameraComponent;
class UPointLightComponent;
class UStaticMeshComponent;
class UMaterialInstanceDynamic;
class USoundWaveProcedural;
class UAudioComponent;

namespace DreamGear
{
    // No dependency on the tour, a particular map, or a game mode.
    enum EViewPart : int32
    {
        Piece, Grip, Support, Magazine, Mechanism, Flame, SleeveRight, SleeveLeft,
        IndexFinger, LoadingGrip, ReleaseGrip, SealHalo, Thumb, TriggerLever, Feed, ViewPartCount
    };
    enum ESlot : int32 { Empty, Kite, Rook, Reed, Dusk, Pulse, Mist, Ward, Swift, Vault, Veil, Count };
    struct FItem
    {
        const TCHAR *Name,*Category,*Mesh,*Detail;
        int Capacity;
        float Interval,Kick,Spread,Reload;
    };
    const FItem& Item(int Index);
    inline bool Gun(int I){return I>=Kite&&I<=Dusk;}
    inline bool Rifle(int I){return I==Reed||I==Dusk;}
    inline bool Throwable(int I){return I==Pulse||I==Mist;}
    inline bool Rune(int I){return I>=Ward&&I<=Veil;}
    UStaticMesh* Mesh(const TCHAR* Name);
    UStaticMeshComponent* Prop(AActor* Owner,USceneComponent* Attach,const TCHAR* Name,bool bFirstPerson=false);
    UMaterialInstanceDynamic* Paint(UStaticMeshComponent* Part,FLinearColor Hue,float Strength,int Slot=0);
    const FLinearColor& Hue(int I);
}

struct FDreamDebris
{
    enum EKind : uint8 { Casing,Mark,TargetHole,Canister,Fog,Wave,Shard,Ring,Vapour,Tracer,KindCount };
    EKind Kind=Shard;
    TWeakObjectPtr<UStaticMeshComponent> Mesh;
    TWeakObjectPtr<UMaterialInstanceDynamic> Tint;
    FVector Speed=FVector::ZeroVector,Origin=FVector::ZeroVector;
    float Age=0,Duration=0,Factor=1;
    int Selector=0,PracticeId=0;
};

UCLASS(ClassGroup=(Gameplay),meta=(BlueprintSpawnableComponent))
class ZHIJIANGCAMPUS_API UDreamGear : public UActorComponent
{
    GENERATED_BODY()
public:
    UDreamGear();
    void Bind(ACharacter* Character,UCameraComponent* Eyes);
    void Suspend(bool Reset=false);
    void Resume();
    void Select(int Slot,bool Instant=false);
    void Equip(int Slot);
    void Reload();
    void InspectItem();
    void Update(float Dt,APlayerController* Input,bool bMenu,bool bAudio,float BaseFov,bool bAcceptActions=true);
    void MoveCamera(float Dt,FVector2D Look,float Right,bool Sprint,bool Crouched);
    void MixAudio(float* Dest,int32 Length,float SampleStep);
    void BeginAim(bool Held);
    void Trigger(bool Pressed,bool Held);
    void CastRune(int Type);
    void ClearVeil();
    void Practice();
    bool Absorb(float Damage);
    bool IsPhasing() const{return Remaining[DreamGear::Veil]>0;}
    float Charge() const { return Recovery; }
    bool Active() const{return bActive;}
    bool Ready() const{return Parts[DreamGear::Piece]!=nullptr;}
    bool Changing() const{return NextSlot!=INDEX_NONE||DrawLeft>.07f;}
    float ReloadProgress() const;
    bool DryReload() const{return bDry&&ReloadLeft>0;}
    bool StableHold() const;
    bool ContactOK() const;
    float SightError() const;
    float InspectTime() const{return Inspect;}
    float Clearance() const{return Wall;}
    bool Obstructed() const{return bBlocked||Wall>.88f;}
    bool CanSprint() const{return !bAim&&Aim<.23f&&Stance<.16f&&ClockShot<=0&&ReloadLeft<=0&&Inspect<=0&&Recovery<=0&&Thrown<=0;}
    float ViewFov() const;
    bool TargetUp() const{return Target!=nullptr;}
    float SpeedFactor() const;
    float ZoomFactor(float Base) const;
    int Selected=0,Ammo[DreamGear::Count]={};
    float Remaining[DreamGear::Count]={},Cooldown[DreamGear::Count]={};
    float Aim=0,ReloadLeft=0,DrawLeft=0,HitFlash=0,Spread=0,ShieldFlash=0,PulseFlash=0;
    int Score=0,Shots=0,LastPoints=0,Hits=0;
    float LastResult=0;
    void SetWheel(bool Open);
    bool bWheel=false;
    int WheelIndex=-1;
    float WheelHint=0;
    float RunePulse=0;
    int RuneIndex=0;
    FLinearColor Accent=FLinearColor::White;
    FRotator KickOffset=FRotator::ZeroRotator;
    int RoundsFired=0,Blocks=0,Throws=0;
    int CountFX(FDreamDebris::EKind Kind) const;
    bool CheckMeshes() const;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
private:
    UPROPERTY(Transient) TObjectPtr<ACharacter> Carrier;
    UPROPERTY(Transient) TObjectPtr<UCameraComponent> Eye;
    UPROPERTY(Transient) TObjectPtr<USceneComponent> Mount;
    UPROPERTY(Transient) TObjectPtr<UStaticMeshComponent> Parts[15];
    UPROPERTY(Transient) TObjectPtr<UMaterialInstanceDynamic> HaloTint;
    UPROPERTY(Transient) TObjectPtr<UMaterialInstanceDynamic> DotTint;
    UPROPERTY(Transient) TObjectPtr<UMaterialInstanceDynamic> TrailTint;
    UPROPERTY(Transient) TObjectPtr<UPointLightComponent> Flash;
    UPROPERTY(Transient) TObjectPtr<UStaticMeshComponent> Target;
    UPROPERTY(Transient) TObjectPtr<UStaticMeshComponent> Shell;
    UPROPERTY(Transient) TObjectPtr<UStaticMeshComponent> Lattice;
    UPROPERTY(Transient) TObjectPtr<UMaterialInstanceDynamic> ShellTint;
    UPROPERTY(Transient) TObjectPtr<UMaterialInstanceDynamic> LatticeTint;
    UPROPERTY(Transient) TObjectPtr<UMaterialInstanceDynamic> SparkTint;
    UPROPERTY(Transient) TObjectPtr<UPointLightComponent> CharmLight;
    struct FSoundEvent { int Type=0; float Amp=1,Phase=0,Length=0,Noise=0,Bass=0,Roll=0; };
    TArray<FSoundEvent> SoundEvents;
    FRandomStream SoundStream{31933};
    TArray<FDreamDebris> Debris;
    FRandomStream Stream{4138};
    FRandomStream FxStream{30175};
    FVector SafePlace=FVector::ZeroVector,FieldAt=FVector::ZeroVector;
    FVector2D Drift=FVector2D::ZeroVector;
    FVector2D Impulse=FVector2D::ZeroVector;
    int NextSlot=INDEX_NONE,PracticeId=0;
    float Lowering=0,Wall=0,TriggerBend=0,EmptySlide=0;
    float QueuedPress=0;
    bool bBlocked=false;
    bool bDry=false,bSlideClick=false,bDoNotFire=false;
    FVector MuzzlePosition() const;
    FVector MagHold() const;
    FVector WorldSocket(const FVector& Local) const;
    float SightHeight() const;
    FQuat OpticalAxis() const;
    void Arm(bool Right,const FVector& Wrist,const FTransform& Pose,float Twist);
    void PoseReload(float Phase,bool Long);
    void PoseHands(float Phase,bool Long);
    void PoseEffects(float Dt);
    void PoseSlide(float Phase);
    void UpdateClearance(float Dt);
    void DecayKick(float Dt);
    float RestHeight=89,RestJump=350,Clock=0,Stride=0,Bob=0,Sideways=0,Run=0,LastUp=0,Landing=0,Stance=0;
    float Punch=0,SideKick=0,Pitch=0,Yaw=0;
    float Recovery=0,ClockShot=0,Thrown=0,Inspect=0,OutOfAmmo=0,FireDelay=0,CastTime=0;
    int Windup=0;
    float CastPower=0;
    void ReleaseThrow();
    bool bActive=false,bSound=true,bAim=false,bReloadClick=false,bReadyClick=false;
    bool SafeStand(FVector Here,FVector& Valid) const;
    void Position(float Dt);
    void Fire();
    void Throw();
    void AdvanceFX(float Dt);
    void Burst(FVector At,int Kind,int PracticeAtRelease);
    void Play(int Type,float Level=1.f);
    void Pop(FDreamDebris::EKind Kind,FVector At,FVector V,float Lifetime,int Index=0,float Factor=1.f);
    void PutTargetAway();
    void StopFX();
};
