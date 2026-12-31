#include "CampusGuide.h"
#include "CampusWalker.h"
#include "CampusRooms.h"
#include "ExamDesk.h"
#include "DreamGear.h"

#include "InputKeyEventArgs.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/CharacterMovementComponent.h"

void ACampusGuide::PaperStage(int Stage)
{
    using namespace DreamExam;
    auto Sit=[this](bool Lab,bool Ready)
    {
        if(Page==ECampusPage::Exam)EndExam();
        Visit(Lab?20:2);
        if(!Lab)Walker->Place(CampusRooms::Rooms[0].Local(0.,-3.05,.936),FRotator(-14,0,0));
        if(Ready)
        {
            BeginExam();
            ExamFrame(ExamDesk::SitDuration);
            OpenPaper();
            ExamFrame(ExamDesk::OpenDuration);
        }
    };
    if(Stage==570||Stage==573||Stage==576||Stage==580)
    {
        Sit(Stage==570,Stage==570||Stage==573);
        if(Stage==580)
        {
            Walker->Gear->Select(DreamGear::Reed,true);
            Walker->Gear->Ammo[DreamGear::Reed]=9;
        }
    }
    else if(Stage==571||Stage==574||Stage==591)
    {
        // Standalone review captures use a real desk and a fresh paper as well.
        if(Page!=ECampusPage::Exam||bExamDone)Sit(Stage==571,true);
        if(Page!=ECampusPage::Exam||ExamQuestions.Num()!=Count)return;
        for(int I=0;I<Count;I++)
        {
            ExamAction(IndexBase+I);
            const int Selected=(ExamQuestions[I].Correct+(Stage!=571&&(I==2||I==7)?1:0))%4;
            ExamAction(OptionBase+Selected);
        }
        ExamAction(Next);
    }
    else if(Stage==572||Stage==575)EndExam();
    else if(Stage==598)
    {
        PreviousStems.Reset();
        for(const auto& Q:ExamQuestions)PreviousStems.Add(Q.Stem);
    }
}
void ACampusGuide::PaperTick(int Stage)
{
    using namespace DreamExam;
    if(Page==ECampusPage::Walk)Explore(GetWorld()->GetDeltaSeconds());
    else if(Page==ECampusPage::Exam)ExamInput();
    if((Stage==576||Stage==580)&&TourFrames==9&&Page==ECampusPage::Exam)
    {
        ExamFrame(ExamDesk::SitDuration);
        ExamAction(Open);
        ExamFrame(ExamDesk::OpenDuration);
    }
    if(TourFrames!=4&&TourFrames!=6)return;
    const FKey Letters[]={EKeys::A,EKeys::B,EKeys::C,EKeys::D};
    const FKey Answer=ExamQuestions.Num()==Count?Letters[ExamQuestions[2].Correct]:EKeys::A;
    const FKey Keys[]={
        EKeys::E,EKeys::Enter,EKeys::LeftMouseButton,EKeys::Escape,
        EKeys::E,EKeys::Down,EKeys::D,EKeys::Enter,EKeys::Gamepad_DPad_Right,
        EKeys::A,EKeys::Q,EKeys::Gamepad_FaceButton_Bottom,EKeys::LeftMouseButton,EKeys::Two,
        EKeys::Enter,EKeys::Invalid,EKeys::Tab,EKeys::LeftMouseButton,Answer,
        EKeys::Enter,EKeys::C,EKeys::Enter,EKeys::N,EKeys::RightMouseButton};
    static_assert(UE_ARRAY_COUNT(Keys)==600-576);
    const FKey K=Keys[Stage-576];
    const bool Down=TourFrames==4;
    if(K.IsValid())InputKey(FInputKeyEventArgs::CreateSimulated(K,Down?IE_Pressed:IE_Released,Down?1.f:0.f));
}
bool ACampusGuide::PaperAudit(int Stage) const
{
    using namespace DreamExam;
    const auto* G=Walker->Gear.Get();
    const auto OnFoot=Page==ECampusPage::Walk&&!ExamSheet&&!ExamHand&&!ExamPen&&!ExamPrint&&!bExamDone&&Walker->GetActorEnableCollision()&&G&&G->Active();
    if(Stage==572||Stage==575||Stage==579)return OnFoot;
    if(Stage==599)return OnFoot&&G->Selected==DreamGear::Reed&&G->Ammo[DreamGear::Reed]==9
        &&FMath::IsNearlyEqual(float(GetControlRotation().GetNormalized().Pitch),-14.f,.02f)&&
        FMath::IsNearlyEqual(Walker->Lens->FieldOfView,Zoom,.3f)&&Walker->GetCharacterMovement()->IsMovingOnGround();
    if(Page!=ECampusPage::Exam||!ExamSheet||!ExamHand||!ExamPen||!ExamPrint||!bPaperPrinted||!G||G->Active()||!Walker->GetActorEnableCollision()
        ||ExamQuestions.Num()!=Count||ExamQuestions.Last().Correct!=2)return false;
    switch(Stage)
    {
        case 570:return !bExamDone;
        case 571:return bExamDone&&ExamCorrect==8&&ExamScore==100;
        case 573:return ValidateBank();
        case 574:case 591:return bExamDone&&ExamIndex==2&&ExamCorrect==6&&ExamScore==72&&InitialScore==72;
        case 576:case 580:return !bExamDone&&ExamIndex==0;
        case 577:return ExamWarning>0&&ExamIndex==0&&ExamSelected[0]==INDEX_NONE;
        case 578:return ExamSelected[0]==1&&ExamIndex==0;
        case 581:return ExamIndex==0&&ExamSelected[0]==0;
        case 582:return ExamIndex==0&&ExamSelected[0]==3;
        case 583:return ExamIndex==1;
        case 584:return ExamIndex==1&&ExamWarning>0;
        case 585:return ExamIndex==1&&ExamSelected[1]==0;
        case 586:return ExamIndex==0&&ExamSelected[0]==3;
        case 587:return ExamIndex==1&&ExamSelected[1]==0;
        case 588:return ExamIndex==7;
        case 589:return ExamIndex==7&&ExamSelected[7]==1;
        case 590:return !bExamDone&&ExamIndex==2&&ExamWarning>0;
        case 592:return bExamDone&&ExamIndex==7;
        case 593:return !bExamDone&&RetryQuestions==132&&ExamIndex==2&&ExamSelected[2]<0&&ExamSelected[7]<0&&
            !EditableQuestion(0)&&ExamNeighbour(-1)==INDEX_NONE&&ExamNeighbour(1)==7;
        case 594:return ExamSelected[2]==ExamQuestions[2].Correct;
        case 595:return ExamIndex==7&&ExamNeighbour(1)==INDEX_NONE;
        case 596:return ExamSelected[7]==2;
        case 597:return bExamDone&&InitialScore==72&&ExamScore==100&&ExamCorrect==Count;
        case 598:
            for(const auto& Q:ExamQuestions)if(PreviousStems.Contains(Q.Stem))return false;
            for(int K:ExamSelected)if(K!=INDEX_NONE)return false;
            return PreviousStems.Num()==Count&&!bExamDone&&!RetryQuestions&&!InitialScore;
    }
    return false;
}
