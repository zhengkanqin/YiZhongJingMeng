#pragma once
#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "DreamGear.generated.h"

class ACharacter;
class ADreamBook;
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
struct FPostProcessSettings;

namespace DreamGear
{
    // No dependency on the tour, a particular map, or a game mode.
    enum EViewPart : int32
    {
        Piece, Grip, Support, Magazine, Mechanism, Flame, SleeveRight, SleeveLeft,
        IndexFinger, LoadingGrip, ReleaseGrip, SealHalo, Thumb, TriggerLever, Feed, ViewPartCount
    };
    // Slot numbers are persisted in the album. Append new items after the old ones.
    enum ESlot : int32 { Empty, Kite, Rook, Reed, Dusk, Pulse, Mist, Ward, Swift, Vault, Veil, Broom, Racket, Sword, Cloak, Torch, NightSight,
        EnergyCharm, Noodles, Chips, Coke, CokeZero, Pepsi, PepsiZero, Count };
    constexpr int BagColumns=6,BagCells=BagColumns*4;
    enum EBagPage : int32 { Pack, Creative, Scenes };
    constexpr int Runes[]={Ward,Swift,Vault,Veil,Cloak,NightSight};
    constexpr float RuneDuration(int I){return I==Ward?11.f:I==Veil?6.f:I==NightSight?60.f:12.f;}
    struct FItem
    {
        const TCHAR *Name,*Category,*Mesh,*Detail;
        int Capacity;
        float Interval,Kick,Spread,Reload;
        float Damage=0.f,HeavyDamage=0.f;
    };
    const FItem& Item(int Index);
    inline bool Gun(int I){return I>=Kite&&I<=Dusk;}
    inline bool Rifle(int I){return I==Reed||I==Dusk;}
    inline constexpr int RookPellets=9;
    float PelletDamage(int Slot,float Distance);
    inline bool Throwable(int I){return I==Pulse||I==Mist;}
    // Ground dust uses this same horizontal footprint on the tenth sweep.
    inline constexpr int MistPlumes=36;
    inline constexpr float MistRadiusMin=149.f,MistRadiusMax=218.f;
    constexpr float MistRing(int I){return I<5?48.f:I<16?186.f:365.f;}
    inline bool Rune(int I){return (I>=Ward&&I<=Veil)||I==Cloak||I==NightSight||I==EnergyCharm;}
    inline bool Food(int I){return I>=Noodles&&I<=PepsiZero;}
    inline constexpr int StackLimit(int I){return I>Empty&&I<Count?5:1;}
    inline int FoodHealthChange(int I)
    {
        constexpr int Amounts[]={50,25,30,22,-3,32};
        static_assert(UE_ARRAY_COUNT(Amounts)==PepsiZero-Noodles+1);
        return Food(I)?Amounts[I-Noodles]:0;
    }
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
    bool SideKey(float Dt,bool Right,bool Pressed,bool Held,bool HasInteraction);
    float ShotHalfAngle() const;
    FVector ShotDirection(FRandomStream& Random,int Pellet=INDEX_NONE) const;
    void Trigger(bool Pressed,bool Held,bool AltPressed=false,bool AltHeld=false);
    void CastRune(int Type);
    void ClearVeil();
    void ToggleTorch();
    bool TorchOn() const;
    bool HasNightSight() const{return bActive&&!bWheel&&(Selected==DreamGear::Sword||Remaining[DreamGear::NightSight]>0);}
    void SetDarkness(float Level){Darkness=FMath::Clamp(Level,0.f,1.f);}
    void UpdateLighting(float Dt,bool Inside,bool LampsOn);
    FLinearColor SmokeVeil() const;
    float BeamLevel() const;
    float SightLevel() const;
    void ApplyNightSight(FPostProcessSettings& View) const;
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
    int32 DustAreas() const {return BroomDust.Num();}
    float DustTime(int32 Area=0) const {return BroomDust.IsValidIndex(Area)?BroomDust[Area].Left:0.f;}
    int32 DustSweeps(int32 Area=0) const {return BroomDust.IsValidIndex(Area)?BroomDust[Area].Sweeps:0;}
    float DustExtent() const;
    bool ForecastVisible() const;
    float ForecastHeight() const {return ArcPeak;}
    double ForecastRange() const {return FVector::Dist2D(ArcEnd,GetOwner()->GetActorLocation());}
    double ForecastError() const {return FVector::Dist(LastBurstPoint,ArcEnd);}
    float HealthRatio() const { return FMath::Clamp(Health/100.f,0.f,1.f); }
    static constexpr int MaxEnergy=3;
    void ResetSupplies();
    void ClearPack();
    int CellItem(int Cell) const;
    int CellFor(int Slot) const;
    bool MoveCell(int From,int To);
    void BeginDemoBag();
    void EndDemoBag();
    void BeginPreviewBag();
    void EndPreviewBag();
    void LoadSupplies(const TArray<FString>& Data);
    void WriteSupplies(FString& Data) const;
    float EatProgress() const{return EatLeft>0?1.f-EatLeft/EatSeconds:0.f;}
    bool HasItem(int Slot) const;
    bool AdjustStock(int Slot,int Delta);
    int ScrollSlot(int Direction) const;
    int Stock[DreamGear::Count]={};
    int BagTab=DreamGear::Pack,SceneRow=0;
    bool bEnergySealed=false,bBagDirty=false;
    FString Feedback;
    float FeedbackLeft=0;
    void FeedbackText(const FString& Text);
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
    bool CanSprint() const{return !bAim&&Aim<.23f&&FMath::Abs(LeanAmount)<.05f&&Stance<.16f&&ClockShot<=0&&ReloadLeft<=0&&Inspect<=0&&Recovery<=0&&Thrown<=0;}
    float ViewFov() const;
    bool TargetUp() const{return Target!=nullptr;}
    void AdvanceRacket(float MovingSeconds);
    float RacketProgress() const{return float(RacketSeconds/RacketDuration);}
    float SpeedFactor() const;
    float ZoomFactor(float Base) const;
    int Selected=0,Ammo[DreamGear::Count]={};
    int Quick[3]={DreamGear::Kite,DreamGear::Rook,DreamGear::Reed};
    void AssignQuick(int Index,int Slot);
    float Remaining[DreamGear::Count]={},Cooldown[DreamGear::Count]={};
    float Aim=0,ReloadLeft=0,DrawLeft=0,HitFlash=0,Spread=0,ShieldFlash=0,PulseFlash=0;
    // The obscuring veil fades independently of the light scattered by the cloud.
    static constexpr float SmokeOpacity=.98f;
    static constexpr float SmokeRecovery=10.f;
    float SmokeBlind=0.f;
    int Score=0,Shots=0,LastPoints=0,Hits=0,PlateHits=0;
    float LastResult=0;
    void SetWheel(bool Open);
    bool bWheel=false;
    int WheelIndex=-1;
    float WheelHint=0;
    float RunePulse=0;
    float MeleeSwing=0;
    float Health=100.f,Exhausted=0.f;
    int Energy=MaxEnergy;
    int RuneIndex=0;
    FLinearColor Accent=FLinearColor::White;
    FRotator KickOffset=FRotator::ZeroRotator;
    int RoundsFired=0,Blocks=0,Throws=0;
    int CountFX(FDreamDebris::EKind Kind) const;
    bool CheckMeshes() const;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
private:
    static constexpr float EatSeconds=1.15f;
    float EatLeft=0;
    void FinishFood();
    // Cells store item IDs. Counts, active gear and shortcuts are keyed by ID
    // so a move never has to retarget equipped items, effects or bindings.
    int Cells[DreamGear::BagCells]={};
    int FreeCell() const;
    void LoadCells(const FString* Layout);
    struct FSupplies
    {
        int Stock[DreamGear::Count],Cells[DreamGear::BagCells],Quick[3],Energy;
        float Health;
    };
    void SaveSnapshot(FSupplies& Snapshot) const;
    void RestoreSnapshot(const FSupplies& Snapshot);
    TOptional<FSupplies> TravelBag,PreviewBag;
    static constexpr double RacketDuration=10.;
    double RacketSeconds=0.;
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
    float Darkness=0.f,RoomShade=0.f,RoomGlow=0.f,Spill=0.f;
    float SightStrength() const;
    UPROPERTY(Transient) TObjectPtr<USpotLightComponent> Beam;
    UPROPERTY(Transient) TObjectPtr<USpotLightComponent> Fill;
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
    struct FDustPlume
    {
        TWeakObjectPtr<UStaticMeshComponent> Mesh;
        TWeakObjectPtr<UMaterialInstanceDynamic> Tint;
        FVector Drift=FVector::ZeroVector,Destination=FVector::ZeroVector;
        float Radius=0,TargetRadius=0,Age=0;
    };
    struct FDustArea
    {
        FVector Origin=FVector::ZeroVector,Normal=FVector::UpVector,Across=FVector::RightVector;
        int32 Sweeps=0;
        float Left=0,LastSweep=0;
        TArray<FDustPlume> Plumes;
    };
    TArray<FDustArea> BroomDust;
    void SpreadDust(FDustArea& Area);
    bool SweepFloor(FHitResult& Hit,const FVector& At,const FQuat& Axis,double Reach,float Radius);
    void TickDust(float Dt);
    void RemoveDust(int32 Index);
    FRandomStream Stream{4138};
    FRandomStream FxStream{30175};
    FVector FieldAt=FVector::ZeroVector;
    FVector2D Drift=FVector2D::ZeroVector;
    FVector2D Impulse=FVector2D::ZeroVector;
    int NextSlot=INDEX_NONE,PracticeId=0;
    float Lowering=0,Wall=0,TriggerBend=0,EmptySlide=0;
    float LeanAmount=0,LeftWait=0,RightWait=0;
    bool bGunPressed=false,bGunHeld=false;
    float QueuedPress=0;
    bool bBlocked=false;
    bool bVaultFlight=false;
    bool bDry=false,bSlideClick=false,bDoNotFire=false;
    uint8 SpentShells=0;
    FVector MuzzlePosition(bool JustFired=false) const;
    void PoseRook(float Phase);
    void EjectShells();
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
    void TracePellet(const FVector& Muzzle,int Pellet,TMap<ADreamBook*,float>& Strikes);
    void MeleeHit();
    void Throw();
    void AdvanceFX(float Dt);
    void Burst(FVector At,int Kind,int PracticeAtRelease);
    void Play(int Type,float Level=1.f);
    void Pop(FDreamDebris::EKind Kind,FVector At,FVector V,float Lifetime,int Index=0,float Factor=1.f,const FHitResult* Surface=nullptr);
    void PutTargetAway();
    void StopFX();
};
