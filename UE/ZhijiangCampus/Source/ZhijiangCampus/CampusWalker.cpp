#include "CampusWalker.h"
#include "CampusGuide.h"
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
    Move->MaxWalkSpeed = Fast ? 603.f : 310.f;
    Move->MaxFlySpeed = Fast ? 2760.f : 890.f;
    Move->MaxAcceleration = Move->IsFlying() ? 4100.f : 1760.f;
    const auto R = GetControlRotation();
    const FRotator Yaw(0,R.Yaw,0);
    AddMovementInput(Move->IsFlying() ? R.Vector() : Yaw.Vector(), Forward);
    AddMovementInput(FRotationMatrix(Yaw).GetUnitAxis(EAxis::Y), Right);
    if(Move->IsFlying()) AddMovementInput(FVector::UpVector, Lift);
}
void ACampusWalker::Halt()
{
    ConsumeMovementInputVector();
    GetCharacterMovement()->StopMovementImmediately();
    StopJumping();
}
void ACampusWalker::SetFreeCamera(bool bFree)
{
    Halt();
    SetActorEnableCollision(!bFree);
    GetCharacterMovement()->SetMovementMode(bFree ? MOVE_Flying : MOVE_Walking);
}
// Trace at floor height first. Never drop the visitor on the roof or a table.
bool ACampusWalker::FindStandingPlace(FVector At, FVector& Out) const
{
    const auto* Caps = GetCapsuleComponent();
    const double Half = Caps->GetScaledCapsuleHalfHeight();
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
    SetActorLocationAndRotation(At,FRotator(0,Look.Yaw,0),false,nullptr,ETeleportType::TeleportPhysics);
    if(Controller) Controller->SetControlRotation(Look);
}
void ACampusWalker::FellOutOfWorld(const UDamageType& DmgType)
{
    if(auto* Guide = Cast<ACampusGuide>(Controller)) Guide->Visit(0);
    else Super::FellOutOfWorld(DmgType);
}

