#pragma once
#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "DreamGear.generated.h"

class ACharacter;
class UCameraComponent;
class UPointLightComponent;
class USpotLightComponent;
class UStaticMeshComponent;
class UStaticMesh;
class UInstancedStaticMeshComponent;
class UMaterialInstanceDynamic;
class USoundWaveProcedural;
class UAudioComponent;
struct FStreamableHandle;

namespace DreamGear
{
    // No dependency on the tour, a particular map, or a game mode.
    enum EViewPart : int32
    {
        Piece, Grip, Support, Magazine, Mechanism, Flame, SleeveRight, SleeveLeft,
        IndexFinger, LoadingGrip, ReleaseGrip, SealHalo, Thumb, TriggerLever, Feed, ViewPartCount
    };
    // Slot numbers are persisted in the album. Append new items after the old ones.
    enum ESlot : int32 { Empty, Kite, Rook, Reed, Dusk, Pulse, Mist, Ward, Swift, Vault, Veil, Broom, Racket, Sword, Cloak, Torch, Count };
    constexpr int BagRows=Count/2;
    constexpr int Runes[]={Ward,Swift,Vault,Veil,Cloak};
    constexpr float RuneDuration(int I){return I==Ward?11.f:I==Veil?6.f:12.f;}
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
    inline bool Rune(int I){return (I>=Ward&&I<=Veil)||I==Cloak;}
    inline bool Melee(int I){return I>=Broom&&I<=Sword;}
    UStaticMesh* Mesh(const TCHAR* Name);
    UStaticMeshComponent* Prop(AActor* Owner,USceneComponent* Attach,const TCHAR* Name,bool bFirstPerson=false);
    UMaterialInstanceDynamic* Paint(UStaticMeshComponent* Part,FLinearColor Hue,float Strength,int Slot=0);
    const FLinearColor& Hue(int I);
}

struct FDreamDebris
{
    enum EKind : uint8 { Casing,Mark,TargetHole,Canister,Fog,Wave,Shard,Ring,Vapour,Tracer,Slash,Scorch,KindCount };
    EKind Kind=Shard;
    TWeakObjectPtr<UStaticMeshComponent> Mesh;
    TWeakObjectPtr<UMaterialInstanceDynamic> Tint;
    FVector Speed=FVector::ZeroVector,Origin=FVector::ZeroVector;
    float Age=0,Duration=0,Factor=1;
    int Selector=0,PracticeId=0;
    int FlightStep=0;
    TWeakObjectPtr<UInstancedStaticMeshComponent> Surface;
    int Instance=INDEX_NONE;
    FTransform LocalMark=FTransform::Identity;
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
    void Trigger(bool Pressed,bool Held,bool AltPressed=false,bool AltHeld=false);
    void CastRune(int Type);
    void ClearVeil();
    void ToggleTorch();
    bool TorchOn() const;
    bool ThroughScope() const{return Selected==DreamGear::Dusk&&Aim>=.96f;}
    bool IsInvisible() const{return Remaining[DreamGear::Cloak]>0;}
    bool ProtectsLanding() const{return bVaultFlight||Remaining[DreamGear::Vault]>0;}
    void Practice();
    bool Absorb(float Damage);
    void TickResources(float Dt);
    bool IsPhasing() const{return Remaining[DreamGear::Veil]>0;}
    float Charge() const { return Recovery; }
    bool HighToss() const {return bHighToss&&(Recovery>0||Thrown>0);}
    bool HeavySwing() const {return bHeavy&&MeleeSwing>0;}
    bool ForecastVisible() const;
    float ForecastHeight() const {return ArcPeak;}
    double ForecastRange() const {return FVector::Dist2D(ArcEnd,GetOwner()->GetActorLocation());}
    double ForecastError() const {return FVector::Dist(LastBurstPoint,ArcEnd);}
    float HealthRatio() const { return FMath::Clamp(Health/100.f,0.f,1.f); }
    static constexpr int MaxEnergy=3;
    static constexpr float RechargeSeconds=8.f;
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
    int Quick[3]={DreamGear::Kite,DreamGear::Rook,DreamGear::Reed};
    void AssignQuick(int Index,int Slot);
    float Remaining[DreamGear::Count]={},Cooldown[DreamGear::Count]={};
    float Aim=0,ReloadLeft=0,DrawLeft=0,HitFlash=0,Spread=0,ShieldFlash=0,PulseFlash=0;
    // Half-strength vision wash applied when the player crosses a Mist cloud.
    // It decays at 0.1 per second, reaching zero five seconds after exit.
    static constexpr float SmokeOpacity=.98f;
    static constexpr float SmokeRecovery=10.f;
    float SmokeBlind=0.f;
    int Score=0,Shots=0,LastPoints=0,Hits=0;
    float LastResult=0;
    void SetWheel(bool Open);
    bool bWheel=false;
    int WheelIndex=-1;
    float WheelHint=0;
    float RunePulse=0;
    float MeleeSwing=0;
    float Health=100.f,Recharge=0.f,Exhausted=0.f;
    int Energy=MaxEnergy;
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
    UPROPERTY(Transient) TMap<int32,TObjectPtr<UStaticMeshComponent>> CachedParts;
    TSharedPtr<FStreamableHandle> PropStream;
    UPROPERTY(Transient) TObjectPtr<UMaterialInstanceDynamic> HaloTint;
    UPROPERTY(Transient) TObjectPtr<UMaterialInstanceDynamic> DotTint;
    UPROPERTY(Transient) TObjectPtr<UMaterialInstanceDynamic> TrailTint;
    UPROPERTY(Transient) TObjectPtr<UPointLightComponent> Flash;
    UPROPERTY(Transient) TObjectPtr<UPointLightComponent> BurstLight;
    float BurstGlow=0.f;
    UPROPERTY(Transient) TObjectPtr<USpotLightComponent> Beam;
    UPROPERTY(Transient) TObjectPtr<UPointLightComponent> BeamBounce;
    UPROPERTY(Transient) TObjectPtr<UMaterialInstanceDynamic> LampTint;
    UPROPERTY(Transient) TObjectPtr<UStaticMeshComponent> Target;
    UPROPERTY(Transient) TObjectPtr<UStaticMeshComponent> Shell;
    UPROPERTY(Transient) TObjectPtr<UStaticMeshComponent> Lattice;
    UPROPERTY(Transient) TObjectPtr<UMaterialInstanceDynamic> ShellTint;
    UPROPERTY(Transient) TObjectPtr<UMaterialInstanceDynamic> LatticeTint;
    UPROPERTY(Transient) TObjectPtr<UMaterialInstanceDynamic> SparkTint;
    UPROPERTY(Transient) TObjectPtr<UPointLightComponent> CharmLight;
    UPROPERTY(Transient) TObjectPtr<UInstancedStaticMeshComponent> ArcDashes;
    UPROPERTY(Transient) TObjectPtr<UStaticMeshComponent> ArcRing;
    UPROPERTY(Transient) TObjectPtr<UStaticMeshComponent> ArcBounce;
    TArray<FTransform> DashPoses;
    FVector ArcEnd=FVector::ZeroVector,LastBurstPoint=FVector::ZeroVector;
    float ArcPeak=0;
    struct FSoundEvent { int Type=0; float Amp=1,Phase=0,Length=0,Noise=0,Bass=0,Roll=0; bool bHeavyStrike=false; };
    TArray<FSoundEvent> SoundEvents;
    FRandomStream SoundStream{31933};
    TArray<FDreamDebris> Debris;
    FRandomStream Stream{4138};
    FRandomStream FxStream{30175};
    FVector FieldAt=FVector::ZeroVector;
    FVector2D Drift=FVector2D::ZeroVector;
    FVector2D Impulse=FVector2D::ZeroVector;
    int NextSlot=INDEX_NONE,PracticeId=0;
    float Lowering=0,Wall=0,TriggerBend=0,EmptySlide=0;
    float QueuedPress=0;
    bool bBlocked=false;
    bool bVaultFlight=false;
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
    float RestHeight=89,RestJump=385,Clock=0,Stride=0,Bob=0,Sideways=0,Run=0,LastUp=0,Landing=0,Stance=0;
    float Punch=0,SideKick=0,Pitch=0,Yaw=0,EyeDrop=0;
    float Recovery=0,ClockShot=0,Thrown=0,Inspect=0,OutOfAmmo=0,FireDelay=0,CastTime=0;
    int Windup=0;
    float CastPower=0;
    bool bHighToss=false,bHeavy=false,bQueuedHeavy=false;
    float SwingLength=0,HitStop=0;
    float ImpactPhase() const {return bHeavy?.548f:.416f;}
    void PoseMelee(FVector& Home,FRotator& Orient) const;
    void Swing(bool Heavy);
    void TickMelee(float Dt,bool Cancel);
    void CancelThrow();
    FVector ThrowHand() const {return bHighToss?FVector(44.6,4.5,-2.4):FVector(45.7,5.1,-12.2);}
    void UpdateForecast();
    void LaunchParams(FVector& At,FVector& Velocity,float& Duration) const;
    void AdvanceCanister(FDreamDebris& Fx,float Dt);
    void ReleaseThrow();
    bool bActive=false,bSound=true,bAim=false,bReloadClick=false,bReadyClick=false;
    void RefreshViewVisibility();
    void Position(float Dt);
    void Fire();
    void MeleeHit();
    void Throw();
    void AdvanceFX(float Dt);
    void Burst(FVector At,int Kind,int PracticeAtRelease);
    void Play(int Type,float Level=1.f);
    void Pop(FDreamDebris::EKind Kind,FVector At,FVector V,float Lifetime,int Index=0,float Factor=1.f,const FHitResult* Surface=nullptr);
    void PutTargetAway();
    void StopFX();
};
