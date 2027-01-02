#include "CampusWalker.h"
#include "CampusGuide.h"
#include "DreamGear.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Engine/DamageEvents.h"
#include "Engine/World.h"

namespace
{
    constexpr float WalkSpeed=340.f, SprintSpeed=660.f;
}

ACampusWalker::ACampusWalker()
{
    GetCapsuleComponent()->InitCapsuleSize(28.f, 89.f);
    bUseControllerRotationPitch = false;
    bUseControllerRotationRoll = false;
    bUseControllerRotationYaw = true;
    Lens = CreateDefaultSubobject<UCameraComponent>(TEXT("Eyes"));
    Gear=CreateDefaultSubobject<UDreamGear>(TEXT("DreamGear"));
    Lens->SetupAttachment(GetCapsuleComponent());
    Lens->bUsePawnControlRotation = true;
    Lens->SetRelativeLocation(FVector(0,0,70));
    Lens->SetFieldOfView(82);
    auto* Move = GetCharacterMovement();
    Move->MaxStepHeight = 32;
    Move->SetWalkableFloorAngle(49);
    Move->MaxAcceleration = 1760;
    Move->GroundFriction = 9;
    Move->BrakingDecelerationWalking = 1940;
    Move->MaxWalkSpeed = WalkSpeed;
    Move->GetNavAgentPropertiesRef().bCanCrouch=true;
    Move->SetCrouchedHalfHeight(68.f);
    Move->bCrouchMaintainsBaseLocation=true;
    Move->MaxFlySpeed = 1040;
    Move->BrakingDecelerationFlying = 2340;
    Move->AirControl = .42f;
    Move->JumpZVelocity = 385;
    Move->GravityScale = 1.24f;
    Move->bOrientRotationToMovement = false;
    Move->bEnablePhysicsInteraction = false;
}
void ACampusWalker::BeginPlay()
{
    Super::BeginPlay();
    OnCharacterMovementUpdated.AddDynamic(this,&ACampusWalker::TrackRacketMove);
}
void ACampusWalker::MoveBlockedBy(const FHitResult& Impact)
{
    Super::MoveBlockedBy(Impact);
    // HandleImpact precedes sliding. A diagonal approach can still travel far along the wall.
    if(bRacketMoving&&Impact.bBlockingHit&&FMath::Abs(Impact.ImpactNormal.Z)<GetCharacterMovement()->GetWalkableFloorZ())
        bRacketMoving=false;
}
void ACampusWalker::TrackRacketMove(float DeltaSeconds,FVector OldLocation,FVector OldVelocity)
{
    if(Gear&&Gear->Selected==DreamGear::Racket)
    {
        // Use the movement step's elapsed time, including a running jump. Ignore floor jitter.
        const auto* Move=GetCharacterMovement();
        const bool Moving=bRacketMoving&&(Move->IsMovingOnGround()||Move->IsFalling())&&
            FVector::DistSquared2D(GetActorLocation(),OldLocation)>FMath::Square(DeltaSeconds*5.f);
        Gear->AdvanceRacket(Moving?DeltaSeconds:0.f);
    }
    bRacketMoving=false;
}
void ACampusWalker::CalcCamera(float DeltaTime,FMinimalViewInfo& OutResult)
{
    Super::CalcCamera(DeltaTime,OutResult);
    // Grade only this rendered view. The lens and the map retain their own settings.
    if(Gear)Gear->ApplyNightSight(OutResult.PostProcessSettings);
}
void ACampusWalker::Navigate(float Forward, float Right, float Lift, bool Fast)
{
    auto* Move = GetCharacterMovement();
    bRacketMoving=Gear&&Gear->Selected==DreamGear::Racket&&(Forward||Right)&&!Move->IsFlying();
    if(Gear&&!bRacketMoving&&Gear->RacketProgress()>0)Gear->AdvanceRacket(0);
    const float SpeedScale=Gear&&Gear->Active()?Gear->SpeedFactor():1.f;
    const bool Sprint=Fast&&(!Gear||!Gear->Active()||Gear->CanSprint());
    Move->MaxWalkSpeed = (Sprint ? SprintSpeed : WalkSpeed)*SpeedScale;
    Move->MaxWalkSpeedCrouched=(IsProne()?149.f:WalkSpeed)*SpeedScale;
    Move->MaxFlySpeed = Fast ? 2760.f : 890.f;
    Move->MaxAcceleration = Move->IsFlying() ? 4100.f : 1760.f*SpeedScale;
    const auto R = GetControlRotation();
    const FRotator Yaw(0,R.Yaw,0);
    const FVector Side=FRotationMatrix(Yaw).GetUnitAxis(EAxis::Y);
    if(Gear&&Gear->IsPhasing()&&(Forward||Right))
        TryCrossWall((Yaw.Vector()*Forward+Side*Right).GetSafeNormal());
    AddMovementInput(Move->IsFlying() ? R.Vector() : Yaw.Vector(), Forward);
    AddMovementInput(Side, Right);
    if(Move->IsFlying()) AddMovementInput(FVector::UpVector, Lift);
}
void ACampusWalker::TryCrossWall(const FVector& Direction)
{
    // Look for contact around the torso. A sill, skirting board or floor seam
    // touching the full capsule must not mask the wall above it.
    const auto* Body=GetCapsuleComponent();
    const double Radius=Body->GetScaledCapsuleRadius(), Half=Body->GetScaledCapsuleHalfHeight();
    const FVector Here=GetActorLocation();
    const FCollisionQueryParams Query(SCENE_QUERY_STAT(DreamWallPass),false,this);
    const auto Torso=FCollisionShape::MakeCapsule(Radius,FMath::Max(Radius,Half-18.));
    FHitResult Hit;
    auto* World=GetWorld();
    if(!World->SweepSingleByChannel(Hit,Here,Here+Direction*12.,FQuat::Identity,ECC_Pawn,Torso,Query)
        ||(Hit.GetActor()&&(Hit.GetActor()->IsA<APawn>()||Hit.GetActor()->ActorHasTag(TEXT("LakeStudy")))))return;
    // Use the plane normal for oblique approaches. At a bevel or initial
    // penetration the contact normal can be vertical or undefined.
    FVector Into=-Hit.ImpactNormal.GetSafeNormal2D();
    if(Into.IsNearlyZero()||Hit.bStartPenetrating)Into=Direction;
    if(Direction.Dot(Into)<.24)return;
    const double Front=Radius+Hit.Distance*Direction.Dot(Into);
    const FVector Side=FVector::CrossProduct(FVector::UpVector,Into)*(.57*Radius);
    const FVector High=FVector::UpVector*(.51*Half);

    // The outer wall, inner finish, chalkboard and window are separate meshes.
    // Require a broad upright surface at both heights, allowing offset panels
    // and the narrow seam between two leaves. A stair or slab edge fails here.
    for(const FVector& Height:{High,-High})
    {
        int Columns=0;
        for(const FVector& Offset:{Side,-Side,FVector::ZeroVector})
        {
            FHitResult Sample;
            const FVector From=Here+Height+Offset;
            if(World->LineTraceSingleByChannel(Sample,From,From+Into*(Front+35.),ECC_Pawn,Query)
                &&FMath::Abs(Sample.ImpactNormal.Z)<.07&&Sample.ImpactNormal.Dot(Into)<-.88
                &&(!Sample.GetActor()||!Sample.GetActor()->IsA<APawn>())&&++Columns==2)break;
        }
        if(Columns<2)return;
    }

    // Search for the nearest clear capsule instead of inferring wall thickness
    // from a matching back face. Glass can have only one face, and the last
    // blocking layer can be on a different component altogether.
    const auto* Move=GetCharacterMovement();
    const bool OnFloor=Move->IsMovingOnGround()&&Move->CurrentFloor.IsWalkableFloor();
    constexpr double MaxRise=4.;
    const auto Shape=FCollisionShape::MakeCapsule(Radius,Half);
    const double Trim=OnFloor?FMath::Min(MaxRise*.5,Half-Radius):0.;
    const auto Fit=FCollisionShape::MakeCapsule(Radius,Half-Trim);
    for(double Depth=2.;Depth<=128.;Depth+=6.)
    {
        FVector Destination=Here+Into*(Front+Depth+Radius);
        if(World->OverlapBlockingTestByChannel(Destination+FVector::UpVector*Trim,FQuat::Identity,ECC_Pawn,Fit,Query))continue;
        if(OnFloor&&World->OverlapBlockingTestByChannel(Destination,FQuat::Identity,ECC_Pawn,Shape,Query))
        {
            // The classroom terrazzo rises 2.25 cm above the corridor. Allow
            // only a walkable floor finish and verify headroom on both sides.
            const FVector Floor=Destination-FVector::UpVector*(Half+Move->CurrentFloor.GetDistanceToFloor());
            FHitResult Step;
            if(!World->LineTraceSingleByChannel(Step,Floor+FVector::UpVector*MaxRise,Floor,ECC_Pawn,Query)
                ||!Step.IsValidBlockingHit()||!Move->IsWalkable(Step))return;
            const double Rise=Step.ImpactPoint.Z-Floor.Z;
            if(Rise<=0.||Rise>MaxRise)return;
            const FVector Lift=FVector::UpVector*Rise;
            Destination+=Lift;
            if(World->SweepTestByChannel(Here,Here+Lift,FQuat::Identity,ECC_Pawn,Shape,Query)
                ||World->OverlapBlockingTestByChannel(Destination,FQuat::Identity,ECC_Pawn,Shape,Query))return;
        }
        // No collision toggle or flying mode. A ledge beyond the wall starts
        // a fall; an airborne crossing preserves the incoming vertical speed.
        TeleportTo(Destination,GetActorRotation(),false,true);
        return;
    }
}
void ACampusWalker::Halt()
{
    bRacketMoving=false;
    if(Gear)Gear->AdvanceRacket(0);
    ConsumeMovementInputVector();
    GetCharacterMovement()->StopMovementImmediately();
    StopJumping();
}
float ACampusWalker::BaseAdjustment() const
{
    return GetDefault<ACampusWalker>()->GetCapsuleComponent()->GetUnscaledCapsuleHalfHeight()-
        GetCapsuleComponent()->GetUnscaledCapsuleHalfHeight();
}
bool ACampusWalker::IsProne() const
{
    return IsCrouched()&&GetCapsuleComponent()->GetUnscaledCapsuleHalfHeight()<50.f;
}
void ACampusWalker::ChangeStance(float HalfHeight)
{
    auto* Move=GetCharacterMovement();
    if(!Move->IsMovingOnGround())return;
    auto* Capsule=GetCapsuleComponent();
    const float Before=Capsule->GetUnscaledCapsuleHalfHeight();
    const auto Camera=Lens->GetRelativeLocation();
    // Growing an already crouched capsule in-place initially penetrates the floor.
    // Check the entire new volume, move the small capsule up first, then expand.
    if(IsCrouched()&&HalfHeight>Before)
    {
        const float Scale=Capsule->GetShapeScale();
        const FVector To=GetActorLocation()+FVector(0,0,(HalfHeight-Before)*Scale);
        const auto Shape=FCollisionShape::MakeCapsule(Capsule->GetScaledCapsuleRadius(),HalfHeight*Scale);
        FCollisionQueryParams Q(SCENE_QUERY_STAT(StanceClearance),false,this);
        if(GetWorld()->OverlapBlockingTestByChannel(To,FQuat::Identity,ECC_Pawn,Shape,Q))return;
        SetActorLocation(To,false,nullptr,ETeleportType::TeleportPhysics);
        Capsule->SetCapsuleHalfHeight(HalfHeight);
    }
    Move->SetCrouchedHalfHeight(HalfHeight);
    Crouch();
    Move->Crouch();
    const float After=GetCapsuleComponent()->GetUnscaledCapsuleHalfHeight();
    if(IsCrouched())Move->SetCrouchedHalfHeight(After);
    Lens->SetRelativeLocation(Camera+FVector(0,0,Before-After));
}
void ACampusWalker::ToggleCrouch()
{
    if(IsCrouched()&&!IsProne())UnCrouch();
    else ChangeStance(68.f);
}
void ACampusWalker::SetProne(bool Pressed)
{
    if(Pressed)ChangeStance(36.f);
    else if(IsProne())UnCrouch();
}
void ACampusWalker::OnStartCrouch(float HalfHeightAdjust,float ScaledHalfHeightAdjust)
{
    Super::OnStartCrouch(HalfHeightAdjust,ScaledHalfHeightAdjust);
    if(Lens&&Gear&&Gear->Active())
        Lens->SetRelativeLocation(Lens->GetRelativeLocation()+FVector(0,0,HalfHeightAdjust));
}
void ACampusWalker::OnEndCrouch(float HalfHeightAdjust,float ScaledHalfHeightAdjust)
{
    Super::OnEndCrouch(HalfHeightAdjust,ScaledHalfHeightAdjust);
    GetCharacterMovement()->SetCrouchedHalfHeight(68.f);
    if(Lens&&Gear&&Gear->Active())
        Lens->SetRelativeLocation(Lens->GetRelativeLocation()-FVector(0,0,HalfHeightAdjust));
}
void ACampusWalker::SetFreeCamera(bool bFree)
{
    Halt();
    UnCrouch();
    if(bFree&&IsCrouched())GetCharacterMovement()->UnCrouch();
    SetActorEnableCollision(!bFree);
    GetCharacterMovement()->SetMovementMode(bFree ? MOVE_Flying : MOVE_Walking);
}
// Trace at floor height first. Never drop the visitor on the roof or a table.
bool ACampusWalker::FindStandingPlace(FVector At, FVector& Out) const
{
    const auto* Caps = GetCapsuleComponent();
    const double Half = Caps->GetScaledCapsuleHalfHeight()+BaseAdjustment()*Caps->GetShapeScale();
    FCollisionQueryParams Q(SCENE_QUERY_STAT(CampusLanding),false,this);
    for(int Ring=0; Ring<=14; ++Ring)
    {
        const int Steps = Ring==0 ? 1 : Ring*5;
        for(int J=0; J<Steps; ++J)
        {
            const double A = 2*UE_DOUBLE_PI*J/Steps;
            FVector P = At + FVector(FMath::Cos(A),FMath::Sin(A),0)*Ring*16.;
            FHitResult Floor;
            if(!GetWorld()->LineTraceSingleByChannel(Floor,P+FVector(0,0,57),P-FVector(0,0,168),ECC_Pawn,Q) ||
               Floor.ImpactNormal.Z<.68 || Floor.bStartPenetrating) continue;
            Out = Floor.ImpactPoint + FVector(0,0,Half+3.0);
            if(!GetWorld()->OverlapBlockingTestByChannel(Out,FQuat::Identity,ECC_Pawn,
                FCollisionShape::MakeCapsule(Caps->GetScaledCapsuleRadius()+.6f,Half),Q)) return true;
        }
    }
    return false;
}
void ACampusWalker::Place(const FVector& At, const FRotator& Look)
{
    Halt();
    UnCrouch();
    if(IsCrouched())GetCharacterMovement()->UnCrouch();
    SetActorLocationAndRotation(At,FRotator(0,Look.Yaw,0),false,nullptr,ETeleportType::TeleportPhysics);
    if(IsCrouched())GetCharacterMovement()->UnCrouch();
    Lens->SetRelativeLocation(FVector(0,0,70));
    if(Controller) Controller->SetControlRotation(Look);
}
void ACampusWalker::FellOutOfWorld(const UDamageType& DmgType)
{
    if(auto* Guide = Cast<ACampusGuide>(Controller)) Guide->Visit(0);
    else Super::FellOutOfWorld(DmgType);
}
float ACampusWalker::TakeDamage(float Amount,const FDamageEvent& Event,AController* InstigatorController,AActor* Source)
{
    if(Gear&&Gear->ProtectsLanding()&&Event.DamageTypeClass&&
        Event.DamageTypeClass->IsChildOf(UCampusFallDamage::StaticClass()))return 0.f;
    if(Gear&&Gear->Absorb(Amount))return 0.f;
    if(Gear)
    {
        const float Received=Super::TakeDamage(Amount,Event,InstigatorController,Source);
        const float Lost=FMath::Clamp(Received,0.f,Gear->Health);
        Gear->Health-=Lost;
        return Lost;
    }
    return Super::TakeDamage(Amount,Event,InstigatorController,Source);
}
