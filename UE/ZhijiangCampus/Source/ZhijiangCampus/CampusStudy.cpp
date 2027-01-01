#include "CampusGuide.h"
#include "CampusDoors.h"
#include "CampusWalker.h"
#include "CampusRooms.h"
#include "ExamDesk.h"
#include "Camera/CameraComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"

void ACampusGuide::ShadeExam()
{
    const bool Lit=Doors?Doors->LitAt(SeatTarget):bLights;
    const float ReadLight=TimeOfDay!=3?1.f:Lit?.59f:.013f;
    if(ExamPageInk)ExamPageInk->SetScalarParameterValue(TEXT("Strength"),ReadLight);
    if(ExamCover)
        if(auto* M=Cast<UMaterialInstanceDynamic>(ExamCover->GetMaterial(0)))
            M->SetScalarParameterValue(TEXT("Strength"),ReadLight);
}

void ACampusGuide::PositionSeated(float Dt)
{
    using namespace ExamDesk;
    ExamEntry=FMath::Min(SitDuration,ExamEntry+Dt);
    if(Study==EStudyPhase::Sitting&&ExamEntry>=SitDuration)Study=EStudyPhase::Closed;
    if(Study==EStudyPhase::Opening)
    {
        OpeningTime=FMath::Min(OpenDuration,OpeningTime+Dt);
        FoldCover(FMath::SmoothStep(0.f,OpenDuration,OpeningTime));
        if(OpeningTime>=OpenDuration)
        {
            Study=EStudyPhase::Writing;
            ExamCover->SetVisibility(false);
            ExamPen->SetRelativeTransform(RestPose());
        }
    }
    const float Sit=FMath::SmoothStep(0.f,SitDuration,ExamEntry);
    const float Open=FMath::SmoothStep(0.f,OpenDuration,OpeningTime);
    const double Lean=FMath::SmoothStep(.16f,.92f,Sit);
    const int Room=CampusRooms::Find(SeatTarget);
    const double DeskYaw=Room>=0?CampusRooms::Rooms[Room].Heading:ExamLook.Yaw;
    const auto Target=FRotator(-54.-19.*Open,DeskYaw,0).Quaternion();
    SetControlRotation(FQuat::Slerp(ExamLook.Quaternion(),Target,Sit).Rotator());
    // The camera settles over the nearest chair. The standing capsule stays
    // in the aisle so no collision toggle or teleport is required on exit.
    auto* Lens=Walker->Lens.Get();
    const FVector Aim=Walker->GetActorTransform().InverseTransformPosition(SeatTarget);
    FVector Offset=FMath::Lerp(ExamSavedCameraOffset,Aim,double(Sit));
    Offset.Z=FMath::Lerp(ExamSavedCameraOffset.Z,Aim.Z,Lean)-FMath::Sin(Lean*PI)*2.7;
    Lens->SetRelativeLocation(Offset);
    Lens->SetFieldOfView(FMath::Lerp(ExamSavedFov,67.f,Sit));
    int32 WidthPx=0,HeightPx=0;
    GetViewportSize(WidthPx,HeightPx);
    if(WidthPx>0&&HeightPx>0)
    {
        // MaintainYFOV derives vertical FOV from the authored aspect ratio.
        // Keep it in sync with the viewport so the horizontal paper projection
        // used for hit testing survives a resize, including a narrow window.
        Lens->SetAspectRatio(float(WidthPx)/HeightPx);
        Lens->SetFirstPersonFieldOfView(LensFov(WidthPx,HeightPx));
    }
    const float Approach=FMath::SmoothStep(.29f,1.f,Sit);
    ExamSheet->SetRelativeLocationAndRotation(FVector(43.5+4.*(1.-Open)+3.*(1-Approach),-.58,
        .41-39.*(1.-Approach)),FRotator(64.+14.9*Open-11.*(1.-Approach),-.41,.64));
    const bool Visible=Approach>.02f;
    ExamSheet->SetVisibility(Visible);
    ExamCover->SetVisibility(Visible&&Study!=EStudyPhase::Writing);
    // Bring the already gripped pen in from below the desk. The wrist and
    // barrel remain rigidly joined during both the entry and the stroke.
    const float Grasp=FMath::SmoothStep(.55f,.98f,OpeningTime/OpenDuration);
    ExamPen->SetVisibility(Visible&&Grasp>0,true);
    if(Study!=EStudyPhase::Writing)
    {
        const FTransform Rest=RestPose();
        FVector Nib=Rest.GetLocation()+FVector(-24.,14.,.88)*(1.-Grasp);
        Nib.Z+=FMath::Sin(Grasp*PI)*1.76;
        ExamPen->SetRelativeLocationAndRotation(Nib,
            FQuat::Slerp(FRotator(-6,11,0).Quaternion(),Rest.GetRotation(),Grasp));
    }
}

void ACampusGuide::FoldCover(float Fraction)
{
    // Roll from the loose edge to the binding. The centre line is an
    // arc-length parameter. Each sheet strip keeps its length as it curls.
    constexpr int Steps=96,Rows=7,Columns=Steps+1;
    constexpr int Count=Rows*Columns;
    TArray<int32> Indices;
    TArray<FVector> Points,Normals;
    TArray<FVector2D> UV;
    TArray<FColor> Colors;
    TArray<FProcMeshTangent> Tangents;
    const bool Create=ExamCover->GetNumSections()==0;
    const double Roll=FMath::SmoothStep(.70f,1.f,Fraction);
    const double Radius=5.7*(1.-Roll)+.21;
    const double Edge=42.-42.85*Fraction;
    Points.Reserve(Count);Normals.Reserve(Count);Colors.Reserve(Count);
    UV.Reserve(Count);Tangents.Reserve(Count);
    for(int Row=0;Row<Rows;++Row)
    {
        const double V=double(Row)/(Rows-1);
        const double Start=Edge+(V-.5)*3.6*FMath::Sin(PI*Fraction);
        for(int Step=0;Step<=Steps;++Step)
        {
            const double U=double(Step)/Steps;
            const double Arc=FMath::Max(0.,42.*U-Start);
            const double Angle=FMath::Min(double(PI),Arc/Radius);
            const double Sin=FMath::Sin(Angle),Cos=FMath::Cos(Angle);
            const double Y=-21.+42.*U-Arc+Radius*Sin-FMath::Max(0.,Arc-PI*Radius);
            const double Lift=ExamDesk::CoverLift(U*ExamDesk::Width,V*ExamDesk::Height,Fraction)+Radius*(1.-Cos);
            Points.Emplace(14.-28.*V,Y,Lift);
            Normals.Emplace(0,-Sin,Cos);
            UV.Emplace(U,V);
            Tangents.Emplace(FVector(0.,Cos,Sin),false);
            const uint8 K=uint8(FMath::Clamp(255.-50.*Sin-44.*FMath::Exp(-31.*U),0.,255.));
            Colors.Emplace(K,K,K,255);
            if(Create&&Row>0&&Step>0)
            {
                const int I=Row*Columns+Step;
                Indices.Append({I-Columns-1,I-1,I,I-Columns-1,I,I-Columns});
            }
        }
    }
    if(Create)ExamCover->CreateMeshSection(0,Points,Indices,Normals,UV,Colors,Tangents,false);
    else ExamCover->UpdateMeshSection(0,Points,Normals,UV,Colors,Tangents);
    for(int I=0;I<Count;++I)
    {
        Points[I]-=Normals[I]*.047;
        Normals[I]*=-1.;
        Colors[I]=FColor(190,171,121);
    }
    if(Create)
    {
        for(int I=0;I<Indices.Num();I+=3)Swap(Indices[I],Indices[I+1]);
        ExamCover->CreateMeshSection(1,Points,Indices,Normals,UV,Colors,Tangents,false);
    }
    else ExamCover->UpdateMeshSection(1,Points,Normals,UV,Colors,Tangents);
}

