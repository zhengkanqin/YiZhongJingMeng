#include "CampusWalker.h"
#include "CampusGuide.h"
#include "DreamGear.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Engine/World.h"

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
    Move->MaxWalkSpeed = 310;
    Move->GetNavAgentPropertiesRef().bCanCrouch=true;
    Move->SetCrouchedHalfHeight(68.f);
    Move->bCrouchMaintainsBaseLocation=true;
    Move->MaxFlySpeed = 1040;
    Move->BrakingDecelerationFlying = 2340;
    Move->AirControl = .42f;
    Move->JumpZVelocity = 350;
    Move->GravityScale = 1.24f;
    Move->bOrientRotationToMovement = false;
    Move->bEnablePhysicsInteraction = false;
}
void ACampusWalker::Navigate(float Forward, float Right, float Lift, bool Fast)
{
    auto* Move = GetCharacterMovement();
    const float SpeedScale=Gear&&Gear->Active()?Gear->SpeedFactor():1.f;
    const bool Sprint=Fast&&(!Gear||!Gear->Active()||Gear->CanSprint());
    Move->MaxWalkSpeed = (Sprint ? 603.f : 310.f)*SpeedScale;
    Move->MaxWalkSpeedCrouched=(IsProne()?149.f:310.f)*SpeedScale;
    Move->MaxFlySpeed = Fast ? 2760.f : 890.f;
    const bool Veil=Gear&&Gear->IsPhasing();
    if(Veil)Move->MaxFlySpeed=Fast?546.f:321.f;
    Move->MaxAcceleration = Move->IsFlying() ? 4100.f : 1760.f*SpeedScale;
    const auto R = GetControlRotation();
    const FRotator Yaw(0,R.Yaw,0);
    AddMovementInput(Move->IsFlying()&&!Veil ? R.Vector() : Yaw.Vector(), Forward);
    AddMovementInput(FRotationMatrix(Yaw).GetUnitAxis(EAxis::Y), Right);
    if(Move->IsFlying()&&!Veil) AddMovementInput(FVector::UpVector, Lift);
}
void ACampusWalker::Halt()
{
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
    if(!Move->IsMovingOnGround()||(Gear&&Gear->IsPhasing()))return;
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
