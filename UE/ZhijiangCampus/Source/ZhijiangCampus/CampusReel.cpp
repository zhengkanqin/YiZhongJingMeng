#include "CampusGuide.h"

#if WITH_EDITOR
#include "CampusWalker.h"
#include "CampusRooms.h"
#include "DreamGear.h"
#include "DreamStorm.h"
#include "Camera/CameraComponent.h"
#include "Misc/FileHelper.h"
#include "UnrealClient.h"

// -CampusTour -CampusReel -UseFixedTimeStep -fps=60 -NoSound
// Sample the game mixer at 400 samples per frame, independent of disk speed.
void ACampusGuide::ReelTick()
{
    using namespace DreamGear;
    constexpr int Rate=60, Samples=24000/Rate, Warmup=42, Length=Rate*49;
    constexpr float Dt=1.f/Rate;
    const int Frame=TourFrames++-Warmup;
    auto* G=Walker->Gear.Get();
    if(Frame==-Warmup)
    {
        Visit(3);
        Walker->Place(FVector(-2310,-21140,99.08),FRotator(-3,12,0));
        G->Select(Kite,true);
        G->Ammo[Kite]=2;
        G->Practice();
        bSound=true;
        NoticeTime=HintTime=TravelFade=G->WheelHint=0;
        ReelPcm.Reserve(Length*Samples*sizeof(int16));
    }
    if(Frame<0)return;
    if(Frame>=Length)
    {
        const bool AudioOK=FFileHelper::SaveArrayToFile(ReelPcm,*(TourPath/TEXT("mix.pcm")));
        if(Storm)EndStorm();
        Report+=FString::Printf(TEXT("%d frames, %d samples, audio=%d\nFINISHED\n"),Length,ReelPcm.Num()/2,int(AudioOK));
        FFileHelper::SaveStringToFile(Report,*(TourPath/TEXT("check.txt")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
        FGenericPlatformMisc::RequestExit(false);
        return;
    }
    auto Between=[Frame](int Start,int End){return Frame>=Start&&Frame<End;};
    auto Equip=[&](int At,int Slot){if(Frame==At)G->Equip(Slot);};
    if(Frame<1350)
    {
        Equip(232,Reed);Equip(674,Dusk);Equip(824,Pulse);Equip(1040,Mist);Equip(1214,Ward);
        if(Frame==819&&G->TargetUp())G->Practice();
        G->BeginAim(Between(22,94)||Between(576,649)||Between(714,791));
        if(Frame==106||Frame==321)G->Reload();
        if(Frame==454)G->InspectItem();
        const bool Fire=Frame==56||Frame==83||Frame==759||Frame==1254;
        const bool Hold=Between(272,305)||Between(613,632)||Between(864,877)||Between(1071,1080);
        const bool Press=Fire||Frame==272||Frame==613||Frame==864||Frame==1071;
        G->Update(Dt,this,false,true,82,false);
        G->Trigger(Press,Hold||Fire);
        G->MoveCamera(Dt,FVector2D::ZeroVector,0,false,false);
        G->WheelHint=0;
    }
    else if(Frame<2040)
    {
        if(Frame==1350)
        {
            Visit(2);
            Walker->Place(CampusRooms::Rooms[0].Local(0.,-3.05,.936),FRotator(-14,0,0));
            TravelFade=NoticeTime=HintTime=0;
        }
        if(Frame==1399)
        {
            BeginExam();
            if(Page==ECampusPage::Exam){ExamRandom.Initialize(1907);ExamQuestions.Reset();StartPaper();}
        }
        if(Page==ECampusPage::Exam)
        {
            auto Answer=[&](bool Miss)
            {
                const int Key=(ExamQuestions[ExamIndex].Correct+(Miss?1:0))%4;
                ExamAction(DreamExam::OptionBase+Key);
            };
            for(int I=0;I<8;I++)
            {
                if(Frame==1451+26*I)Answer(I==2||I==7);
                if(Frame==1464+26*I)ExamAction(DreamExam::Next);
            }
            if(Frame==1771)ExamAction(DreamExam::Retry);
            if(Frame==1826||Frame==1888)Answer(false);
            if(Frame==1848||Frame==1911)ExamAction(DreamExam::Next);
            if(Frame==2018)EndExam();
        }
        if(Page==ECampusPage::Walk)
        {
            G->Update(Dt,this,false,true,82,false);
            G->MoveCamera(Dt,FVector2D::ZeroVector,0,false,false);
        }
    }
    else
    {
        if(Frame==2040)BeginStorm();
        if(Storm)Storm->Frame(0,float(Frame-2040)/Rate);
    }
    int16 Pcm[Samples];
    RenderPcm(Dt,Pcm,Samples);
    ReelPcm.Append(reinterpret_cast<const uint8*>(Pcm),sizeof(Pcm));
    if(Frame%Rate==0)
    {
        Report+=FString::Printf(TEXT("second=%d page=%d slot=%d rounds=%d throws=%d index=%d points=%d storm=%d\n"),
            Frame/Rate,int(Page),G->Selected,G->RoundsFired,G->Throws,ExamIndex,ExamScore,int(Storm&&Storm->bVisible));
        FFileHelper::SaveStringToFile(Report,*(TourPath/TEXT("check.txt")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
    }
    const FString File=TourPath/FString::Printf(TEXT("frame-%05d.png"),Frame);
    FScreenshotRequest::RequestScreenshot(File,false,false);
}
#endif
