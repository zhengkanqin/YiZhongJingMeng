#include "CampusGuide.h"
#include "CampusWalker.h"
#include "CampusPlaces.h"
#include "Camera/CameraComponent.h"

// A short in-engine visit, with the very same lighting, props and materials as the walk.
// Four numbers per camera position would obscure the paths. Store the look target explicitly.
namespace CampusFilm
{
    struct FView
    {
        int Stop;
        int Light;
        const TCHAR* Title;
        FVector From,To,Aim,EndAim; // east, north, eye height in model metres
        float Lens;
    };
    const FView Reel[]={
        {0,0,TEXT("一中惊梦"),{-3.5,-41,1.61},{-1,-31.5,2.28},{0,0,6.48},{0,0,6.98},66},
        {1,0,TEXT("校训石"),{-4.6,15.3,1.97},{.88,18.32,1.57},{0,30,2.65},{0,30,2.55},67},
        {6,2,TEXT("文英楼 · 庭院"),{-79.5,80.5,1.62},{-79.08,89.8,2.17},{-77.8,99,4.48},{-80.6,107,4.21},79},
        {2,0,TEXT("教室 · 最后一排"),{-62.52,83.1,1.66},{-59.93,83.13,1.79},{-60.25,93.4,1.5},{-60.35,93.4,1.6},75},
        {8,0,TEXT("从讲台往回看"),{58.96,92.32,1.87},{57.88,92.39,1.94},{56.04,82,1.44},{57.87,82,1.35},73},
        {3,0,TEXT("田径场"),{-214.6,-29.5,1.38},{-223.6,-29.5,1.7},{-251,-6,2.75},{-263,-9,2.85},71},
        {14,0,TEXT("食堂"),{-168.9,248.88,1.48},{-168.3,254.9,1.68},{-161.7,265.91,1.15},{-170.8,268.36,1.35},76},
        {4,0,TEXT("八人寝室"),{-275.59,205.94,1.41},{-273.9,205.92,1.51},{-270.11,205.98,.99},{-270.14,205.91,1.22},82},
        {12,0,TEXT("升旗台与文华楼"),{-13.61,137.2,1.65},{-7.34,137.5,2.2},{-1.,169,11.3},{1.2,169,11.84},70},
        {20,0,TEXT("化学实验室"),{21.56,190.62,2.721},{21.45,193.91,2.995},{30.1,193.16,2.15},{30.19,194.58,2.29},78},
        {19,0,TEXT("主楼后阶"),{3.76,215.61,2.322},{.85,210.412,1.595},{0,203.67,4.451},{0,202.01,2.63},76},
        {18,0,TEXT("回望 · 唤醒"),{-1.835,41.21,1.694},{1.106,39.012,1.755},{0,30.45,2.741},{0,30.49,2.341},72},
        {5,1,TEXT("湖畔 · 晚风"),{109.32,280.22,1.56},{102.4,284.56,2.76},{84.33,246.48,1.96},{77.54,247.51,2.96},71},
        {1,1,TEXT("广场 · 华灯初上"),{-2.9,16.3,3.93},{1.4,13.4,8.6},{-1,39,4.35},{0,61.2,6.88},66},
        {0,1,TEXT("常回来看看"),{1.98,-30.5,1.56},{.5,-39.3,1.78},{0,0,6.21},{0,0,6.6},70},
    };
    constexpr int Count=UE_ARRAY_COUNT(Reel);
    FVector ToUE(FVector P){return FVector(P.Y,P.X,P.Z)*100.;}
}
void ACampusGuide::BeginFilm()
{
    ReturnLight=TimeOfDay;
    SetPage(ECampusPage::Film);
    Walker->SetFreeCamera(true);
    bQuiet=false;
    CutTo(0);
}
void ACampusGuide::CutTo(int Number)
{
    Clip=(Number+CampusFilm::Count)%CampusFilm::Count;
    CutAge=0;
    const auto& View=CampusFilm::Reel[Clip];
    TimeLight(View.Light);
    ClipLabel=View.Title;
    Walker->Lens->SetFieldOfView(View.Lens);
    Walker->Place(CampusFilm::ToUE(View.From)-Walker->Lens->GetRelativeLocation(),CampusFilm::ToUE(View.Aim-View.From).Rotation());
}
void ACampusGuide::LeaveFilm(bool bVisit)
{
    bQuiet=false;
    if(bVisit)Visit(CampusFilm::Reel[Clip].Stop);
    else { TimeLight(ReturnLight); SetPage(ECampusPage::Cover); }
    Clip=-1;
}
void ACampusGuide::FrameFilm(float Dt)
{
    using namespace CampusFilm;
    constexpr float ShotLength=5.35f;
    {
        if(WasInputKeyJustPressed(EKeys::Escape)||WasInputKeyJustPressed(EKeys::RightMouseButton)){LeaveFilm(false);return;}
        if(WasInputKeyJustPressed(EKeys::SpaceBar)||WasInputKeyJustPressed(EKeys::Enter)){LeaveFilm(true);return;}
        if(WasInputKeyJustPressed(EKeys::H)||WasInputKeyJustPressed(EKeys::Tab))bQuiet=!bQuiet;
        if(WasInputKeyJustPressed(EKeys::Left)) CutTo(Clip-1);
        if(WasInputKeyJustPressed(EKeys::Right)) CutTo(Clip+1);
        CutAge+=FMath::Min(Dt,.1f);
        if(CutAge>=ShotLength)
        {
            if(Clip+1<Count)CutTo(Clip+1);else{LeaveFilm(false);return;}
        }
    }
    const auto& View=Reel[Clip];
    const float T=CutAge/ShotLength;
    const float Ease=.71f*T+.29f*T*T*(3-2*T);
    const auto P=ToUE(FMath::Lerp(View.From,View.To,Ease));
    const auto Aim=ToUE(FMath::Lerp(View.Aim,View.EndAim,Ease));
    const double Arc=FMath::Sin(UE_DOUBLE_PI*T*.5);
    const auto LensPos=P+FVector(0,0,5.5*Arc);
    Walker->Place(LensPos-Walker->Lens->GetRelativeLocation(),(Aim-LensPos).Rotation());
    CutAlpha=1-FMath::Clamp(FMath::Min(T,1-T)/.069f,0.f,1.f);
}


