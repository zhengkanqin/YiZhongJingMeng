#include "DreamGear.h"
#include "Camera/CameraComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "Engine/StaticMesh.h"

using namespace DreamGear;
namespace
{
    // Keep the same phase on a fixed time grid in the preview and in flight.
    // One 36 Hz step has less than 1 mm of chord error under normal gravity.
    constexpr float ArcStep=1.f/36.f;
    constexpr float OrbRadius=4.38f;
    constexpr int MaxDashes=84;
    struct FArcContact
    {
        FVector Point=FVector::ZeroVector,Normal=FVector::UpVector;
        double Speed=0;
    };

    FArcContact FlyStep(UWorld* World,const FCollisionQueryParams& Query,FVector& P,FVector& V,float Dt)
    {
        FArcContact Result;
        const FVector Gravity(0,0,World->GetDefaultGravityZ());
        // Consume the remaining fraction after a bounce. This also prevents
        // catching a canister on corners when the player throws against a wall.
        for(int I=0;I<3&&Dt>1.e-6f&&!V.IsNearlyZero(.01);++I)
        {
            FHitResult Hit;
            const FVector Next=P+V*Dt+Gravity*(.5*Dt*Dt);
            if(!World->SweepSingleByChannel(Hit,P,Next,FQuat::Identity,ECC_Visibility,FCollisionShape::MakeSphere(OrbRadius),Query))
            {
                P=Next;V+=Gravity*Dt;break;
            }
            const FVector N=Hit.Normal.GetSafeNormal();
            V+=Gravity*(Hit.Time*Dt);
            Dt*=1.f-Hit.Time;
            P=Hit.Location+N*.14;
            const double Approach=-FVector::DotProduct(V,N);
            if(Approach>Result.Speed)Result={Hit.ImpactPoint,N,Approach};
            V=(V+N*Approach)*.721+N*FMath::Max(0.,Approach)*.393;
            if(Hit.bStartPenetrating||V.SizeSquared()<2700.)V=FVector::ZeroVector;
        }
        return Result;
    }
}

void UDreamGear::LaunchParams(FVector& At,FVector& Velocity,float& Duration) const
{
    const FRotator Look=Carrier->GetControlRotation().GetNormalized();
    const float ChargeAmount=FMath::Clamp(Windup?CastPower:Recovery,0.f,1.f);
    // The preview and the live canister share the same speed curve and cap.
    const float ChargeCurve=FMath::InterpEaseInOut(0.f,1.f,ChargeAmount,1.35f);
    const double Speed=bHighToss?590.+1450.*ChargeCurve:430.+1100.*ChargeCurve;
    // Blend out loft as the camera approaches vertical to keep forward throws
    // forward. The same launch pose is used by the hand animator in DreamView.
    const double Loft=(bHighToss?29.5:4.5)*FMath::Clamp(1.-FMath::Abs(Look.Pitch)/90.,0.,1.);
    Velocity=FRotator(Look.Pitch+Loft,Look.Yaw,0).Vector()*Speed+Carrier->GetVelocity()*.49;
    Duration=Selected==Pulse?(bHighToss?2.16f:1.63f):(bHighToss?1.92f:1.161f);
    const FVector Origin=Eye->GetComponentLocation();
    // Predict the open-hand position, not a new origin on every frame of
    // the wind-up. WorldSocket uses the same view-to-world lens correction.
    FVector Hand=ThrowHand();
    const float Ratio=FMath::Tan(FMath::DegreesToRadians(Eye->FieldOfView*.5f))/
        FMath::Tan(FMath::DegreesToRadians(ViewFov()*.5f));
    Hand.Y*=Ratio;Hand.Z*=Ratio;
    At=Origin+Look.RotateVector(Hand);
    FHitResult Block;
    const FCollisionQueryParams Q(SCENE_QUERY_STAT(DreamRelease),false,Carrier);
    if(GetWorld()->SweepSingleByChannel(Block,Origin,At,FQuat::Identity,ECC_Visibility,FCollisionShape::MakeSphere(OrbRadius),Q))
        At=Block.bStartPenetrating?Origin:Block.Location+Block.Normal*.14;
}

void UDreamGear::Throw()
{
    CastPower=Recovery;
    Recovery=0;
    Windup=Selected;
    Thrown=.7f;
    FireDelay=Item(Selected).Interval;
}

void UDreamGear::CancelThrow()
{
    Windup=0;
    CastPower=Recovery=Thrown=0;
    bHighToss=false;
    if(ArcDashes)ArcDashes->SetVisibility(false);
    if(ArcRing)ArcRing->SetVisibility(false);
    if(ArcBounce)ArcBounce->SetVisibility(false);
}

void UDreamGear::ReleaseThrow()
{
    FVector At,V;float Duration;
    LaunchParams(At,V,Duration);
    Windup=0;
    if(ArcDashes)ArcDashes->SetVisibility(false);
    if(ArcRing)ArcRing->SetVisibility(false);
    if(ArcBounce)ArcBounce->SetVisibility(false);
    Pop(FDreamDebris::Canister,At,V,Duration,Selected,1);
    ++Throws;
    Play(6,.52f);
}

bool UDreamGear::ForecastVisible() const
{
    return ArcDashes&&ArcRing&&ArcDashes->IsVisible()&&ArcRing->IsVisible();
}

void UDreamGear::UpdateForecast()
{
    if(!Throwable(Selected)||!Carrier||!Eye||bWheel||Changing()||IsPhasing()){CancelThrow();return;}
    const FCollisionQueryParams Q(SCENE_QUERY_STAT(DreamPreview),false,Carrier);
    FVector P,V;float Duration;
    LaunchParams(P,V,Duration);
    const FVector EyePos=Eye->GetComponentLocation();
    const double InitialZ=P.Z;
    ArcPeak=0;
    DashPoses.Reset(MaxDashes);
    FArcContact First;
    for(int K=0;K<MaxDashes&&K*ArcStep<Duration&&!V.IsNearlyZero(.01);++K)
    {
        const FVector Previous=P;
        const float Step=FMath::Min((K+1)*ArcStep,Duration)-K*ArcStep;
        const auto Contact=FlyStep(GetWorld(),Q,P,V,Step);
        if(First.Speed<=0&&Contact.Speed>0)First=Contact;
        ArcPeak=FMath::Max(ArcPeak,float(P.Z-InitialZ));
        const FVector Delta=P-Previous;
        const double Length=Delta.Size();
        if(Length<.1)continue;
        // SM_Speck is a tapered two-centimetre sliver along local X. Maintain
        // readable stroke width with distance while retaining real occlusion.
        const FVector Mid=Previous+Delta*.56;
        const double Width=FMath::Clamp(FVector::Dist(Mid,EyePos)*.0021,.127,4.3);
        DashPoses.Emplace(Delta.Rotation().Quaternion(),Mid,FVector(Length*.326,Width*9.,Width*11.2));
    }
    ArcEnd=P;
    // Reuse one instanced draw for the dashes. Collapsed slots stay within the
    // trajectory bounds and don't require creating or destroying mesh components.
    while(DashPoses.Num()<MaxDashes)DashPoses.Emplace(FQuat::Identity,P,FVector(.0001));
    if(!ArcDashes)
    {
        UStaticMesh* Speck=Mesh(TEXT("Speck"));
        if(!Speck)return;
        ArcDashes=NewObject<UInstancedStaticMeshComponent>(Carrier);
        ArcDashes->SetMobility(EComponentMobility::Movable);
        ArcDashes->SetStaticMesh(Speck);
        ArcDashes->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        ArcDashes->SetGenerateOverlapEvents(false);
        ArcDashes->SetCanEverAffectNavigation(false);
        ArcDashes->SetOnlyOwnerSee(true);
        ArcDashes->SetCastShadow(false);
        ArcDashes->SetAffectDynamicIndirectLighting(false);
        ArcDashes->SetAffectDistanceFieldLighting(false);
        ArcDashes->SetReceivesDecals(false);
        ArcDashes->AddInstances(DashPoses,false,true,false);
        ArcDashes->RegisterComponent();
        ArcRing=Prop(Carrier,nullptr,TEXT("Halo"));
        ArcBounce=Prop(Carrier,nullptr,TEXT("ShockRing"));
        if(ArcRing)ArcRing->SetOnlyOwnerSee(true);
        if(ArcBounce)ArcBounce->SetOnlyOwnerSee(true);
        ArcDashes->SetVisibility(false);
    }
    else ArcDashes->BatchUpdateInstancesTransforms(0,DashPoses,true,true,true);

    if(!ArcDashes->IsVisible())
    {
        const FLinearColor Ink=bHighToss?FLinearColor(.28f,.83f,1.93f):FLinearColor(1.f,.81f,.49f);
        Paint(ArcDashes,Ink,.83f);
        Paint(ArcRing,Ink,1.41f);
        Paint(ArcBounce,Ink,1.08f);
        ArcDashes->SetVisibility(true);
    }
    if(ArcRing)
    {
        // The dial follows the true end of the fuse, including airborne bursts.
        const FVector ToEye=EyePos-P;
        const double Size=FMath::Clamp(ToEye.Size()*.017,3.5,32.);
        ArcRing->SetWorldTransform(FTransform(ToEye.Rotation(),P,FVector(Size)));
        ArcRing->SetVisibility(true);
    }
    if(ArcBounce)
    {
        const bool Distinct=First.Speed>0&&FVector::DistSquared(First.Point,P)>FMath::Square(31.);
        ArcBounce->SetVisibility(Distinct);
        if(Distinct)
        {
            const double R=FMath::Clamp(FVector::Dist(EyePos,First.Point)*.028,6.,34.);
            ArcBounce->SetWorldTransform(FTransform(FRotationMatrix::MakeFromZ(First.Normal).ToQuat(),
                First.Point+First.Normal*1.3,FVector(R)));
        }
    }
}

void UDreamGear::AdvanceCanister(FDreamDebris& Fx,float Dt)
{
    if(Fx.Speed.IsNearlyZero(.01))return;
    const FCollisionQueryParams Q(SCENE_QUERY_STAT(DreamFlight),false,Carrier);
    const float Age=FMath::Min(Fx.Age,Fx.Duration);
    for(;;)
    {
        const float T=Fx.FlightStep*ArcStep;
        const float Next=FMath::Min((Fx.FlightStep+1)*ArcStep,Fx.Duration);
        if(T>=Age||Next>Age||Fx.Speed.IsNearlyZero(.01))break;
        const auto Contact=FlyStep(GetWorld(),Q,Fx.Origin,Fx.Speed,Next-T);
        if(Contact.Speed>102.)Play(5,.66f);
        ++Fx.FlightStep;
    }
    // Extrapolate only the visible pose at high refresh rates. The next frame
    // continues from the previous whole step, independent of the render delta.
    FVector Display=Fx.Origin,V=Fx.Speed;
    const float Tail=Age-Fx.FlightStep*ArcStep;
    if(Tail>0)FlyStep(GetWorld(),Q,Display,V,Tail);
    if(auto* Part=Fx.Mesh.Get())
    {
        Part->SetWorldLocation(Display);
        Part->AddLocalRotation(FRotator(257*Dt,409*Dt,138*Dt));
    }
}
