#include "CampusGuide.h"
#include "CampusHud.h"
#include "ExamDesk.h"
#include "Components/StaticMeshComponent.h"
#include "InputKeyEventArgs.h"

// Isolated, opt-in -CampusTour steps. Drive the normal input path, including
// press/release edges and the HUD hit tests. No system cursor or real save access.
namespace CampusFrontTests
{
    using P=ECampusPage;
    using D=DreamMenu::EDialog;
    struct FStep { FKey Input; P Page; int Choice; D Dialog; };
    const FStep* Find(int Stage)
    {
        static const FStep Sequence[]={
            {EKeys::Down,P::Cover,1,D::None}, // 400
            {EKeys::Enter,P::Cover,1,D::ComingSoon}, // 401
            {EKeys::Escape,P::Cover,1,D::None}, // 402
            {EKeys::S,P::Cover,2,D::None}, // 403
            {EKeys::SpaceBar,P::Cover,2,D::ComingSoon}, // 404
            {EKeys::BackSpace,P::Cover,2,D::None}, // 405
            {EKeys::Gamepad_DPad_Down,P::Cover,3,D::None}, // 406
            {EKeys::Gamepad_FaceButton_Bottom,P::Storm,0,D::None}, // 407
            {EKeys::Gamepad_FaceButton_Right,P::Cover,3,D::None}, // 408
            {EKeys::Down,P::Cover,4,D::None}, // 409
            {EKeys::Enter,P::Guide,0,D::None}, // 410
            {EKeys::Down,P::Guide,1,D::None}, // 411
            {EKeys::Right,P::Guide,1,D::None}, // 412
            {EKeys::A,P::Guide,1,D::None}, // 413
            {EKeys::Down,P::Guide,2,D::None}, // 414
            {EKeys::SpaceBar,P::Guide,2,D::None}, // 415
            {EKeys::M,P::Album,0,D::None}, // 416
            {EKeys::Escape,P::Guide,2,D::None}, // 417
            {EKeys::F1,P::Cover,4,D::None}, // 418
            {EKeys::Escape,P::Cover,4,D::Quit}, // 419
            {EKeys::Right,P::Cover,4,D::Quit}, // 420
            {EKeys::Escape,P::Cover,4,D::None}, // 421
            {EKeys::C,P::Film,-1,D::None}, // 422
            {EKeys::Right,P::Film,-1,D::None}, // 423
            {EKeys::Escape,P::Cover,4,D::None}, // 424
            {EKeys::Down,P::Cover,0,D::None}, // 425
            {EKeys::Enter,P::Walk,-1,D::None}, // 426
            {EKeys::Escape,P::Guide,0,D::None}, // 427
            {EKeys::Up,P::Guide,12,D::None}, // 428
            {EKeys::Left,P::Guide,11,D::None}, // 429
            {EKeys::Enter,P::Cover,0,D::None}, // 430
            {EKeys::Up,P::Cover,4,D::None}, // 431
            {EKeys::F1,P::Guide,0,D::None}, // 432
            {EKeys::G,P::Guide,0,D::None}, // 433
            {EKeys::A,P::Guide,0,D::None}, // 434
            {EKeys::B,P::Guide,3,D::None}, // 435
            {EKeys::T,P::Guide,5,D::None}, // 436
            {EKeys::F,P::Guide,6,D::None}, // 437
            {EKeys::Up,P::Guide,5,D::None}, // 438
            {EKeys::Up,P::Guide,4,D::None}, // 439
            {EKeys::Left,P::Guide,4,D::None}, // 440
            {EKeys::F1,P::Cover,4,D::None}, // 441
            {EKeys::M,P::Album,0,D::None}, // 442
            {EKeys::Left,P::Album,5,D::None}, // 443
            {EKeys::Right,P::Album,0,D::None}, // 444
            {EKeys::One,P::Walk,-1,D::None}, // 445
            {EKeys::H,P::Walk,-1,D::None}, // 446
            {EKeys::H,P::Walk,-1,D::None}, // 447
            {EKeys::F1,P::Guide,0,D::None}, // 448
            {EKeys::Escape,P::Walk,-1,D::None}, // 449
            {EKeys::LeftMouseButton,P::Cover,2,D::ComingSoon}, // 450
            {EKeys::LeftMouseButton,P::Cover,2,D::ComingSoon}, // 451
            {EKeys::LeftMouseButton,P::Cover,2,D::None}, // 452
            {EKeys::LeftMouseButton,P::Guide,0,D::None}, // 453
            {EKeys::LeftMouseButton,P::Guide,0,D::None}, // 454
            {EKeys::LeftMouseButton,P::Guide,0,D::None}, // 455
            {EKeys::LeftMouseButton,P::Guide,2,D::None}, // 456
            {EKeys::LeftMouseButton,P::Album,-1,D::None}, // 457
            {EKeys::LeftMouseButton,P::Album,0,D::None}, // 458
            {EKeys::LeftMouseButton,P::Album,0,D::None}, // 459
            {EKeys::LeftMouseButton,P::Guide,8,D::None}, // 460
            {EKeys::LeftMouseButton,P::Cover,4,D::None}, // 461
            {EKeys::LeftMouseButton,P::Walk,-1,D::None}, // 462
            {EKeys::Escape,P::Guide,0,D::None}, // 463
            {EKeys::LeftMouseButton,P::Cover,0,D::None}, // 464
            {EKeys::RightMouseButton,P::Cover,0,D::Quit}, // 465
            {EKeys::LeftMouseButton,P::Cover,0,D::None}, // 466
            {EKeys::RightMouseButton,P::Cover,0,D::Quit}, // 467
            {EKeys::LeftMouseButton,P::Cover,0,D::None}, // 468
        };
        static const FStep FromHome[]={
            {EKeys::F1,P::Guide,0,D::None},       // 480
            {EKeys::Up,P::Guide,12,D::None},
            {EKeys::Left,P::Guide,11,D::None},
            {EKeys::Enter,P::Film,-1,D::None},
            {EKeys::Escape,P::Cover,4,D::None},
            {EKeys::F1,P::Guide,0,D::None},
            {EKeys::LeftMouseButton,P::Walk,-1,D::None},
            {EKeys::Escape,P::Guide,0,D::None}
        };
        if(Stage>=480&&Stage<480+UE_ARRAY_COUNT(FromHome))return &FromHome[Stage-480];
        return Stage>=400&&Stage<400+UE_ARRAY_COUNT(Sequence)?&Sequence[Stage-400]:nullptr;
    }
}

void ACampusGuide::FrontTest(int Stage)
{
    const auto* Event=CampusFrontTests::Find(Stage);
    if(!Event)return;
    const float Dt=GetWorld()->GetDeltaSeconds();
    if(Page==ECampusPage::Walk)Explore(Dt);
    else if(Page==ECampusPage::Film)FrameFilm(Dt);
    else if(Page==ECampusPage::Storm)StormFrame(Dt);
    else MenuInput();
    if(TourFrames==4||TourFrames==6)
    {
        const bool Press=TourFrames==4;
        InputKey(FInputKeyEventArgs::CreateSimulated(Event->Input,Press?IE_Pressed:IE_Released,Press?1.f:0.f));
    }
}

void ACampusHud::TestPointer()
{
    if(!Panel->TourSequence.IsValidIndex(Panel->TourStep))return;
    // In the gear case Tab opens first, then the pointer clicks the row on frame 12.
    const int Stop=Panel->TourSequence[Panel->TourStep];
    if(Panel->TourFrames>(Stop==675?14:Stop==766?23:5))return;
    const float Base=(H-900)*.5f,Menu=FMath::Max(.068f*W,(W-1784)*.66f);
    const float C=W*.5f,Mid=H*.5f,X=C-614,Y=Mid-402;
    switch(Panel->TourSequence[Panel->TourStep])
    {
        case 734: Mx=C;My=Mid;break;
        case 450: Mx=Menu+191;My=Base+502;break;
        case 451: Mx=Menu+191;My=Base+362;break;
        case 452: Mx=C;My=Mid+65;break;
        case 453: Mx=Menu+191;My=Base+673;break;
        case 454: Mx=X+288;My=Y+239;break;
        case 455: Mx=X+510;My=Y+239;break;
        case 456: Mx=X+510;My=Y+419;break;
        case 457: Mx=X+125;My=Y+719;break;
        case 458: Mx=C+526;My=Mid+357;break;
        case 459: Mx=C+194;My=Mid+357;break;
        case 460: Mx=C+535;My=Mid-359;break;
        case 461: Mx=X+1110;My=Y+44;break;
        case 462: Mx=Menu+191;My=Base+362;break;
        case 464: Mx=X+857;My=Y+719;break;
        case 466: Mx=C-112;My=Mid+65;break;
        case 468: Mx=C+112;My=Mid+65;break;
        case 486: Mx=X+610;My=Y+719;break;
        case 675: Mx=C-435;My=Mid-27;break; // Reed
        case 766:
            if(Panel->TourFrames<8)return;
            if(Panel->TourFrames<14){Mx=X+1014;My=Y+509;}
            else {Mx=X+245;My=Y+227;}
            break;
        case 578:case 588:case 593:
        {
            if(!Panel->ExamSheet)return;
            const int Id=Panel->TourSequence[Panel->TourStep];
            const FVector2D Screen=ExamDesk::Project(Panel->ExamSheet->GetRelativeTransform(),W,H,
                Id==578?563.:Id==588?1048.:522.,Id==578?364.:Id==588?146.:695.);
            Mx=Screen.X;My=Screen.Y;break;
        }
        default:return;
    }
    Panel->bPointer=true;
}

bool ACampusGuide::FrontCheck(int Stage) const
{
    const auto* Event=CampusFrontTests::Find(Stage);
    const auto* HUDObject=Cast<ACampusHud>(GetHUD());
    if(!Event||Page!=Event->Page||Dialog!=Event->Dialog)return false;
    if(Event->Choice>=0 && Choice!=Event->Choice)return false;
    if(!HUDObject||!HUDObject->Gate||!HUDObject->Title||!HUDObject->Ink)return false;
    if(Page==ECampusPage::Album&&!HUDObject->Atlas)return false;
    if(Page==ECampusPage::Cover&&HomeChoice!=Choice)return false;
    const bool Menu=Page!=ECampusPage::Film&&Page!=ECampusPage::Walk&&Page!=ECampusPage::Storm;
    if(!bReference&&Menu!=bHideWorld)return false;
    switch(Stage)
    {
        case 412:return RateChoice==1;
        case 413:return RateChoice==0;
        case 415:case 456:return bShowFps;
        case 419:return ConfirmChoice==0;
        case 420:return ConfirmChoice==1;
        case 422:return Clip==0;
        case 423:return Clip==1;
        case 427:case 463:return Previous==ECampusPage::Walk;
        case 433:return Quality==2;
        case 434:case 455:return Quality==1;
        case 435:return !bSound;
        case 436:return TimeOfDay==1;
        case 437:return !bLights;
        case 440:return LookSpeed<.09f;
        case 443:return PageNumber==5;
        case 444:case 459:return PageNumber==0;
        case 446:return bQuiet;
        case 447:return !bQuiet;
        case 454:return Quality==0;
        case 457:return bAlbumFromSettings&&PageNumber*6+Choice==LastStop;
        case 458:return PageNumber==1;
        case 460:return Previous==ECampusPage::Cover;
        case 486:return LastStop==0;
        case 487:return Previous==ECampusPage::Walk;
        default:return true;
    }
}
