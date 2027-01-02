#include "DreamGear.h"
#include "DreamBook.h"
#include "Camera/CameraComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/PointLightComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Engine/World.h"
#include "Engine/GameViewportClient.h"

using namespace DreamGear;
namespace
{
    float Blend(float X,float A,float B){return FMath::SmoothStep(0.f,1.f,(X-A)/(B-A));}
    float Ramp(float X,float A,float B,float C,float D){return Blend(X,A,B)*(1.f-Blend(X,C,D));}
    float Arc(float X){return FMath::Sin(FMath::Clamp(X,0.f,1.f)*PI);}
    float Damp(float Dt,float Rate){return 1.f-FMath::Exp(-Dt*Rate);}
    void SetStrength(UMaterialInstanceDynamic* M,float Strength)
    {
        if(M)M->SetScalarParameterValue(TEXT("Strength"),Strength);
    }
    FTransform TurnAt(FVector Pivot,FRotator Rotation,FVector Offset=FVector::ZeroVector)
    {
        const FQuat Q=Rotation.Quaternion();
        return FTransform(Q,Pivot+Offset-Q.RotateVector(Pivot));
    }
    FTransform RookHinge(float Phase)
    {
        return TurnAt(FVector(7,0,-1.07),FRotator(-43.*Ramp(Phase,.085f,.231f,.786f,.897f),0,0));
    }
    FVector ShellSeat(int Index){return FVector(4.71,Index?1.355:-1.355,.48);}
}

float UDreamGear::SightStrength() const
{
    if(!HasNightSight())return 0;
    const float Left=Remaining[NightSight];
    const float Charm=Blend(RuneDuration(NightSight)-Left,0,.28f)*Blend(Left,0,.45f);
    const float Blade=Selected!=Sword?0.f:NextSlot!=INDEX_NONE?Blend(Lowering,0,.138f):1.f-Blend(DrawLeft,0,.345f);
    const float Need=FMath::Max(Darkness,.63f*RoomShade)*(1.f-.66f*RoomGlow);
    return Need*FMath::Max(Charm,Blade);
}
void UDreamGear::ApplyNightSight(FPostProcessSettings& View) const
{
    const float Strength=SightStrength();
    if(Strength<=0)return;
    // Lift dim surfaces most, easing to normal contrast near lamps. Exposure,
    // highlights and the adaptation history are shared with the unassisted view.
    View.bOverride_ColorCorrectionShadowsMax=true;
    View.ColorCorrectionShadowsMax=.28f;
    View.bOverride_ColorGammaShadows=true;
    View.ColorGammaShadows=FVector4(1,1,1,1+.55f*Strength);
    View.bOverride_ColorGammaMidtones=true;
    View.ColorGammaMidtones=FVector4(1,1,1,1+.16f*Strength);
    View.bOverride_ColorSaturationShadows=true;
    View.ColorSaturationShadows=FVector4(1,1,1,1-.36f*Strength);
    View.bOverride_ColorGainShadows=true;
    View.ColorGainShadows=FVector4(1-.09f*Strength,1+.09f*Strength,1-.035f*Strength,1);
}

float UDreamGear::ReloadProgress() const
{
    if(ReloadLeft<=0||!Gun(Selected))return 0;
    return FMath::Clamp(1.f-ReloadLeft/(Item(Selected).Reload+(bDry?.32f:0.f)),0.f,1.f);
}
FVector UDreamGear::MagHold() const
{
    return Rifle(Selected)?FVector(13.884,0,-13.53):FVector(-1.91,0,-12.04);
}
FQuat UDreamGear::OpticalAxis() const
{
    return Carrier->GetControlRotation().Quaternion()*KickOffset.Quaternion();
}
FVector UDreamGear::MuzzlePosition(bool JustFired) const
{
    switch(Selected)
    {
        case Kite:return FVector(15.2,0,.515);
        case Rook:return FVector(25.24,Ammo[Rook]+int(JustFired)>=2?-1.355:1.355,.48);
        case Reed:return FVector(45.23,0,.24);
        case Dusk:return FVector(64.39,0,.24);
        default:return FVector::ZeroVector;
    }
}
float UDreamGear::SightHeight() const
{
    return Selected==Dusk?7.781f:Selected==Reed?6.46f:Selected==Rook?2.51f:2.189f;
}
FVector UDreamGear::WorldSocket(const FVector& Local) const
{
    // First person rendering uses an independent lens. Unproject through the
    // world lens before handing a particle to world-space motion and collision.
    FVector S=KickOffset.Quaternion().UnrotateVector(Mount->GetRelativeTransform().TransformPosition(Local));
    const float Ratio=FMath::Tan(FMath::DegreesToRadians(Eye->FieldOfView*.5f))/
        FMath::Tan(FMath::DegreesToRadians(ViewFov()*.5f));
    S.Y*=Ratio;S.Z*=Ratio;
    return Eye->GetComponentLocation()+OpticalAxis().RotateVector(S);
}
float UDreamGear::ViewFov() const
{
    // Match the model's vertical framing on wide displays without altering world FOV.
    FVector2D Size(1440,900);
    if(auto* Viewport=GetWorld()->GetGameViewport())Viewport->GetViewportSize(Size);
    const double Aspect=Size.Y>1?Size.X/Size.Y:1.6;
    const double Extra=FMath::Clamp(Aspect/1.77778,1.,1.54);
    const float FoV=FMath::Lerp(73.f,Selected==Dusk?34.f:Selected==Reed?57.f:60.f,Aim);
    return float(FMath::RadiansToDegrees(2.*FMath::Atan(Extra*FMath::Tan(FMath::DegreesToRadians(FoV*.5f)))));
}
namespace
{
    // A target within the barrel length can still be hit. Retrace past it
    // for clearance so it cannot mask a wall between the eye and the muzzle.
    bool SweepBarrel(UWorld* World,ACharacter* Owner,FHitResult& Hit,const FVector& From,const FVector& To,float Radius)
    {
        FCollisionQueryParams Q(SCENE_QUERY_STAT(DreamBarrel),false,Owner);
        while(World->SweepSingleByChannel(Hit,From,To,FQuat::Identity,ECC_Visibility,FCollisionShape::MakeSphere(Radius),Q))
        {
            if(!Cast<ADreamBook>(Hit.GetActor()))return true;
            Q.AddIgnoredActor(Hit.GetActor());
        }
        return false;
    }
}
void UDreamGear::UpdateClearance(float Dt)
{
    float Near=0;
    if(Gun(Selected)&&!IsPhasing())
    {
        const FVector Origin=Eye->GetComponentLocation();
        const float Range=Rifle(Selected)?73.f:54.f;
        FHitResult Hit;
        if(SweepBarrel(GetWorld(),Carrier,Hit,Origin,Origin+OpticalAxis().GetForwardVector()*Range,4.2f))
        {
            Near=1.f-Blend(Hit.Distance,29.f,Range);
        }
    }
    bBlocked=Near>.88f;
    Wall=FMath::Lerp(Wall,Near,Damp(Dt,Near>Wall?24.f:12.f));
}
void UDreamGear::DecayKick(float Dt)
{
    // Closed form of a damped impulse: same recoil pulse at 30, 60 and 120 Hz.
    const float Fast=FMath::Exp(-22.f*Dt),Slow=FMath::Exp(-8.7f*Dt);
    Pitch=Pitch*Slow+float(Impulse.X)*(Slow-Fast)/13.3f;
    Yaw=Yaw*Slow+float(Impulse.Y)*(Slow-Fast)/13.3f;
    Impulse*=Fast;
    Punch*=FMath::Exp(-16.21f*Dt);
    SideKick*=FMath::Exp(-13.25f*Dt);
    TriggerBend=FMath::Max(0.f,TriggerBend-Dt*4.55f);
}
void UDreamGear::MoveCamera(float Dt,FVector2D Look,float Right,bool Sprint,bool Crouched)
{
    if(!Carrier||!Eye||!bActive)return;
    Dt=FMath::Min(Dt,.1f);
    const auto* Move=Carrier->GetCharacterMovement();
    const FVector Velocity=Carrier->GetVelocity();
    const bool Land=Move->IsMovingOnGround();
    const float Pace=FMath::Min(2.45f,float(Velocity.Size2D()/315.));
    if(Land&&LastUp<-216.f)Landing=ProtectsLanding()?.4f:FMath::Min(4.22f,-LastUp*.0051f);
    if(Land)bVaultFlight=false;
    LastUp=float(Velocity.Z);
    Landing=FMath::Lerp(Landing,0.f,Damp(Dt,9.75f));
    Stance=FMath::Lerp(Stance,Crouched?1.f:0.f,Damp(Dt,12.8f));
    Bob=FMath::Lerp(Bob,Land?FMath::Min(1.42f,Pace):0.f,Damp(Dt,10.7f));
    Stride=FMath::Fmod(Stride+Dt*(5.82f+Pace*2.54f)*FMath::Min(1.f,Pace*2.17f),2*PI);
    const bool Running=Sprint&&!Crouched&&CanSprint()&&Pace>1.16f;
    Run=FMath::Lerp(Run,Running?1.f:0.f,Damp(Dt,Running?6.84f:14.4f));
    Sideways=FMath::Lerp(Sideways,Right,Damp(Dt,9.5f));
    const float C=FMath::Cos(Stride),B=FMath::Sin(Stride*2.f);
    const float Factor=1.f-.91f*Aim;
    const FVector2D Rate=(Look/FMath::Max(.32f,Dt*60.f)).GetClampedToMaxSize(5.);
    Drift=FMath::Lerp(Drift,Rate,Damp(Dt,10.64f));
    const float Breath=FMath::Sin(Clock*2.23f)*.084f;
    // The capsule changes height atomically while the camera eases from standing to
    // crouching. Subtract the same base displacement here and in the stance callbacks.
    const auto* Capsule=Carrier->GetCapsuleComponent();
    const double BaseOffset=RestHeight-Capsule->GetUnscaledCapsuleHalfHeight();
    const float TargetDrop=Crouched?(BaseOffset>34.?103.f:42.f):0.f;
    EyeDrop=FMath::FInterpConstantTo(EyeDrop,FMath::Lerp(EyeDrop,TargetDrop,Damp(Dt,13.f)),Dt,465.f);
    FVector Pivot(0,.452*C*Bob*Factor,70.+BaseOffset+Breath+B*Bob*.544*Factor-Landing-EyeDrop);
    const bool CanLean=Gun(Selected)&&!Changing()&&!bWheel&&!IsPhasing();
    const float Side=CanLean?float(RightWait<0)-float(LeftWait<0):0.f;
    LeanAmount=FMath::Lerp(LeanAmount,Side,Damp(Dt,Side==0?19.f:15.f));
    if(FMath::Abs(LeanAmount)<.001f)LeanAmount=0;
    if(LeanAmount!=0)
    {
        // Mouse look updates after the controller's normal FaceRotation pass.
        // Align the capsule yaw before sweeping this frame's lateral movement.
        Carrier->FaceRotation(Carrier->GetControlRotation(),Dt);
        // Sweep from the centre every frame. Stepping or turning into a wall
        // must shorten an existing lean immediately, even on the return stroke.
        constexpr float Reach=42.f;
        const FVector Offset(0,Reach*LeanAmount,-7.*LeanAmount*LeanAmount);
        const FTransform& Body=Carrier->GetActorTransform();
        FHitResult SideHit;
        if(GetWorld()->SweepSingleByChannel(SideHit,Body.TransformPosition(Pivot),Body.TransformPosition(Pivot+Offset),
            FQuat::Identity,ECC_Visibility,FCollisionShape::MakeSphere(9.f),
            FCollisionQueryParams(SCENE_QUERY_STAT(DreamLean),false,Carrier)))
        {
            const float Safe=FMath::Max(0.f,SideHit.Time-.015f);
            LeanAmount*=Safe;
            Pivot+=Offset*Safe;
        }
        else Pivot+=Offset;
    }
    Eye->SetRelativeLocation(Pivot);
    Eye->ClearAdditiveOffset();
    KickOffset=FRotator((B*.084*Bob+Breath)*Factor+Pitch,C*.054*Bob*Factor+Yaw,
        (-.33*Sideways-.226*C*Bob-.016*Drift.X)*Factor+SideKick*.151);
    if(LeanAmount!=0)
        KickOffset=(FRotator(0,0,14.*LeanAmount).Quaternion()*KickOffset.Quaternion()).Rotator();
    Eye->AddAdditiveOffset(FTransform(KickOffset),0);
    UpdateClearance(Dt);
    Position(Dt);
    if(Gun(Selected)&&!IsPhasing()&&!Changing()&&!ReloadLeft&&!Inspect&&Ready())
    {
        // The lower, off-centre barrel may still be behind the corner even
        // when the sight is clear. The first-person mesh is visually scaled.
        FHitResult Cover;
        bBlocked|=SweepBarrel(GetWorld(),Carrier,Cover,Eye->GetComponentLocation(),WorldSocket(MuzzlePosition()),2.f);
        if(!bDoNotFire&&(bGunPressed||bGunHeld||QueuedPress>0))
        {
            const int Before=RoundsFired;
            Trigger(bGunPressed,bGunHeld);
            if(RoundsFired!=Before)Position(0.f);
        }
    }
    bGunPressed=bGunHeld=false;
}

void UDreamGear::Arm(bool Right,const FVector& Wrist,const FTransform& Pose,float Twist)
{
    auto* Sleeve=Parts[Right?SleeveRight:SleeveLeft].Get();
    if(!Sleeve)return;
    const FVector Joint=Pose.TransformPosition(Wrist);
    const FTransform& MountPose=Mount->GetRelativeTransform();
    const float Sign=Right?1.f:-1.f;
    // Elbows trail the eyes. Clamping the reach keeps the shoulder end outside the frustum.
    const FVector Elbow(2.3,Sign*(23.4+2.24*Run),-23.8-2.6*Run+Aim*2.);
    const FVector Axis=Joint-MountPose.InverseTransformPosition(Elbow);
    const FVector Up=FMath::Lerp(MountPose.InverseTransformVectorNoScale(FVector::UpVector),Pose.GetUnitAxis(EAxis::Z),.47);
    const FQuat Q=FRotationMatrix::MakeFromXZ(Axis,Up).ToQuat()*FRotator(0,0,Twist).Quaternion();
    const double Length=FMath::Clamp(Axis.Size()/39.,.924,1.86);
    Sleeve->SetRelativeTransform(FTransform(Q,Joint,FVector(Length,1,1)));
}
void UDreamGear::PoseReload(float P,bool Long)
{
    if(!Parts[Support]||!Parts[Magazine]||!Parts[LoadingGrip])return;
    const FVector Hold=MagHold();
    const FTransform& Pose=Mount->GetRelativeTransform();
    auto ViewToGun=[&](FVector Delta){return Pose.InverseTransformVectorNoScale(Delta);};
    // Withdrawal follows the magazine well, then travels clear of it before the hand turns.
    const bool GripMag=P>=.142f && P<.876f;
    const float Out=Ramp(P,.238f,.348f,.617f,.735f);
    const float Below=Ramp(P,.369f,.459f,.492f,.588f);
    const float Incoming=Blend(P,.452f,.498f);
    const FVector Well=Long?FVector(2.48,0,-11.69):FVector(-2.456,0,-11.66);
    const FVector Away=ViewToGun(FVector(-3.44,-4.14-3.*Incoming,-29.32));
    const float Free=Ramp(P,.329f,.37f,.594f,.639f);
    const FRotator Roll((-13.+31.*Incoming)*Below+Free*4.,(-12.+25.*Incoming)*Below+Free*6.,
        (-25.+48.*Incoming)*Below-Free*(Long?14.:8.));
    const FTransform MagPose=TurnAt(Hold,Roll,Well*Out+Away*Below);
    Parts[Magazine]->SetRelativeTransform(MagPose);
    if(Parts[Feed])
    {
        Parts[Feed]->SetVisibility(Ammo[Selected]>0||P>=.485f);
        Parts[Feed]->SetRelativeTransform(MagPose);
    }
    // Swap between the supporting and carrying grips below the frame. Sleeve and glove
    // share a moving contact, including the short seating impulse.
    Parts[Support]->SetVisibility(!GripMag);
    Parts[LoadingGrip]->SetVisibility(GripMag);
    if(GripMag)
    {
        const float Reach=1.f-Ramp(P,.141f,.227f,.773f,.877f);
        const FVector Palm=MagPose.TransformPosition(Hold)+ViewToGun(FVector(-1.26,-6.61,-29.9)*Reach);
        const FTransform Load(MagPose.GetRotation()*FRotator(12*Reach,5*Reach,-21*Reach).Quaternion(),Palm);
        Parts[LoadingGrip]->SetRelativeTransform(Load);
        Arm(false,FVector(-5.226,-6.103,-6.137),Load,-9.4f);
    }
    else
    {
        const float Release=Ramp(P,.013f,.14f,.878f,.995f);
        const FVector Off=ViewToGun(FVector(Long?-11.2:-1.62,-8.61,-33.1)*Release);
        const FVector Wrist=Long?FVector(17.624,-6.722,-8.013):FVector(-7.506,-7.157,-10.723);
        const FTransform Left=TurnAt(Wrist,FRotator(-21*Release,-11*Release,12*Release),Off);
        Parts[Support]->SetRelativeTransform(Left);
        Arm(false,Wrist,Left,-12.84f);
    }
}
void UDreamGear::EjectShells()
{
    // Spent hulls stay in their chambers until the gun is opened. Interrupting
    // the reload after they leave cannot eject them twice.
    const FTransform Hinge=RookHinge(.237f);
    for(int I=0;I<2;++I)
    {
        if(!(SpentShells&(1<<I)))continue;
        const FVector From=WorldSocket(Hinge.TransformPosition(ShellSeat(I)-FVector(1.48,0,0)));
        const FVector Velocity=OpticalAxis().RotateVector(FVector(-62.,I?79.:-79.,143.+I*14.));
        Pop(FDreamDebris::Casing,From,Carrier->GetVelocity()*.39+Velocity,2.35f,Rook);
    }
    SpentShells=0;
}
void UDreamGear::PoseRook(float P)
{
    if(!Parts[Support]||!Parts[LoadingGrip]||!Parts[Magazine]||!Parts[Feed]||!Parts[Mechanism])return;
    const FTransform Hinge=RookHinge(P);
    Parts[Mechanism]->SetRelativeTransform(Hinge);
    const FTransform& Pose=Mount->GetRelativeTransform();
    const bool Load=P>=.25f&&P<.848f;
    const float Bring=Blend(P,.32f,.583f);
    const float Seat=Blend(P,.59f,.733f);
    const float Withdraw=Blend(P,.737f,.848f);
    const FVector Lift=Pose.InverseTransformVectorNoScale(FVector(-7,-19,-28)*(1.-Bring));
    const FVector Approach=Hinge.TransformVectorNoScale(FVector(-6.45*(1.-Seat),0,0))+Lift;
    for(int I=0;I<2;++I)
    {
        auto* Round=Parts[I?Feed:Magazine].Get();
        const bool Replace=I==0||bDry;
        const bool Insert=Replace&&P>=.32f&&P<.733f;
        const bool Live=Ammo[Rook]>=2-I;
        const bool Used=(SpentShells&(1<<I))!=0;
        FVector Location=Hinge.TransformPosition(ShellSeat(I));
        if(Insert)Location+=Approach;
        else if(Used&&!Live)Location+=Hinge.TransformVectorNoScale(FVector(-1.48*Blend(P,.195f,.237f),0,0));
        Round->SetVisibility(Live||Used||Insert);
        Round->SetRelativeLocationAndRotation(Location,Hinge.GetRotation());
    }
    Parts[Support]->SetVisibility(!Load);
    Parts[LoadingGrip]->SetVisibility(Load);
    if(Load)
    {
        const FVector Pull=Pose.InverseTransformVectorNoScale(FVector(-4,-17,-26)*Withdraw);
        const FVector Hold=Hinge.TransformPosition(FVector(1.24,bDry?0:-1.355,.48))+Approach+Pull;
        const FTransform Hand(Hinge.GetRotation()*FRotator(-90,0,-12).Quaternion(),Hold);
        Parts[LoadingGrip]->SetRelativeTransform(Hand);
        Arm(false,FVector(-5.226,-6.103,-6.137),Hand,-14.f);
    }
    else
    {
        const float Drop=Ramp(P,.036f,.245f,.848f,.989f);
        const FVector Wrist(-7.506,-7.157,-10.723);
        const FVector Away=Pose.InverseTransformVectorNoScale(FVector(-5,-16,-26)*Drop);
        const FTransform Hand=TurnAt(Wrist,FRotator(-12*Drop,-10*Drop,16*Drop),Away);
        Parts[Support]->SetRelativeTransform(Hand);
        Arm(false,Wrist,Hand,-12.f);
    }
}
void UDreamGear::PoseSlide(float Phase)
{
    if(!Parts[Mechanism]||!Parts[IndexFinger])return;
    const bool Long=Rifle(Selected);
    const float Shot=1.f-FMath::Clamp(ClockShot/.128f,0.f,1.f);
    const float Travel=Ramp(Shot,0,.19f,.262f,.941f);
    // Dry reload retains the open action until the catch release, even with a seated mag.
    EmptySlide=DryReload()?1.f-Blend(Phase,.83f,.887f):Ammo[Selected]<=0?1.f:0.f;
    const float Pull=FMath::Max(Travel,EmptySlide);
    if(Selected!=Rook)Parts[Mechanism]->SetRelativeLocation(FVector(-Pull*(Long?3.64:2.996),0,0));
    const float Flex=Blend(TriggerBend,.03f,.795f);
    if(Parts[TriggerLever])
        Parts[TriggerLever]->SetRelativeTransform(TurnAt(FVector(3.637,0,Long?-3.256:-2.066),
            FRotator(-16.6*Flex,0,0)));
    if(Parts[Thumb])
    {
        const float Press=Ramp(Phase,.153f,.224f,.255f,.317f);
        const float Catch=DryReload()?Ramp(Phase,.734f,.812f,.844f,.921f):0.f;
        const float Brace=Ramp(Phase,.065f,.157f,.906f,.978f);
        const FRotator Tilt(3.2*Brace-6.7*Press+10.3*Catch,1.6*Press-4.1*Brace+5.*Catch,-3.1*Brace);
        Parts[Thumb]->SetRelativeTransform(TurnAt(FVector(-5.94,1.44,Long?-7.48:-6.37),Tilt));
    }
    const FVector Knuckle(-.549,3.213,Long?-5.466:-4.356);
    Parts[IndexFinger]->SetRelativeTransform(TurnAt(Knuckle,FRotator(-3.4*Flex,-5.6*Flex,0),FVector(-.11*Flex,0,0)));
}
void UDreamGear::PoseHands(float Phase,bool Long)
{
    if(Gun(Selected))
    {
        Arm(true,FVector(-7.45,4.28,Long?-9.91:-8.8),FTransform::Identity,13.8f);
        if(Selected==Rook)PoseRook(Phase);
        else PoseReload(Phase,Long);
        PoseSlide(Phase);
    }
    else if(Throwable(Selected))
    {
        const bool Released=Thrown>.0f&&Windup==0;
        Parts[Grip]->SetVisibility(!Released);
        if(Parts[ReleaseGrip])Parts[ReleaseGrip]->SetVisibility(Released);
        Parts[Piece]->SetVisibility(!Released);
        Arm(true,FVector(-6.573,4.45,-4.895),FTransform::Identity,bHighToss?21.f:13.f);
    }
    else if(Selected==Noodles||Selected==Chips)
    {
        const bool Cup=Selected==Noodles;
        // Grip below the printed name. The cup narrows towards its base.
        const double Radius=Cup?.953:1.;
        const FTransform Hold(FQuat::Identity,FVector(0,0,Cup?-1.83:-.74),FVector(Radius,Radius,1.));
        if(Parts[Support])Parts[Support]->SetRelativeTransform(Hold);
        Arm(false,FVector(-5.55,-7.35,-6.33),Hold,-13.f);
        const float T=EatProgress();
        const float Reach=Ramp(T,0,.234f,.845f,1.f);
        const float Dip=Ramp(T,.138f,.264f,.273f,.37f);
        const float Take=Ramp(T,.286f,.641f,.723f,.907f);
        const float Raise=Ramp(T,.281f,.408f,.483f,.638f);
        const float After=Blend(T,.68f,.948f);
        const FTransform& MountPose=Mount->GetRelativeTransform();
        // Both the chopstick tips and the thumb/index pinch are modelled at
        // the local origin. The morsel stays in that joint all the way up.
        FVector Tip=FVector(-.63,.92,Cup?5.68:8.16)+FVector(.79,-.76,-1.24)*Dip;
        Tip+=FVector(-1.16,1.42,Cup?3.1:2.85)*Raise;
        // Clear the torn edge on the way into the bag and on the way back.
        if(!Cup)Tip+=FVector(-1.4,37.,-28.)*(1.-Reach)+FVector(-2.,4.,13.)*Arc(Reach);
        const FVector Lip(21.-1.9*After,1.79,-6.74-2.33*Blend(T,.596f,.699f));
        Tip=FMath::Lerp(Tip,MountPose.InverseTransformPosition(Lip),double(Take));
        const FRotator Angle(2.8*Dip,6.1-11.*Raise,Cup?4.-9.*Dip:-7.-18.*Dip);
        const FQuat ToMouth=MountPose.InverseTransformRotation(FRotator(-3.,-15.,Cup?6.:-15.).Quaternion());
        const FTransform Hand(FQuat::Slerp(Angle.Quaternion(),ToMouth,Take),Tip);
        const bool Present=Cup||Reach>.001f;
        Parts[Grip]->SetVisibility(Present);
        Parts[SleeveRight]->SetVisibility(Present);
        Parts[Grip]->SetRelativeTransform(Hand);
        Arm(true,Cup?FVector(-7.67,17.34,-1.82):FVector(-5.61,13.14,-2.91),Hand,11.f);
        if(Parts[Feed])
        {
            const bool Picked=T>.258f&&T<.701f;
            Parts[Feed]->SetVisibility(Picked);
            if(Picked)
            {
                FTransform Bite=Hand;
                if(Cup)Bite.SetScale3D(FVector(1.,1.,1.-.86*Blend(T,.526f,.694f)));
                Parts[Feed]->SetRelativeTransform(Bite);
            }
        }
    }
    else if(Food(Selected))
    {
        const FTransform Hold(FVector(0,0,-1.26));
        Parts[Grip]->SetRelativeTransform(Hold);
        Arm(true,FVector(-6.43,4.95,-5.31),Hold,14.f);
    }
    else if(Melee(Selected)||Selected==Torch)
    {
        // A cached grip can have been hidden on a previous draw. Keep cloak
        // visibility separate and place the cuff at the mesh's palm anchor.
        if(!Parts[Grip]->IsVisible())Parts[Grip]->SetVisibility(true);
        if(!Parts[SleeveRight]->IsVisible())Parts[SleeveRight]->SetVisibility(true);
        if(Parts[Grip]->bHiddenInGame!=IsInvisible()||Parts[SleeveRight]->bHiddenInGame!=IsInvisible())
            RefreshViewVisibility();
        const FVector Wrist=FVector(-6.78,3.85,-5.98);
        Arm(true,Wrist,FTransform::Identity,Selected==Broom?14.4f:Selected==Sword?12.8f:11.6f);
    }
    else
    {
        Arm(true,FVector(-5.117,4.665,-4.694),FTransform::Identity,15.f);
    }
}
void UDreamGear::PoseEffects(float Dt)
{
    const float Time=1.f-FMath::Clamp(ClockShot/.128f,0.f,1.f);
    const bool Light=Gun(Selected)&&Time<.463f;
    if(Parts[Flame])
    {
        Parts[Flame]->SetVisibility(Light);
        if(Light)
        {
            const float Size=(Selected==Dusk?.72f:Selected==Rook?1.37f:Selected==Reed?1.22f:.942f)*(1.f-Time*1.43f);
            Parts[Flame]->SetRelativeLocationAndRotation(MuzzlePosition(true),FRotator(0,0,(RoundsFired%31)*137.51f+Time*279));
            Parts[Flame]->SetRelativeScale3D(FVector(15.8,10.73,10.73)*Size);
            SetStrength(SparkTint,Size*.806f);
            SetStrength(TrailTint,Size*.537f);
        }
    }
    Flash->SetVisibility(Light);
    if(Light)
    {
        Flash->SetRelativeLocation(MuzzlePosition(true));
        Flash->SetIntensity((.463f-Time)*526.f);
    }
    SetStrength(DotTint,Blend(Aim,.47f,.955f)*.96f);
    const bool Paper=Rune(Selected);
    CharmLight->SetVisibility(Paper);
    if(Paper)
    {
        const float Action=Arc(CastTime/.55f);
        CharmLight->SetRelativeLocation(FVector(-4,0,7));
        CharmLight->SetLightColor(Accent);
        CharmLight->SetIntensity(1.25f+6.f*Action);
        if(Parts[SealHalo])
        {
            Parts[SealHalo]->SetVisibility(CastTime>0);
            Parts[SealHalo]->SetRelativeLocationAndRotation(FVector(.41,0,6),FRotator(0,0,84.*CastTime));
            Parts[SealHalo]->SetRelativeScale3D(FVector(4.5+13.*(1.-CastTime/.55)));
            SetStrength(HaloTint,Action*.84f);
        }
    }
}
void UDreamGear::Position(float Dt)
{
    if(!Selected||!Mount||!bActive||!Ready()||!Parts[Grip])return;
    const bool Long=Rifle(Selected),Weapon=Gun(Selected),Paper=Rune(Selected);
    const float Lift=FMath::Max(Blend(DrawLeft,0,.345f),NextSlot==INDEX_NONE?0.f:1.f-Blend(Lowering,0,.138f));
    const float C=FMath::Cos(Stride),B=FMath::Sin(Stride*2.f),P=ReloadProgress();
    const float Tilt=Ramp(P,0,.207f,.799f,1.f);
    const float Look=1.f-Inspect/1.82f;
    const float Show=Ramp(Look,0,.24f,.7f,1.f);
    const float Turn=Show*Blend(Look,.304f,.67f);
    const float Cast=Arc(CastTime/.55f);
    const float Release=.7f-Thrown;
    const float Toss=Thrown>0?Ramp(Release,0,.126f,.161f,.655f):0;
    const float Wind=Blend(Thrown>0?CastPower:Recovery,0,.584f);
    const float Return=Thrown>0?Blend(Release,.282f,.657f):0;
    const float Lean=FMath::Max(Run*(Melee(Selected)?.14f:.845f),Wall)*(1.f-Aim)*(1.f-Tilt)*(1.f-Show);
    const float ActionKick=Punch*(1.f-.76f*Aim);
    FVector Home=Long?FVector(32.42,11.51,-12.14):Paper?FVector(35.72,13.49,-10.31):
                       Weapon?FVector(43.97,11.94,-10.06):FVector(35.67,12.87,-8.72);
    FRotator Orient(Weapon?(Long?4.61:4.12):Paper?3.1:5.25,Weapon?(Long?-8.11:-8.87):-17.22,Paper?6.:Long?-3.41:-4.4);
    if(Selected==Rook)
    {
        Home=FVector(36.9,12.7,-10.65);
        Orient=FRotator(4.2,-11.9,-6.8);
    }
    if(Melee(Selected))PoseMelee(Home,Orient);
    if(Selected==Torch)
    {
        Home=FVector(34.8,13.6,-11.1);
        Orient=FRotator(2.8,-6.9,-7.8);
    }
    if(Food(Selected))
    {
        if(Selected==Noodles||Selected==Chips)
        {
            const bool Cup=Selected==Noodles;
            Home=Cup?FVector(39.2,-6.53,-8.26):FVector(42.2,-8.8,-9.24);
            Orient=Cup?FRotator(9.5,-12.2,4.8):FRotator(7.4,-9.42,-4.1);
        }
        else
        {
            Home=FVector(34.6,11.84,-7.11);
            Orient=FRotator(7.5,13.2,-3.9);
        }
    }
    const FVector ToAim(Selected==Dusk?20.6:Long?24.7:Selected==Rook?35.64:40.44,0,-SightHeight());
    Home=FMath::Lerp(Home,ToAim,double(Aim));
    Orient*=1.f-Aim;
    const float Scale=(1.f-Aim)*(1.f-Tilt*.78f);
    Home+=FVector(-FMath::Abs(B)*.38*Bob,.72*C*Bob+.186*FMath::Sin(Clock*1.41f)-Drift.X*.219-.61*Sideways,
        .484*B*Bob+.152*FMath::Sin(Clock*2.229f)-Drift.Y*.151-.0021*FMath::Clamp(LastUp,-470.f,440.f))*Scale;
    Home+=FVector(-2.4*Lean-ActionKick*1.876+5.61*Cast,-5.2*Lean+SideKick*.44-5.12*Cast,
        -4.72*Lean+.96*ActionKick+3.98*Cast+.49*Landing);
    Orient+=FRotator(ActionKick*4.824-21.18*Lean-12*Cast,-24.*Lean+SideKick*1.27,-16*Lean-10*Cast);
    Orient.Roll+=(1.38*C*Bob+1.7*Sideways+Drift.X*.51)*Scale;
    if(Throwable(Selected))
    {
        // Underarm roll and overarm lob have different wind-ups. Both hands
        // and their shared wrist move rigidly to the projected release pose.
        Home+=(bHighToss?FVector(-3.,3.4,8.5):FVector(-3.9,2.2,-2.4))*Wind;
        Orient+=(bHighToss?FRotator(24.,18.,25.):FRotator(-19.,6.,-28.))*Wind;
        Home=FMath::Lerp(Home,ThrowHand(),double(Toss));
        Orient=FMath::Lerp(Orient,bHighToss?FRotator(-23.,-23.,19.):FRotator(16.,-27.,-17.),double(Toss));
        Home+=FVector(-2.,-3.,-34.)*Return;
        Orient+=FRotator(-23.,-11.,-8.)*Return;
    }
    if(Food(Selected)&&EatProgress()>0)
    {
        const float T=EatProgress();
        if(Selected==Noodles||Selected==Chips)
        {
            const float Offer=Ramp(T,0,.229f,.356f,.637f);
            const float Away=Ramp(T,.376f,.659f,.774f,1.f);
            Home+=FVector(-1.86,2.44,1.13)*Offer+FVector(1.,-4.56,-2.29)*Away;
            Orient+=FRotator(4.,-5.3,-4.9)*Offer+FRotator(-4.,-3.,6.)*Away;
        }
        else
        {
            // Seat the opening first. During the sip the can turns about
            // the opening, keeping it below the eye and clear of the near plane.
            const float Bring=Ramp(T,.017f,.416f,.707f,.993f);
            const float Sip=Ramp(T,.327f,.585f,.668f,.829f);
            const float Swallow=Ramp(T,.541f,.59f,.626f,.694f);
            const FRotator Drink(22.+45.*Sip+3.44*Swallow,-6.12,-3.3+2.56*Sip);
            const FVector Lip(20.72,.94,-6.31-.31*Swallow);
            Home=FMath::Lerp(Home,Lip-Drink.RotateVector(FVector(-1.216,0,5.79)),double(Bring));
            Orient=FMath::Lerp(Orient,Drink,double(Bring));
        }
    }
    if(Tilt>0&&Selected==Rook)
    {
        const float Lock=Ramp(P,.724f,.748f,.78f,.845f);
        Home=FMath::Lerp(Home,FVector(34.5+1.15*Lock,6.4,-9.+.93*Lock),double(Tilt));
        Orient=FMath::Lerp(Orient,FRotator(6.3-2.*Lock,-14.,19.2),double(Tilt));
    }
    else if(Tilt>0)
    {
        const float Extract=Ramp(P,.219f,.349f,.372f,.5f);
        const float Seat=Ramp(P,.699f,.738f,.748f,.812f);
        const float Catch=bDry?Ramp(P,.798f,.836f,.84f,.899f):0;
        const float Change=Ramp(P,.189f,.338f,.654f,.783f);
        FVector Raised(Long?36.87:41.26,Long?9.38:6.34,Long?-3.166:-.763);
        Raised+=FVector(.426*Change,-.77*Change,(Long?2.01:2.499)*Change);
        Raised+=FVector(-1.16*Extract+1.71*Seat,-.91*Extract-.71*Seat,-1.23*Extract+1.41*Seat+.461*Catch);
        const FRotator Rolled((Long?7.51:12.74)+1.32*Extract+2.03*Seat+1.41*Catch,
            (Long?-16.71:8.53)-(Long?8.66:3.04)*Change+2.64*Extract-2.26*Seat,
            (Long?50.62:48.91)+3.71*Extract-3.21*Catch+3.66*Change);
        Home=FMath::Lerp(Home,Raised,double(Tilt));
        Orient=FMath::Lerp(Orient,Rolled,double(Tilt));
    }
    if(Show>0&&Food(Selected))
    {
        const bool Left=Selected==Noodles||Selected==Chips;
        Home+=FVector(Left?4.:1.5,Left?6.1:-10.21,5.39)*Show;
        Orient+=FRotator(11.,Left?32.:41.,2.3)*Show+FRotator(-19.,-61.,-7.6)*Turn;
    }
    else if(Show>0&&Melee(Selected))
    {
        Home+=FVector(.4,-15.1,1.2)*Show;
        Orient+=FRotator(2.,22.,-33.)*Show+FRotator(-9.,-24.,29.)*Turn;
    }
    else if(Show>0)
    {
        Home+=FVector(Long?8.:2.2,Weapon?-14.5:-10.,Weapon?6.94:2.68)*Show;
        Orient+=FRotator(Weapon?5.1:7.,Weapon?57.:23.,Weapon?31.:.5)*Show;
        Orient+=FRotator(-6.43,-15.3,Weapon?-64.1:-18.)*Turn;
    }
    // Lower the whole rig even if the interrupted reload fully controls its pose.
    Home+=FVector(-4.4,5.71,-32.)*Lift;
    Orient+=FRotator(-33.,15.,13.)*Lift;
    // The weapon inherits camera recoil exactly once. The action has a smaller local kick.
    const FQuat Camera=KickOffset.Quaternion();
    Mount->SetRelativeLocationAndRotation(Camera.RotateVector(Home),Camera*Orient.Quaternion());
    Eye->SetFirstPersonFieldOfView(ViewFov());
    PoseHands(P,Long);
    PoseEffects(Dt);
}
bool UDreamGear::StableHold() const
{
    if(!bActive||!CheckMeshes()||!Ready())return false;
    for(auto* Part:{Parts[Grip].Get(),Parts[Piece].Get(),Parts[SleeveRight].Get()})
        if(!Part||Part->GetRelativeTransform().ContainsNaN())return false;
    return true;
}
bool UDreamGear::ContactOK() const
{
    if(!Gun(Selected)||!StableHold())return false;
    const float Phase=ReloadProgress();
    const auto& Mag=Parts[Magazine]->GetRelativeTransform();
    if(Selected==Rook)
    {
        const auto& Barrel=Parts[Mechanism]->GetRelativeTransform();
        const bool Load=Phase>=.25f&&Phase<.848f;
        if(!Barrel.Equals(RookHinge(Phase),.002)||Parts[LoadingGrip]->IsVisible()!=Load||
            Parts[Support]->IsVisible()==Load)return false;
        for(int I=0;I<2;++I)
        {
            const auto* Round=Parts[I?Feed:Magazine].Get();
            if(!Round->IsVisible()&&Ammo[Rook]>=2-I)return false;
            if(Round->IsVisible()&&(Phase<.18f||Phase>=.733f)&&
                !Round->GetRelativeLocation().Equals(Barrel.TransformPosition(ShellSeat(I)),.02))return false;
        }
        return true;
    }
    if(Phase>=.23f&&Phase<=.77f)
        return Parts[LoadingGrip]->IsVisible()&&!Parts[Support]->IsVisible()&&
            Parts[Feed]->IsVisible()==(Ammo[Selected]>0||Phase>=.485f)&&
            Parts[Feed]->GetRelativeTransform().Equals(Mag,.002)&&
            Parts[LoadingGrip]->GetRelativeLocation().Equals(Mag.TransformPosition(MagHold()),.02);
    if(Phase<=.135f||Phase>=.885f)
        return !Parts[LoadingGrip]->IsVisible()&&Parts[Support]->IsVisible()&&Mag.Equals(FTransform::Identity,.005);
    return true;
}
float UDreamGear::SightError() const
{
    if(!Gun(Selected)||!Mount)return 180.f;
    const FVector Center(Rifle(Selected)?6.78:Selected==Kite?11.39:23.15,0,SightHeight());
    const FVector Sight=Mount->GetRelativeTransform().TransformPosition(Center);
    const FVector D=KickOffset.Quaternion().UnrotateVector(Sight);
    return float(FMath::RadiansToDegrees(FMath::Atan2(FMath::Sqrt(D.Y*D.Y+D.Z*D.Z),D.X)));
}
