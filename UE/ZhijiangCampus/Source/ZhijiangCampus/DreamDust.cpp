#include "DreamGear.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Materials/MaterialInstanceDynamic.h"

bool UDreamGear::SweepFloor(FHitResult& Hit,const FVector& At,const FQuat& Axis,double Reach,float Radius)
{
    const auto* Move=Carrier->GetCharacterMovement();
    const FVector Forward=Axis.GetForwardVector();
    if(!Move->IsMovingOnGround()||Forward.Z>-.35)return false;
    const FVector Feet=Carrier->GetActorLocation()-FVector::UpVector*Carrier->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
    const FCollisionQueryParams Q(SCENE_QUERY_STAT(BroomContact),false,Carrier);
    auto* World=GetWorld();
    // The combat fan starts at eye level. At a shallow downward angle only
    // the lower bristles reach the floor. Never extend a blocked combat ray.
    FHitResult Contact=Hit;
    if(!Contact.bBlockingHit)
    {
        const FVector Grip=At-FVector::UpVector*FMath::Clamp((At.Z-Feet.Z)*.31,0.,48.);
        if(World->LineTraceTestByChannel(At,Grip,ECC_Visibility,Q)||
           !World->SweepSingleByChannel(Contact,Grip,Grip+Forward*Reach,FQuat::Identity,
                ECC_Visibility,FCollisionShape::MakeSphere(Radius),Q))return false;
    }
    const FVector P=Contact.ImpactPoint,N=Contact.ImpactNormal;
    if(Contact.bStartPenetrating||!Move->IsWalkable(Contact)||
       FMath::Abs((P-Feet).Dot(N))>Move->MaxStepHeight||
       World->LineTraceTestByChannel(At,P+N*3.,ECC_Visibility,Q))return false;

    // Share the timer only across an unobstructed, contiguous floor patch.
    FDustArea* Nearest=nullptr;
    double Range=92.;
    for(auto& Area:BroomDust)
    {
        const FVector Delta=P-Area.Origin;
        const double Distance=Delta.Size();
        if(Distance>=Range||Area.Normal.Dot(N)<.92||FMath::Abs(Delta.Dot(N))>12.)continue;
        if(World->LineTraceTestByChannel(P+N*9.,Area.Origin+Area.Normal*9.,ECC_Visibility,Q))continue;
        Nearest=&Area;
        Range=Distance;
    }
    if(Nearest)
    {
        Nearest->Left=FMath::Min(15.f,Nearest->Left+2.f);
        Nearest->LastSweep=0;
        if(Nearest->Sweeps<20)
        {
            ++Nearest->Sweeps;
            SpreadDust(*Nearest);
        }
        Hit=Contact;
        return true;
    }

    FDustArea NewArea;
    NewArea.Origin=P;NewArea.Normal=N;NewArea.Left=2.f;NewArea.Sweeps=1;
    NewArea.Across=FVector::VectorPlaneProject(-Axis.GetRightVector(),N).GetSafeNormal();
    SpreadDust(NewArea);
    if(NewArea.Plumes.IsEmpty())return false;
    // Bounded independently of projectile and grenade effect budgets.
    if(BroomDust.Num()>=8)
    {
        int32 Shortest=0;
        for(int32 I=1;I<BroomDust.Num();++I)
            if(BroomDust[I].Left<BroomDust[Shortest].Left)Shortest=I;
        RemoveDust(Shortest);
    }
    BroomDust.Add(MoveTemp(NewArea));
    Hit=Contact;
    return true;
}

void UDreamGear::SpreadDust(FDustArea& Area)
{
    using namespace DreamGear;
    // Lifetime and growth are independent. Match the grenade at ten hits,
    // then double its horizontal span by twenty. Keep the cloud near the floor.
    const float Scale=Area.Sweeps<10?FMath::Lerp(.18f,1.f,(Area.Sweeps-1)/9.f):Area.Sweeps*.1f;
    const int CountGoal=7+(MistPlumes-7)*(FMath::Min(Area.Sweeps,10)-1)/9;
    const FVector P=Area.Origin,N=Area.Normal,Along=N.Cross(Area.Across);
    const FCollisionQueryParams Q(SCENE_QUERY_STAT(BroomSpread),false,Carrier);
    auto* World=GetWorld();
    // Fixed per-area distribution. Repeated sweeps grow the same lobes and
    // fill the gaps, without consuming the shot or grenade random streams.
    FRandomStream Pattern(43781);
    for(int I=0;I<CountGoal;++I)
    {
        const int Band=(I*17)%MistPlumes;
        const float Angle=FMath::DegreesToRadians(I*137.508f+Pattern.FRandRange(-5.f,5.f));
        const FVector Direction=Area.Across*FMath::Cos(Angle)+Along*FMath::Sin(Angle);
        const double Reach=MistRing(Band)*Pattern.FRandRange(.91f,1.07f)*Scale;
        float Size=Pattern.FRandRange(MistRadiusMin,MistRadiusMax)*1.12f*Scale;
        // Keep the original stroke direction visible in the narrow initial fan.
        const FVector Fan=Area.Across*((I-2.)*17.75)+Along*(I%2?28.:11.);
        FVector Travel=I<7?FMath::Lerp(Fan,Direction*Reach,FMath::Min(1.,(Area.Sweeps-1)*.25)):Direction*Reach;
        // Trace the whole envelope along its path. Bound its height separately
        // so the cloud can spread under ceilings without reaching an upper floor.
        const FQuat Plane=FRotationMatrix::MakeFromXZ(Travel,N).ToQuat();
        for(;Size>5.f;Size*=.61f)
        {
            const double Bound=Size*1.46,HalfHeight=FMath::Min(153.,Size*1.17);
            // Leave the first few centimetres to the ground-support probes.
            // Otherwise the contact margin on a wide box can treat the floor
            // itself as a vertical obstacle and squeeze every lobe flat.
            const FVector Source=P+N*(HalfHeight+16.);
            FHitResult Barrier;
            if(!World->SweepSingleByChannel(Barrier,Source,Source+Travel,Plane,ECC_Visibility,
               FCollisionShape::MakeBox(FVector(Bound,Bound,HalfHeight)),Q))break;
            if(Barrier.bStartPenetrating||Barrier.Time<.1f)continue;
            Travel*=Barrier.Time*.95;
            break;
        }
        // Probe the path as it lengthens so dust cannot cross a stairwell.
        const int Steps=FMath::Max(1,FMath::CeilToInt(Travel.Size()/82.));
        for(int Step=1;Step<=Steps;++Step)
        {
            FHitResult Support;
            const FVector Sample=P+Travel*(double(Step)/Steps);
            if(World->LineTraceSingleByChannel(Support,Sample+N*14.,Sample-N*14.,ECC_Visibility,Q)&&
               Carrier->GetCharacterMovement()->IsWalkable(Support))continue;
            Travel*=double(Step-1)/Steps;
            break;
        }
        if(!Area.Plumes.IsValidIndex(I))
        {
            if(Size<=5.f)break;
            auto* MeshPart=DreamGear::Prop(Carrier,nullptr,TEXT("Smoke"));
            if(!MeshPart)break;
            auto* Tint=DreamGear::Paint(MeshPart,I%2?FLinearColor(.63f,.59f,.543f):FLinearColor(.73f,.7f,.664f),0.f);
            if(!Tint){MeshPart->DestroyComponent();break;}
            Tint->SetScalarParameterValue(TEXT("Age"),I*1.847f);
            MeshPart->SetWorldLocation(P+N*.5);
            MeshPart->SetWorldScale3D(FVector(.08));
            auto& Plume=Area.Plumes.AddDefaulted_GetRef();
            Plume.Mesh=MeshPart;Plume.Tint=Tint;
            Plume.Age=-.026f*(I%7);
        }
        auto& Plume=Area.Plumes[I];
        Plume.Destination=Travel;
        Plume.TargetRadius=Size>5.f?Size:0.f;
    }
}

float UDreamGear::DustExtent() const
{
    if(BroomDust.IsEmpty())return 0.f;
    float Extent=0.f;
    for(const auto& Plume:BroomDust[0].Plumes)
        if(const auto* Part=Plume.Mesh.Get())
        {
            const FVector Delta=Part->GetComponentLocation()-BroomDust[0].Origin;
            Extent=FMath::Max(Extent,float(Delta.Size2D()+Part->GetComponentScale().X));
        }
    return Extent;
}

void UDreamGear::RemoveDust(int32 Index)
{
    for(auto& Plume:BroomDust[Index].Plumes)
        if(auto* Part=Plume.Mesh.Get())Part->DestroyComponent();
    BroomDust.RemoveAtSwap(Index,1,EAllowShrinking::No);
}

void UDreamGear::TickDust(float Dt)
{
    for(int32 I=BroomDust.Num()-1;I>=0;--I)
    {
        auto& Area=BroomDust[I];
        Area.Left-=Dt;
        if(Area.Left<=.0001f){RemoveDust(I);continue;}
        Area.LastSweep+=Dt;
        const FVector N=Area.Normal;
        const float Fade=FMath::SmoothStep(0.f,.91f,Area.Left);
        const float Gust=FMath::Exp(-Area.LastSweep*2.1f);
        for(int32 J=0;J<Area.Plumes.Num();++J)
        {
            auto& Plume=Area.Plumes[J];
            auto* Part=Plume.Mesh.Get();
            auto* Tint=Plume.Tint.Get();
            if(!Part||!Tint)continue;
            Plume.Age+=Dt;
            if(Plume.Age<=0.f)continue;
            const float T=Plume.Age;
            const float Ease=1.f-FMath::Exp(-FMath::Min(Dt,T)*7.6f);
            Plume.Drift=FMath::Lerp(Plume.Drift,Plume.Destination,double(Ease));
            Plume.Radius=FMath::Lerp(Plume.Radius,Plume.TargetRadius,Ease);
            const float Rise=1.f-FMath::Exp(-T*3.2f);
            const float Phase=J*2.39f+T*(.74f+(J%7)*.093f);
            const float Curl=FMath::Sin(Phase+Gust*1.71f);
            const float Radius=FMath::Max(.08f,Plume.Radius*(.76f+.22f*Rise+.02f*Curl));
            const FVector Tangent=Plume.Drift.GetSafeNormal(1.e-5,Area.Across);
            const FVector SweepOffset=Plume.Drift+N.Cross(Tangent)*(FMath::Min(Radius*.13f,18.f)*Curl);
            const double HeightScale=FMath::Min(130.f,Radius);
            const double Height=HeightScale*(.69+.33*Rise+.11*FMath::Cos(Phase)+.13*Gust);
            const FQuat Spin=FQuat(N,Curl*.51)*FRotationMatrix::MakeFromXZ(Tangent,N).ToQuat();
            Part->SetWorldLocationAndRotation(Area.Origin+SweepOffset+N*Height,Spin);
            Part->SetWorldScale3D(FVector(1.126*Radius,.965*Radius,(.39+.53*Rise)*HeightScale));
            const float Lift=FMath::SmoothStep(0.f,.17f,T);
            const float Density=.95f+.29f*Gust+.09f*Curl+.56f*FMath::Min(Area.Sweeps*.1f,1.f);
            Tint->SetScalarParameterValue(TEXT("Strength"),Lift*Fade*Density);
        }
    }
}
