#include "CampusGuide.h"
#include "CampusWalker.h"
#include "CampusRooms.h"
#include "DreamGear.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "InputKeyEventArgs.h"
#include "Engine/World.h"

// Exercise the actual keyboard / pointer dispatch, not just component methods.
// Each case is isolated. A visitor's ammo, options and album are never used.
void ACampusGuide::ControlStage(int Stage)
{
    using namespace DreamGear;
    if(Page==ECampusPage::Exam)EndExam();
    const bool Room=Stage==687||Stage==695||Stage==696;
    Visit(Room?2:3);
    if(Room)Walker->Place(CampusRooms::Rooms[0].Local(0.,-3.05,.936),FRotator(-14,0,0));
    else Walker->Place(FVector(-2310,-21140,99.08),FRotator(-3,12,0));
    if(Stage==687)
    {
        // Find a real solid wall in the classroom, with a standing place in front.
        const FVector Floor=Walker->GetActorLocation(),Origin=Floor+FVector(0,0,70);
        FCollisionQueryParams Q(SCENE_QUERY_STAT(ControlWall),false,Walker);
        for(int J=0;J<36;J++)
        {
            const FVector D=FRotator(0,J*10.,0).Vector();
            FHitResult H;
            if(!GetWorld()->LineTraceSingleByChannel(H,Origin,Origin+D*1040.,ECC_Visibility,Q)||FMath::Abs(H.ImpactNormal.Z)>.02)continue;
            const FVector P=H.ImpactPoint+H.ImpactNormal*33.6-FVector(0,0,70);
            if(GetWorld()->OverlapBlockingTestByChannel(P,FQuat::Identity,ECC_Pawn,FCollisionShape::MakeCapsule(28.f,88.91f),Q))continue;
            Walker->Place(P,(-H.ImpactNormal).Rotation());break;
        }
    }
    auto* G=Walker->Gear.Get();
    int Slot=Stage<=675?Empty:Reed;
    if(Stage==677||Stage==697)Slot=Kite;
    if(Stage==679)Slot=Dusk;
    if(Stage==692||Stage==693)Slot=Mist;
    if(Stage==694)Slot=Veil;
    G->Select(Slot,true);
    for(int I=Kite;I<=Dusk;I++)G->Ammo[I]=Item(I).Capacity;
    if(Stage==680||Stage==681)G->Ammo[Reed]=7;
    HintTime=NoticeTime=TravelFade=G->WheelHint=0;
    TestEyeHeight=TestLastEye=TestLowest=float(Walker->Lens->GetComponentLocation().Z);TestJolt=0;
    TestShots=G->RoundsFired;TestThrows=G->Throws;
    TestFan=Running[0]!=0;
}
void ACampusGuide::ControlTick(int Stage,int Frames)
{
    using namespace DreamGear;
    auto* G=Walker->Gear.Get();
    // Two stress cases use fixed substeps. Keep the visual frame rate independent.
    if(Stage>=698)
    {
        if(TourFrames==1)
        {
            if(Stage==699)G->Practice();
            G->Select(Pulse,true);G->Trigger(true,true);G->Trigger(false,false);
            for(int I=0;I<11;I++)G->Update(.02f,this,false,bSound,82,false);
            G->Select(Reed,true);
            if(Stage==698)G->Practice();
            G->Ammo[Reed]=Item(Reed).Capacity;
        }
        for(int K=0;K<3;K++)
        {
            G->Update(.05f,this,false,bSound,82,false);
            if(G->Ammo[Reed]>0)G->Trigger(false,true);
            else if(Frames>35&&Stage==699)G->Reload();
            G->MoveCamera(.05f,FVector2D::ZeroVector,0,false,false);
        }
        return;
    }
    const float Dt=Stage==680?.05f:1.f/60.f;
    if(Page==ECampusPage::Walk)Explore(Dt);
    else if(Page==ECampusPage::Exam)ExamInput();
    if(TourFrames>=4)
    {
        const float H=float(Walker->Lens->GetComponentLocation().Z);
        if(TourFrames>4)TestJolt=FMath::Max(TestJolt,FMath::Abs(H-TestLastEye));
        TestLowest=FMath::Min(TestLowest,H);
        TestLastEye=H;
    }
    auto Key=[&](FKey K,int Start=4,int Stop=0)
    {
        const int End=Stop?Stop:Start+2;
        if(TourFrames==Start||TourFrames==End)
            InputKey(FInputKeyEventArgs::CreateSimulated(K,TourFrames==Start?IE_Pressed:IE_Released,TourFrames==Start?1.f:0.f));
    };
    const FKey Keys[]={EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four};
    if(Stage<674){Key(Keys[Stage-670]);return;}
    switch(Stage)
    {
        case 674:Key(EKeys::Tab);break;
        case 675:Key(EKeys::Tab);Key(EKeys::LeftMouseButton,12,Frames-2);break;
        case 676:Key(EKeys::Tab);Key(EKeys::RightMouseButton,10);break;
        case 677:case 678:Key(EKeys::LeftMouseButton,4,31);break;
        case 679:Key(EKeys::RightMouseButton,4,Frames);break;
        case 680:Key(EKeys::R);break;
        case 681:Key(EKeys::R);Key(EKeys::Two,21);break;
        case 682:Key(EKeys::X);break;
        case 683:Key(EKeys::I,Frames-32);break;
        case 684:Key(EKeys::I);Key(EKeys::LeftMouseButton,24);break;
        case 685:Key(EKeys::N);Key(EKeys::RightMouseButton,8,Frames);Key(EKeys::LeftMouseButton,Frames-6);break;
        case 686:Key(EKeys::N);Key(EKeys::N,14);break;
        case 687:Key(EKeys::RightMouseButton,4,Frames);Key(EKeys::LeftMouseButton,18,37);break;
        case 688:Key(EKeys::LeftControl,4,Frames);break;
        case 689:Key(EKeys::LeftControl,4,29);break;
        case 690:Key(EKeys::LeftControl,4,25);Key(EKeys::V,21);break;
        case 691:Key(EKeys::V);Key(EKeys::V,17);break;
        case 692:Key(EKeys::LeftMouseButton,4,24);Key(EKeys::Tab,18);Key(EKeys::Tab,30);break;
        case 693:Key(EKeys::LeftMouseButton,4,17);break;
        case 694:Key(EKeys::LeftMouseButton);Key(EKeys::LeftMouseButton,27);break;
        case 695:Key(EKeys::LeftControl,4,25);Key(EKeys::E,21);Key(EKeys::Escape,33);break;
        case 696:Key(EKeys::Q);break;
        case 697:Key(EKeys::LeftMouseButton);Key(EKeys::LeftMouseButton,11);break;
    }
}
bool ACampusGuide::ControlAudit(int Stage) const
{
    using namespace DreamGear;
    const auto* G=Walker->Gear.Get();
    const int Shots=G->RoundsFired-TestShots;
    const int Throws=G->Throws-TestThrows;
    const bool Ground=Walker->GetCharacterMovement()->IsMovingOnGround();
    const bool Low=Walker->IsCrouched();
    UE_LOG(LogTemp,Display,TEXT("CONTROL_QA %d page=%d weapon=%d active=%d ammo=%d fired=%d throw=%d aim=%.3f wall=%.2f ground=%d crouch=%d low=%.2f jolt=%.2f"),
        Stage,int(Page),G->Selected,G->Active(),G->Ammo[G->Selected],Shots,Throws,G->Aim,G->Clearance(),Ground,Low,TestEyeHeight-TestLowest,TestJolt);
    if(Stage==690)return bFree&&!Low&&!G->Active()&&G->Selected==Reed&&TestJolt<13.f;
    if(!G->Active()||Page!=ECampusPage::Walk||!G->CheckMeshes()||bFree)return false;
    if(Stage<=673)return G->Selected==Stage-669&&G->StableHold()&&!G->Changing();
    switch(Stage)
    {
        case 674:return G->bWheel;
        case 675:return !G->bWheel&&G->Selected==Reed&&Shots==0&&G->Ammo[Reed]==Item(Reed).Capacity;
        case 676:return !G->bWheel&&G->Aim<.1f;
        case 677:return Shots==1;
        case 678:return Shots>=4&&Shots<=6;
        case 679:return G->Aim>.99f&&G->SightError()<.1f&&Walker->Lens->FieldOfView<28.f;
        case 680:return G->ReloadLeft<=0&&G->Ammo[Reed]==Item(Reed).Capacity;
        case 681:return !G->ReloadLeft&&G->Selected==Rook&&G->Ammo[Reed]==7;
        case 682:return G->Selected==Empty&&!G->Changing();
        case 683:return G->InspectTime()>0;
        case 684:return G->InspectTime()==0&&Shots==1;
        case 685:return G->TargetUp()&&G->Shots==1&&G->Hits==1&&G->Score>0&&G->CountFX(FDreamDebris::TargetHole)==1;
        case 686:return !G->TargetUp()&&!G->Shots;
        case 687:return G->Obstructed()&&G->Aim<.1f&&!Shots;
        case 688:return Low&&TestEyeHeight-TestLowest>38.f&&TestJolt<13.f;
        case 689:return !Low&&TestEyeHeight-TestLowest>36.f&&TestJolt<13.f&&FMath::Abs(TestLastEye-TestEyeHeight)<2.f;
        case 691:return Ground&&G->Selected==Reed;
        case 692:return !Throws&&G->Charge()==0&&!G->bWheel;
        case 693:return Throws==1&&G->CountFX(FDreamDebris::Canister)==1;
        case 694:return !G->IsPhasing()&&Walker->GetActorEnableCollision()&&Ground&&G->Cooldown[Veil]>0;
        case 695:return !Low&&Ground&&!ExamSheet&&G->Selected==Reed&&AtDesk();
        case 696:return (Running[0]!=0)!=TestFan&&AtDesk();
        case 697:return Shots==2;
        case 698:case 699:return Throws==1&&!G->CountFX(FDreamDebris::Canister)&&Shots>=28&&G->Shots==Shots+(Stage==699?1:0)&&
            G->Hits>0&&G->Hits<=G->Shots&&G->CountFX(FDreamDebris::TargetHole)<=16;
    }
    return false;
}
