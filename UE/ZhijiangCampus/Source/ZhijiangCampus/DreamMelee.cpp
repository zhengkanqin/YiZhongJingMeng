#include "DreamGear.h"
#include "DreamBook.h"
#include "Camera/CameraComponent.h"
#include "Components/PrimitiveComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include <cfloat>

using namespace DreamGear;

namespace
{
    struct FStrike
    {
        double Reach,Radius,Side,Vertical;
        float HeavySeconds;
    };
    FStrike Strike(int Slot,bool Heavy)
    {
        // Signed angles describe the half-arc swept on either side of the
        // optical axis. The leading edge of the blade travels diagonally.
        switch(Slot)
        {
            case Broom: return Heavy?FStrike{177.,19.,52.,-6.,.786f}:FStrike{151.,16.,36.,1.,0};
            case Racket:return Heavy?FStrike{146.,12.,17.,38.,.582f}:FStrike{125.,10.,32.,9.,0};
            default:    return Heavy?FStrike{198.,8.,18.,42.,1.026f}:FStrike{168.,6.,36.,18.,0};
        }
    }
    struct FGripPose
    {
        FVector Position;
        FRotator Rotation;
    };
    FGripPose Mix(const FGripPose& A,const FGripPose& B,double Amount)
    {
        return {A.Position+(B.Position-A.Position)*Amount,A.Rotation+(B.Rotation-A.Rotation)*Amount};
    }
}

void UDreamGear::Swing(bool Heavy)
{
    bHeavy=Heavy;
    SwingLength=Heavy?Strike(Selected,true).HeavySeconds:Item(Selected).Interval;
    MeleeSwing=SwingLength;
    HitStop=QueuedPress=0;
    Play(12+Selected-Broom,Heavy?1.07f:.75f);
}

void UDreamGear::TickMelee(float Dt,bool Cancel)
{
    if(Cancel||!Melee(Selected))
    {
        MeleeSwing=HitStop=QueuedPress=0;
        return;
    }
    const float Contact=SwingLength*(1.f-ImpactPhase());
    if(MeleeSwing>Contact&&MeleeSwing-Dt<=Contact)
    {
        Dt=FMath::Max(0.f,Dt-(MeleeSwing-Contact));
        MeleeSwing=Contact;
        MeleeHit();
    }
    // Only the grip pauses on contact. Neither the camera nor the world stalls.
    const float Pause=FMath::Min(HitStop,Dt);
    HitStop-=Pause;
    MeleeSwing=FMath::Max(0.f,MeleeSwing-(Dt-Pause));
}

void UDreamGear::PoseMelee(FVector& Home,FRotator& Orient) const
{
    const bool Blade=Selected==Sword,Net=Selected==Racket;
    const FGripPose Rest=Blade?FGripPose{{43.8,13.3,-8.6},{-64.,-13.,11.}}:
        Net?FGripPose{{40.5,14.1,-11.3},{-56.,-16.,16.}}:
            FGripPose{{41.7,16.1,-11.8},{-55.5,-9.4,14.}};
    Home=Rest.Position;Orient=Rest.Rotation;
    if(MeleeSwing<=0||SwingLength<=0)return;
    FGripPose Load,StrikePose,Finish;
    if(Selected==Broom)
    {
        // A two-height lateral sweep, with a long, low recovery on the heavy.
        Load=bHeavy?FGripPose{{30.8,17.6,-12.3},{-78.,15.,23.}}:FGripPose{{35.2,17.,-8.3},{-69.,6.,21.}};
        StrikePose=bHeavy?FGripPose{{48.,11.6,-13.5},{-81.,-13.,5.}}:FGripPose{{44.5,10.2,-12.4},{-80.,-15.,7.}};
        Finish=bHeavy?FGripPose{{32.6,-12.7,-4.3},{-71.,-46.,-19.}}:FGripPose{{37.,-6.9,-8.1},{-82.,-28.,-16.}};
    }
    else if(Net)
    {
        // A short forehand flick versus a steep overhand smash.
        Load=bHeavy?FGripPose{{31.7,13.7,5.3},{-34.,-6.,35.}}:FGripPose{{35.9,15.4,-3.8},{-53.,9.,24.}};
        StrikePose=bHeavy?FGripPose{{46.4,11.6,-13.1},{-74.,-17.,5.}}:FGripPose{{44.7,10.4,-12.5},{-75.,-19.,6.}};
        Finish=bHeavy?FGripPose{{36.9,-3.1,-12.8},{-115.,-15.,-16.}}:FGripPose{{36.7,-4.7,-9.3},{-99.,-24.,-13.}};
    }
    else
    {
        // Diagonal cut versus an overhead cleave. Lead the handle into the
        // target, then let the blade carry the wrist across the body.
        Load=bHeavy?FGripPose{{32.9,11.2,6.1},{-28.,-1.,22.}}:FGripPose{{33.,16.2,-3.5},{-51.,3.,23.}};
        StrikePose=bHeavy?FGripPose{{48.,12.,-14.1},{-77.,-16.,6.}}:FGripPose{{45.,10.7,-13.4},{-77.,-18.,8.}};
        Finish=bHeavy?FGripPose{{35.2,-7.8,-12.1},{-115.,-19.,-12.}}:FGripPose{{36.9,-9.2,-10.8},{-101.,-30.,-18.}};
    }
    // Draw the elbow back before unwinding the wrist, then follow through across the body.
    const double Width=bHeavy?1.:.69;
    Load.Position+=FVector(-2.7,5.9,Net?2.8:1.8)*Width;
    Load.Rotation+=FRotator(Blade?9.:1.,Net?14.:28.,6.)*Width;
    Finish.Position+=FVector(1.7,-6.2,Net?-2.3:-.6)*Width;
    Finish.Rotation+=FRotator(bHeavy&&Selected!=Broom?-15.:0.,-21.,-5.)*Width;
    const double T=FMath::Clamp(1.-MeleeSwing/SwingLength,0.,1.);
    const double HalfStroke=bHeavy?.167:.195,Begin=ImpactPhase()-HalfStroke,End=ImpactPhase()+HalfStroke;
    FGripPose Pose;
    if(T<Begin)
        Pose=Mix(Rest,Load,FMath::SmoothStep(0.,Begin,T));
    else if(T<End)
    {
        // A quadratic blend has nonzero velocity through the strike, landing on
        // StrikePose precisely when the hit test fires, even at low frame rates.
        const double U=FMath::SmoothStep(Begin,End,T);
        Pose=Mix(Load,Finish,U);
        const auto Middle=Mix(Load,Finish,.5);
        const double Lead=4.*U*(1.-U);
        Pose.Position+=(StrikePose.Position-Middle.Position)*Lead;
        Pose.Rotation+=(StrikePose.Rotation-Middle.Rotation)*Lead;
    }
    else
    {
        const double U=FMath::SmoothStep(End,1.,T);
        Pose=Mix(Finish,Rest,U);
        const double Dip=4.*U*(1.-U)*(bHeavy?1.:.51);
        Pose.Position+=FVector(-4.,.5,-5.1)*Dip;
        Pose.Rotation+=FRotator(-7.4,1.,6.2)*Dip;
    }
    const double Wind=FMath::Sin(2.*PI*T)*FMath::Sin(PI*T);
    Pose.Position+=FVector(0,2.3,1.2)*(Wind*Width);
    Pose.Rotation.Roll+=6.7*Wind*Width;
    Home=Pose.Position;Orient=Pose.Rotation;
}

void UDreamGear::MeleeHit()
{
    if(!Melee(Selected)||!Carrier||!Eye)return;
    const auto Profile=Strike(Selected,bHeavy);
    const FVector At=Eye->GetComponentLocation();
    const FQuat AimAxis=OpticalAxis();
    const FCollisionQueryParams Query(SCENE_QUERY_STAT(DreamMelee),false,Carrier);
    FHitResult WorldHit;
    ADreamBook* Book=nullptr;
    const int Steps=FMath::Clamp(FMath::CeilToInt(Profile.Reach*FMath::DegreesToRadians(
        FMath::Sqrt(Profile.Side*Profile.Side+Profile.Vertical*Profile.Vertical))/(1.8*Profile.Radius)),4,13);
    double Best=DBL_MAX;
    FVector TargetPoint=FVector::ZeroVector,TargetNormal=FVector::ZeroVector;
    if(Target){++Shots;LastPoints=0;HitFlash=0;LastResult=.64f;}
    // Trace centre first, then fan out to cover the whole moving head. These
    // samples form one strike and can yield at most one hit and one score.
    for(int I=0;I<=Steps*2;++I)
    {
        const double Offset=double((I+1)/2)*(I%2?1.:-1.)/Steps;
        const FVector D=AimAxis.RotateVector(FRotator(Profile.Vertical*Offset,Profile.Side*Offset,0).Vector());
        FHitResult Hit;
        const bool Blocked=GetWorld()->SweepSingleByChannel(Hit,At,At+D*Profile.Reach,FQuat::Identity,
            ECC_Visibility,FCollisionShape::MakeSphere(float(Profile.Radius)),Query);
        // A desk touched by a different part of the arc does not cancel a
        // clear hit on the book. Each sweep still stops at its own first wall.
        if(Blocked&&!Book)
        {
            Book=Cast<ADreamBook>(Hit.GetActor());
            if(Book||!WorldHit.bBlockingHit)WorldHit=Hit;
        }
        if(!Target)continue;
        const FTransform& Plate=Target->GetComponentTransform();
        const FVector Local=Plate.InverseTransformPosition(At),Ray=Plate.InverseTransformVectorNoScale(D);
        const double Depth=Ray.X>.001?(-.51-Local.X)/Ray.X:-1.;
        if(Depth<=0||Depth>Profile.Reach||(Blocked&&Depth>Hit.Distance+Profile.Radius))continue;
        const FVector P=Local+Ray*Depth;
        const double Error=FMath::Sqrt(P.Y*P.Y+P.Z*P.Z);
        if(Error>=Best||Error>18.4+Profile.Radius)continue;
        const double K=FMath::Min(1.,18.4/FMath::Max(.01,Error));
        const FVector Spot=Plate.TransformPosition(FVector(-.65,P.Y*K,P.Z*K));
        if(GetWorld()->LineTraceTestByChannel(At,Spot,ECC_Visibility,Query))continue;
        TargetPoint=Spot;TargetNormal=-Plate.GetUnitAxis(EAxis::X);Best=Error;
    }
    const bool SweptFloor=Selected==Broom&&Best==DBL_MAX&&!Book&&
        SweepFloor(WorldHit,At,AimAxis,Profile.Reach,float(Profile.Radius));
    if(Best==DBL_MAX&&!WorldHit.bBlockingHit)return;
    FVector Point=WorldHit.ImpactPoint,Normal=WorldHit.ImpactNormal;
    if(Best!=DBL_MAX)
    {
        Point=TargetPoint;Normal=TargetNormal;
        LastPoints=FMath::Clamp(10-FMath::FloorToInt(Best/1.84),1,10);
        Score+=LastPoints;++Hits;HitFlash=.39f;
    }
    else if(Book)
    {
        const auto& Weapon=Item(Selected);
        if(!Book->Strike(bHeavy?Weapon.HeavyDamage:Weapon.Damage))return;
    }
    else
    {
        const FVector Direction=(Point-At).GetSafeNormal();
        const float Force=Item(Selected).Kick*(bHeavy?2.1f:1.f);
        if(auto* Body=WorldHit.GetComponent();Body&&Body->IsSimulatingPhysics(WorldHit.BoneName))
            Body->AddImpulseAtLocation(Direction*(Force*1370.),Point,WorldHit.BoneName);
        if(auto* Pawn=Cast<APawn>(WorldHit.GetActor()))
            UGameplayStatics::ApplyPointDamage(Pawn,Force*14.f,Direction,WorldHit,Carrier->GetController(),Carrier,nullptr);
    }
    HitStop=bHeavy?.058f:.025f;
    const float PunchScale=bHeavy?1.72f:1.f;
    // Leave a short-lived scrape where the edge travels through a surface.
    // The tangent spread sells a broad swing and gives walls a visible slash
    // instead of only a generic puff of dust.
    if(Normal.SizeSquared()>.1f)
    {
        if(Best!=DBL_MAX)
            Pop(FDreamDebris::TargetHole,Point,Target->GetComponentTransform().InverseTransformPosition(Point),
                15.f,Selected,FMath::Clamp(float((18.4-Best)/15.),.14f,bHeavy?1.f:.68f));
        else if(!Book&&!SweptFloor)
            Pop(FDreamDebris::Slash,Point+Normal*.13f,Normal,15.f,Selected,
                (Selected==Sword?1.08f:.76f)*(bHeavy?1.35f:.87f),&WorldHit);
    }
    if(!SweptFloor)
        Pop(FDreamDebris::Vapour,Point+Normal*2.,Normal*16.+FVector(0,0,17),.29f,Empty,
            (Selected==Broom?10.4f:5.2f)*PunchScale);
    if(Selected==Sword)
        for(int I=0;I<(bHeavy?10:4);++I)
            Pop(FDreamDebris::Shard,Point+Normal,(Normal+FxStream.VRand())*FxStream.FRandRange(70,153)*PunchScale,
                .186f,Reed,.54f*PunchScale);
    else if(bHeavy&&!SweptFloor)
        for(int I=0;I<5;I++)
            Pop(FDreamDebris::Shard,Point+Normal,(Normal+FxStream.VRand()*.82f)*FxStream.FRandRange(54,126),
                .16f,Reed,.42f*PunchScale);
    if(Selected==Sword)Play(11,bHeavy?.76f:.48f);
    if(Selected!=Sword||bHeavy)Play(15,bHeavy?.97f:.62f);
    Impulse.X+=Item(Selected).Kick*12.f*PunchScale;
    Impulse.Y+=Item(Selected).Kick*(bHeavy?-7.2f:-4.4f);
    SideKick+=Stream.FRandRange(-.63f,.63f)*PunchScale;
}
