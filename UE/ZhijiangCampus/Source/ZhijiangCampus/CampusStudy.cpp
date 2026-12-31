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
        }
    }
    const float Sit=FMath::SmoothStep(0.f,SitDuration,ExamEntry);
    const float Open=FMath::SmoothStep(0.f,OpenDuration,OpeningTime);
    const double Lean=FMath::SmoothStep(.16f,.92f,Sit);
    const float Turn=PageTurn*FMath::Sin(SheetTurn/.26f*PI);
    const double Breath=FMath::Sin(GetWorld()->GetTimeSeconds()*1.64);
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
    if(WidthPx>0&&HeightPx>0)Lens->SetFirstPersonFieldOfView(LensFov(WidthPx,HeightPx));
    const float Approach=FMath::SmoothStep(.29f,1.f,Sit);
    ExamSheet->SetRelativeLocationAndRotation(FVector(43.5+4.*(1.-Open)+3.*(1-Approach),-.58+.518*Turn,
        .41+.027*Breath-39.*(1.-Approach)),FRotator(64.+14.9*Open-11.*(1.-Approach),-.41+.52*Turn,.64-.73*Turn));
    const bool Visible=Approach>.02f;
    ExamSheet->SetVisibility(Visible);
    ExamCover->SetVisibility(Visible&&Study!=EStudyPhase::Writing);
    ExamPen->SetVisibility(Visible);
    const float Grasp=FMath::SmoothStep(.54f,.98f,Open);
    ExamHand->SetVisibility(Grasp>.01f);
    if(Study!=EStudyPhase::Writing)
    {
        // The pen lies on the desk until the cover is almost off the page.
        const FQuat From=FQuat::FindBetweenNormals(FVector(-.36,.58,.736).GetSafeNormal(),
            FVector(1.,-.14,0.).GetSafeNormal());
        const FQuat Tilt=FQuat::Slerp(From,FQuat::Identity,Grasp);
        const FVector Rest(-8.2,25.1,.012);
        ExamNib=FMath::Lerp(Rest,OnPage(1018,LineY(0)+11.,.95),double(Grasp));
        ExamNib.Z+=FMath::Sin(Grasp*PI)*2.479;
        ExamPen->SetRelativeLocationAndRotation(ExamNib,Tilt);
        ExamHand->SetRelativeLocationAndRotation(ExamNib+FVector(-7,14,3)*(1.-Grasp),FQuat::Identity);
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
            const double Lift=.135+Radius*(1.-Cos)+.39*FMath::Pow(U,20.)*FMath::Pow(V,7.)*(1.-Fraction);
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

