#include "CampusGuide.h"
#include "CampusWalker.h"
#include "CampusRooms.h"
#include "CampusDoors.h"
#include "ExamDesk.h"
#include "DreamGear.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "InputKeyEventArgs.h"
#include "Engine/World.h"
#include "Engine/Engine.h"
#include "Engine/DamageEvents.h"

// Exercise the actual keyboard / pointer dispatch, not just component methods.
// Each case is isolated. A visitor's ammo, options and album are never used.
void ACampusGuide::ControlStage(int Stage)
{
    using namespace DreamGear;
    if(Page==ECampusPage::Exam)EndExam();
    const bool Room=Stage==687||Stage==695||Stage==696||Stage==700||(Stage>=732&&Stage<=742&&Stage!=736)||
        Stage==747||(Stage>=757&&Stage<=759);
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
    if(Stage==701)Slot=Ward;
    if(Stage>=702&&Stage<=704)Slot=Broom+(Stage-702);
    if(Stage==706)Slot=Veil;
    if(Stage==711)Slot=Sword;
    if(Stage==712)Slot=Racket;
    if(Stage==714)Slot=Swift;
    if(Stage==715)Slot=Empty;
    if(Stage>=716&&Stage<=721)Slot=Broom+(Stage-716)%3;
    if(Stage>=722&&Stage<=724)Slot=Broom+Stage-722;
    if(Stage>=725&&Stage<=729)Slot=Stage==727?Mist:Pulse;
    if(Stage>=742&&Stage<=748)
    {
        constexpr int Kit[]={Torch,Cloak,Empty,Vault,Swift,Veil,Veil};
        Slot=Kit[Stage-742];
        TimeLight(Stage==742?3:2);
        if(bLights==(Stage==742))SwitchLamps();
        Waypoint=0;
        if(Stage==747&&Doors&&Doors->DoorCount())
        {
            // Aim through one leaf, away from the centre seam. Start outside its swing.
            const FVector N=Doors->Inward(0),Base=Doors->Threshold(0);
            Walker->Place(Base-N*93.+FVector::CrossProduct(FVector::UpVector,N)*26.+FVector(0,0,92),N.Rotation());
            if(Doors->IsOpen(0))Doors->Use({FCampusInteraction::Door,Base,0});
            Doors->Update(.55f);
        }
        QAStart=Walker->GetActorLocation();
        if(Stage==748)Walker->TeleportTo(QAStart+FVector(0,0,160),Walker->GetActorRotation(),false,true);
    }
    if(Stage>=757&&Stage<=759)
    {
        Slot=Veil;
        Waypoint=0;
        const auto& First=CampusRooms::Rooms[0];
        // Wen Ying 101. Cross the corridor facade between doorways, then
        // the wall shared with 102 next to the board. No test geometry.
        if(Stage==757)Walker->Place(First.Local(6.05,0.,.92),FRotator(0,-90,0));
        if(Stage==758)Walker->Place(First.Local(4.25,5.,.936),FRotator::ZeroRotator);
        if(Stage==759)Walker->Place(First.Local(4.35,0.,.936),FRotator::ZeroRotator);
        QAStart=Walker->GetActorLocation();
    }
    if(Stage>=749&&Stage<=756)
    {
        constexpr int Kit[]={Mist,Mist,Rook,Sword,Pulse,Empty,Kite,Dusk};
        Slot=Kit[Stage-749];
        Waypoint=0;
        TimeLight(Stage==755?3:2);
        if(Stage<=753)SetControlRotation(FRotator(Stage==753?-32.:Stage==751?-56.:-84.,12,0));
        if(Stage==754||Stage==755)
        {
            Walker->Place(CampusRooms::Rooms[0].Local(1.03,-3.93,.936),FRotator(-42,0,0));
            if(bLights==(Stage==755))SwitchLamps();
        }
    }
    if(Stage>=760&&Stage<=766)
    {
        Waypoint=0;
        TimeLight(2);
        if(Stage==762||Stage==763)Slot=Stage==762?Mist:Pulse;
        if(Stage==764){Slot=Mist;SetControlRotation(FRotator(-86,0,0));}
        if(Stage==765)Slot=Dusk;
    }
    if(Stage==705)
    {
        G->Practice();G->Practice();
        G->Select(Dusk,true);G->Select(Ward,true);G->Select(Empty,true);
        GEngine->ForceGarbageCollection(true);
    }
    G->Select(Slot,true);
    if(Stage>=733&&Stage<=735)
    {
        BeginExam();
        ExamFrame(ExamDesk::SitDuration);
    }
    if(Stage==736)TimeLight(2);
    if(Stage>=737&&Stage<=741&&Doors&&Doors->DoorCount()>0)
    {
        const bool Switch=Stage==737||Stage==738||Stage==741;
        TimeLight(Switch?3:2);
        if(!bLights)SwitchLamps();
        Doors->SetLights(true);
        const FVector N=Doors->Inward(0),Base=Doors->Threshold(0);
        if(Switch)
        {
            const FVector D=Doors->LightSwitch(0);
            FVector P=D+N*62.;
            P.Z=Base.Z+92;
            Walker->Place(P,(D-P-FVector(0,0,70)).Rotation());
        }
        else Walker->Place(Base-N*93.+FVector(0,0,92),FRotator(-8,N.Rotation().Yaw,0));
    }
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
    if(Stage==698||Stage==699)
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
    // Advance after release faster in the two endpoint checks so that the
    // usual short control stage captures the burst even with a high lob.
    const float Dt=Stage==680||((Stage==727||Stage==728)&&TourFrames>19)?.05f:1.f/60.f;
    if(Page==ECampusPage::Walk)Explore(Dt);
    else if(Page==ECampusPage::Exam)ExamInput();
    else MenuInput();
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
        case 688:Key(EKeys::C);break;
        case 689:Key(EKeys::C);Key(EKeys::C,28);break;
        case 690:Key(EKeys::C);Key(EKeys::V,21);break;
        case 691:Key(EKeys::V);Key(EKeys::V,17);break;
        case 692:Key(EKeys::LeftMouseButton,4,24);Key(EKeys::Tab,18);Key(EKeys::Tab,30);break;
        case 693:Key(EKeys::LeftMouseButton,4,17);break;
        case 694:Key(EKeys::LeftMouseButton);Key(EKeys::LeftMouseButton,27);break;
        case 695:Key(EKeys::C);Key(EKeys::E,21);Key(EKeys::Escape,33);Key(EKeys::C,43);break;
        case 696:Key(EKeys::Q);break;
        case 697:Key(EKeys::LeftMouseButton);Key(EKeys::LeftMouseButton,11);break;
        case 700:Key(EKeys::Z);break;
        case 701:Key(EKeys::LeftMouseButton);Key(EKeys::LeftMouseButton,26);break;
        case 702:case 703:case 704:Key(EKeys::LeftMouseButton,Frames-FMath::RoundToInt(Item(G->Selected).Interval*26));break;
        case 705:Key(EKeys::N,10);Key(EKeys::M,17);Key(EKeys::M,29);Key(EKeys::N,38);break;
        case 706:
            if(TourFrames==3){G->CastRune(Ward);G->CastRune(Swift);G->CastRune(Vault);G->CastRune(Veil);}
            break;
        case 707:Key(EKeys::M);break;
        case 708:Key(EKeys::M);Key(EKeys::M,22);break;
        case 709:if(TourFrames==3)Walker->TakeDamage(42.f,FDamageEvent(),this,nullptr);break;
        case 710:Key(EKeys::C);Key(EKeys::Z,14);Key(EKeys::C,32);Key(EKeys::C,46);break;
        case 711:Key(EKeys::Tab);Key(EKeys::Two,11);Key(EKeys::Tab,20);Key(EKeys::X,23);Key(EKeys::Two,40);break;
        case 712:Key(EKeys::Tab);Key(EKeys::MouseScrollDown,15);break;
        case 713:Key(EKeys::M);Key(EKeys::Right,11);Key(EKeys::Enter,18);break;
        case 714:
            if(TourFrames==2)
            {
                G->CastRune(Ward);G->CastRune(Swift);G->CastRune(Vault);
                for(int I=0;I<81;I++)G->Update(.1f,this,false,bSound,82,false);
            }
            break;
        case 715:Key(EKeys::M);Key(EKeys::Left,12);Key(EKeys::Left,18);Key(EKeys::Left,24);Key(EKeys::Left,30);Key(EKeys::Left,36);Key(EKeys::Down,44);break;
        case 719:case 720:case 721:Key(EKeys::N,5);Key(EKeys::LeftMouseButton,14);break;
        case 722:case 723:case 724:
            Key(EKeys::N,5);
            Key(EKeys::RightMouseButton,Frames-(Stage==722?29:Stage==723?22:37));
            break;
        case 725:case 726:Key(Stage==725?EKeys::LeftMouseButton:EKeys::RightMouseButton,5,Frames);break;
        case 727:case 728:Key(Stage==727?EKeys::LeftMouseButton:EKeys::RightMouseButton,5,16);break;
        case 729:Key(EKeys::RightMouseButton,5,18);Key(EKeys::Tab,14);Key(EKeys::Tab,24);break;
        case 730:Key(EKeys::MouseScrollDown);break;
        case 731:Key(EKeys::MouseScrollUp);Key(EKeys::MouseScrollUp,9);break;
        case 732:Key(EKeys::E);Key(EKeys::A,26);Key(EKeys::D,60);break;
        case 733:Key(EKeys::E,Frames-20);Key(EKeys::A,Frames-12);break;
        case 734:Key(EKeys::LeftMouseButton);Key(EKeys::B,55);break;
        case 735:Key(EKeys::Escape,10);break;
        case 736:Key(EKeys::T);break;
        case 737:case 738:case 741:
            Key(EKeys::E);
            if(Stage==738)Key(EKeys::E,12);
            if(Stage!=741&&TourFrames==17)
                Walker->Place(CampusRooms::Rooms[0].Local(0.,-3.05,.936),FRotator(-6,0,0));
            break;
        case 739:case 740:
            if(Doors&&Doors->DoorCount()>0&&(TourFrames!=4||Doors->IsOpen(0)==(Stage==739)))Key(EKeys::E);
            break;
        case 742:
            Key(EKeys::LeftMouseButton);
            Key(EKeys::L,13);Key(EKeys::L,24);
            if(TourFrames==10&&G->TorchOn())Waypoint=1;
            if(TourFrames==19&&Waypoint==1&&!G->TorchOn())Waypoint=2;
            break;
        case 743:
            Key(EKeys::LeftMouseButton);Key(EKeys::LeftMouseButton,24);
            if(TourFrames==15&&G->IsInvisible()&&Walker->GetMesh()->bHiddenInGame)
            {
                G->Select(Kite,true);
                // Let both the cloak and cooldown expire during a weapon swap.
                for(int J=0;J<143;++J)G->Update(.1f,this,false,bSound,82,false);
                if(!G->IsInvisible()&&!Walker->GetMesh()->bHiddenInGame&&G->ContactOK())Waypoint=1;
                G->Select(Cloak,true);
            }
            break;
        case 744:
        {
            const auto* Move=Walker->GetCharacterMovement();
            Key(EKeys::LeftShift,8,18);Key(EKeys::SpaceBar,9,13);
            if(TourFrames==6&&Move->MaxWalkSpeed==340.f&&Move->JumpZVelocity==385.f)Waypoint=1;
            if(Waypoint==1&&Move->IsFalling()&&Move->MaxWalkSpeed==660.f)Waypoint=2;
            if(Waypoint==2&&Walker->GetActorLocation().Z>QAStart.Z+45.)Waypoint=3;
            break;
        }
        case 745:
        {
            Key(EKeys::LeftMouseButton);Key(EKeys::SpaceBar,10,14);
            const auto* Move=Walker->GetCharacterMovement();
            if(Waypoint==0&&Move->IsFalling()&&Move->JumpZVelocity>1450.f&&
                Walker->GetActorLocation().Z>QAStart.Z+800.&&G->Remaining[Vault]>0)
            {
                // Force only the timer across zero. Gravity and contact run in the world.
                G->Remaining[Vault]=.005f;
                Waypoint=1;
            }
            const FDamageEvent Fall(UCampusFallDamage::StaticClass());
            if(Waypoint==1&&Move->IsFalling()&&Move->Velocity.Z<-90.&&G->Remaining[Vault]==0&&G->ProtectsLanding())
            {
                if(Walker->TakeDamage(31.f,Fall,this,nullptr)==0.f&&
                    Walker->TakeDamage(4.f,FDamageEvent(),this,nullptr)>0.f)Waypoint=2;
            }
            if(Waypoint==2&&Move->IsMovingOnGround()&&!G->ProtectsLanding()&&Walker->TakeDamage(3.f,Fall,this,nullptr)>0.f)
                Waypoint=3;
            break;
        }
        case 746:
            Key(EKeys::LeftMouseButton);
            Key(EKeys::W,11,Frames-3);Key(EKeys::LeftShift,11,Frames-3);
            if(TourFrames==9&&Walker->GetCharacterMovement()->MaxWalkSpeed>700.f)Waypoint=1;
            if(Waypoint==1&&Walker->GetVelocity().Size2D()>1200.)Waypoint=2;
            break;
        case 747:
        {
            Key(EKeys::W,4,46);
            Key(EKeys::LeftMouseButton,35);Key(EKeys::LeftMouseButton,52);
            if(!Doors||!Doors->DoorCount()||Doors->IsOpen(0)||!Walker->GetActorEnableCollision())break;
            const double Offset=FVector::DotProduct(Walker->GetActorLocation()-Doors->Threshold(0),Doors->Inward(0));
            if(Waypoint==0&&!G->IsPhasing()&&Offset>-40.&&Offset<-28.)Waypoint=1;
            if(Waypoint==1&&G->IsPhasing()&&Offset>28.)Waypoint=2;
            break;
        }
        case 748:
            Key(EKeys::LeftMouseButton);
            if(G->IsPhasing()&&Walker->GetCharacterMovement()->IsFalling()&&Walker->GetVelocity().Z<-120.
                &&Walker->GetActorEnableCollision())Waypoint=1;
            break;
        case 757:case 758:
        {
            Key(EKeys::W,4,53);
            Key(EKeys::LeftMouseButton,43);Key(EKeys::LeftMouseButton,60);
            const FVector Direction=Stage==757?FVector(0,-1,0):FVector::ForwardVector;
            const double Travel=(Walker->GetActorLocation()-QAStart).Dot(Direction);
            // The same continuous movement must first be blocked, then pass.
            if(TourFrames==42&&!G->IsPhasing())
            {
                TestWallContact=Travel;
                FHitResult Face;
                const auto P=Walker->GetActorLocation();
                // Measure the actual blocking surface, including the facade's relief.
                if(Travel>1.&&GetWorld()->LineTraceSingleByChannel(Face,P,P+Direction*54.,ECC_Pawn,
                    FCollisionQueryParams(SCENE_QUERY_STAT(WallContact),false,Walker))&&
                    Face.ImpactNormal.Dot(Direction)<-.9&&FMath::Abs(Walker->GetVelocity().Dot(Direction))<25.)Waypoint=1;
            }
            if(Waypoint==1&&G->IsPhasing()&&Travel-TestWallContact>56.&&Walker->GetActorEnableCollision())Waypoint=2;
            break;
        }
        case 759:
        {
            if(TourFrames==3)G->CastRune(Vault);
            Key(EKeys::LeftMouseButton);Key(EKeys::SpaceBar,10,14);
            const double Height=Walker->GetActorLocation().Z-QAStart.Z;
            const auto* Move=Walker->GetCharacterMovement();
            if(Height>195.||!Walker->GetActorEnableCollision())Waypoint=-1;
            if(Waypoint==0&&G->IsPhasing()&&Move->IsFalling()&&Move->Velocity.Z>1100.)Waypoint=1;
            if(Waypoint==1&&Height>116.&&Move->Velocity.Z<=0.)Waypoint=2;
            break;
        }
        case 749:case 750:
            // Throw at our feet, let the plume expand, then walk out of its range.
            if(TourFrames==8)
            {
                G->Trigger(true,true);G->Trigger(false,false);
                for(int J=0;J<37;++J)G->Update(.1f,this,false,bSound,82,false);
                if(G->CountFX(FDreamDebris::Fog)>0&&G->SmokeBlind==.98f)Waypoint=1;
                Walker->Place(Walker->GetActorLocation()-FVector(1300,0,0),FRotator(-4.,0,0));
            }
            if(Stage==750&&TourFrames==9&&Waypoint==1)
            {
                for(int J=0;J<50;++J)G->Update(.1f,this,false,bSound,82,false);
                if(FMath::IsNearlyEqual(G->SmokeBlind,.49f,.003f))Waypoint=2;
                for(int J=0;J<50;++J)G->Update(.1f,this,false,bSound,82,false);
                if(Waypoint==2&&G->SmokeBlind<.0001f)Waypoint=3;
            }
            break;
        case 751:Key(EKeys::LeftMouseButton,11);break;
        case 752:
            Key(EKeys::RightMouseButton,7);
            if(G->HeavySwing()&&G->CanSprint()&&G->SpeedFactor()>.99f)Waypoint=1;
            break;
        case 753:
            if(TourFrames==Frames-16)
            {
                G->Trigger(true,true);G->Trigger(false,false);
                for(int J=0;J<18;++J)G->Update(.1f,this,false,bSound,82,false);
            }
            break;
        case 755:Key(EKeys::L);break;
        case 756:
            Key(EKeys::RightMouseButton,4,39);
            if(TourFrames==36&&G->ThroughScope()&&Walker->Lens->FieldOfView<13.f)Waypoint=1;
            break;
        case 760:case 761:
            Key(EKeys::Escape);Key(EKeys::MouseScrollDown,9);
            if(TourFrames==13&&Page==ECampusPage::Guide&&Choice==0)Waypoint=1;
            Key(EKeys::F,16);Key(EKeys::Down,20);
            if(Stage==760)break;
            Key(EKeys::Enter,24);Key(EKeys::E,28);Key(EKeys::Enter,32);Key(EKeys::L,36);
            if(TourFrames==41&&Waypoint==1&&bBindings&&!bListening)
            {
                CustomKeys.Reset();LoadBook();
                if(KeyFor(EKeys::E)==EKeys::L&&KeyFor(EKeys::L)==EKeys::E)Waypoint=2;
            }
            Key(EKeys::Escape,44);Key(EKeys::Escape,48);Key(EKeys::E,52);
            if(TourFrames==57)
            {
                if(Waypoint==2&&G->TorchOn())Waypoint=3;
                CustomKeys.Reset();SaveBook();
            }
            break;
        case 762:case 763:
            Key(Stage==762?EKeys::LeftMouseButton:EKeys::RightMouseButton,4,Frames);
            if(TourFrames==10){TestThrowRange.X=G->ForecastRange();Waypoint=1;}
            if(TourFrames==34&&Waypoint==1&&G->ForecastRange()>TestThrowRange.X*1.6)
                {TestThrowRange.Y=G->ForecastRange();Waypoint=2;}
            if(TourFrames==67&&Waypoint==2&&G->ForecastRange()>TestThrowRange.Y*1.35)
                {TestThrowRange.Z=G->ForecastRange();Waypoint=3;}
            break;
        case 764:
            if(TourFrames==8)
            {
                const FVector P=Walker->GetActorLocation();
                G->Trigger(true,true);G->Trigger(false,false);
                for(int J=0;J<39;++J)G->Update(.1f,this,false,bSound,82,false);
                Walker->Place(P-FVector(420,0,0),FRotator::ZeroRotator);
                for(int J=0;J<112;++J)G->Update(.1f,this,false,bSound,82,false);
                if(G->SmokeBlind==.98f&&G->CountFX(FDreamDebris::Fog)>=28)Waypoint=1;
            }
            break;
        case 765:
            Key(EKeys::RightMouseButton,4,25);
            if(TourFrames==23&&G->ThroughScope()){G->Select(Sword,true);Waypoint=1;}
            break;
        case 766:
            Key(EKeys::Escape);Key(EKeys::LeftMouseButton,11);
            Key(EKeys::Q,16);Key(EKeys::LeftMouseButton,21);Key(EKeys::J,26);
            if(TourFrames==32&&bBindings&&BindingGroup==2&&!bListening&&KeyFor(EKeys::LeftMouseButton)==EKeys::J)Waypoint=1;
            Key(EKeys::Delete,35);Key(EKeys::Enter,40);
            if(TourFrames==45&&Waypoint==1&&CustomKeys.IsEmpty()&&!bConfirmDefaults)Waypoint=2;
            break;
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
    if(Stage>=732&&Stage<=734)
    {
        if(Page!=ECampusPage::Exam||!ExamCover||!ExamSheet||G->Active()||!bCoverPrinted)return false;
        if(Stage==732)return Study==EStudyPhase::Closed&&ExamQuestions.IsEmpty()&&ExamSelected[0]==INDEX_NONE;
        if(ExamQuestions.Num()!=DreamExam::Count||ExamQuestions.Last().Correct!=2||!bPaperPrinted)return false;
        if(Stage==733)return Study==EStudyPhase::Opening&&ExamSelected[0]==INDEX_NONE;
        return Study==EStudyPhase::Writing&&ExamSelected[0]==1;
    }
    if(Stage==690)return bFree&&!Low&&!G->Active()&&G->Selected==Reed&&TestJolt<13.f;
    if(Stage==707)return Page==ECampusPage::Album&&bMapMode&&bHideWorld&&!G->Active();
    if(Stage==715)return Page==ECampusPage::Album&&bMapMode&&Choice==19;
    if(Stage==760)return Page==ECampusPage::Guide&&Choice==7&&!bBindings&&Waypoint==1;
    if(Stage==766)return Page==ECampusPage::Guide&&bBindings&&BindingGroup==2&&Waypoint==2;
    if((Stage>=742&&Stage<=748)||(Stage>=757&&Stage<=759))
        UE_LOG(LogTemp,Display,TEXT("MOTION_QA %d checkpoint=%d delta=%s torch=%d cloak=%d vault=%d phase=%d hp=%.1f"),
            Stage,Waypoint,*(Walker->GetActorLocation()-QAStart).ToString(),int(G->TorchOn()),int(G->IsInvisible()),
            int(G->ProtectsLanding()),int(G->IsPhasing()),G->Health);
    if(!G->Active()||Page!=ECampusPage::Walk||!G->CheckMeshes()||bFree)return false;
    if(Stage<=673)return G->Selected==Stage-669&&G->StableHold()&&!G->Changing();
    switch(Stage)
    {
        case 674:return G->bWheel;
        case 675:return !G->bWheel&&G->Selected==Reed&&Shots==0&&G->Ammo[Reed]==Item(Reed).Capacity;
        case 676:return !G->bWheel&&G->Aim<.1f;
        case 677:return Shots==1;
        case 678:return Shots>=4&&Shots<=6;
        case 679:return G->ThroughScope()&&G->SightError()<.1f&&FMath::IsNearlyEqual(
            FMath::Tan(FMath::DegreesToRadians(Zoom*.5f))/FMath::Tan(FMath::DegreesToRadians(Walker->Lens->FieldOfView*.5f)),8.f,.015f);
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
        case 700:return Ground&&Walker->IsProne()&&TestEyeHeight-TestLastEye>94.f&&TestJolt<13.f;
        case 701:return G->Remaining[Ward]>0&&G->Energy==2;
        case 702:case 703:case 704:return G->Selected==Broom+(Stage-702)&&G->MeleeSwing>0&&!G->HeavySwing()&&G->StableHold();
        case 705:return G->Selected==Reed&&G->TargetUp()&&G->StableHold();
        case 706:return G->Energy==0&&G->Remaining[Ward]>0&&G->Remaining[Swift]>0&&G->Remaining[Vault]>0&&!G->IsPhasing();
        case 708:return !bHideWorld&&G->Selected==Reed;
        case 709:return G->Health>57.f&&G->Health<60.f;
        case 710:return Ground&&!Low&&!Walker->IsProne()&&TestEyeHeight-TestLowest>93.f&&FMath::Abs(TestLastEye-TestEyeHeight)<2.f&&TestJolt<13.f;
        case 711:return G->Quick[1]==Sword&&G->Selected==Sword&&!G->Changing();
        case 712:return G->bWheel&&G->WheelIndex==Racket;
        case 713:return LastStop==13&&!bMapMode;
        case 714:return G->Energy==1&&G->Recharge<2.f;
        case 716:case 717:case 718:return G->Selected==Broom+(Stage-716)&&G->StableHold()&&G->MeleeSwing==0;
        case 719:case 720:case 721:return G->Selected==Broom+(Stage-719)&&G->StableHold()&&G->TargetUp()&&
            !Shots&&G->Shots==1&&G->Hits==1&&G->Score>0&&G->MeleeSwing==0;
        case 722:case 723:case 724:return G->HeavySwing()&&G->Selected==Broom+(Stage-722)&&G->StableHold()&&
            !Shots&&G->Shots==1&&G->Hits==1&&G->Score>0;
        case 725:case 726:return G->Charge()>0&&G->ForecastVisible()&&!Throws&&G->HighToss()==(Stage==726)&&
            (Stage==725?G->ForecastHeight()<32.f:G->ForecastHeight()>105.f);
        case 727:case 728:return Throws==1&&!G->CountFX(FDreamDebris::Canister)&&!G->ForecastVisible()&&G->ForecastError()<1.;
        case 729:return !Throws&&!G->bWheel&&!G->ForecastVisible()&&G->Charge()==0;
        case 730:case 731:return Zoom==82.f&&FMath::IsNearlyEqual(Walker->Lens->FieldOfView,82.f,.1f)&&
            G->Selected==Reed&&!G->Changing();
        case 735:return Study==EStudyPhase::Away&&!ExamCover&&!ExamSheet&&AtDesk()&&Zoom==82.f;
        case 736:return TimeOfDay==3;
        case 737:case 738:case 741:return TimeOfDay==3&&bLights&&Doors&&Doors->DoorCount()>0&&Doors->LastUseWasLight()&&
            Doors->LitAt(CampusRooms::Rooms[0].Local(0,0,1))==(Stage==738)&&Doors->LitAt(CampusRooms::Rooms[1].Local(0,0,1));
        case 739:case 740:
        {
            if(!Doors||Doors->DoorCount()==0||Doors->IsOpen(0)!=(Stage==740))return false;
            const FVector Base=Doors->Threshold(0)+FVector(4,0,108),N=Doors->Inward(0);
            const FCollisionQueryParams Query(SCENE_QUERY_STAT(DoorPassage),false,Walker);
            return GetWorld()->LineTraceTestByChannel(Base-N*70,Base+N*70,ECC_Pawn,Query)==(Stage==739);
        }
        case 742:
        {
            const auto* Light=Walker->FindComponentByClass<USpotLightComponent>();
            return Waypoint==2&&G->Selected==Torch&&G->StableHold()&&G->TorchOn()&&TimeOfDay==3&&!bLights&&
                Light&&Light->IsVisible()&&Light->Intensity>0&&Light->GetForwardVector().Dot(GetControlRotation().Vector())>.99;
        }
        case 743:
        {
            if(Waypoint!=1||G->Selected!=Cloak||!G->IsInvisible()||!Walker->GetMesh()->bHiddenInGame||G->Energy!=2)return false;
            TInlineComponentArray<UStaticMeshComponent*> Parts(Walker.Get());
            const auto* Glove=DreamGear::Mesh(TEXT("CharmGlove"));
            const auto* Paper=DreamGear::Mesh(Item(Cloak).Mesh);
            if(!Glove||!Paper)return false;
            bool HiddenHand=false,VisiblePaper=false;
            for(const auto* Part:Parts)
            {
                if(Part->GetStaticMesh()==Glove&&Part->bHiddenInGame)HiddenHand=true;
                if(Part->IsVisible()&&!Part->bHiddenInGame&&Part->GetStaticMesh()==Paper)VisiblePaper=true;
            }
            return HiddenHand&&VisiblePaper;
        }
        case 744:return Waypoint==3&&Ground&&Walker->GetCharacterMovement()->MaxWalkSpeed==340.f;
        case 745:return Waypoint==3&&Ground&&G->Health>=93.f&&G->Health<94.f&&!G->ProtectsLanding()&&
            Walker->GetCharacterMovement()->JumpZVelocity==385.f;
        case 746:return Waypoint==2&&Ground&&G->Remaining[Swift]>0&&G->SpeedFactor()>2.f&&
            FVector::Dist2D(QAStart,Walker->GetActorLocation())>300.;
        case 747:
        {
            if(Waypoint!=2||!Doors||!Doors->DoorCount()||Doors->IsOpen(0)||G->IsPhasing()||!Ground||
                !Walker->GetActorEnableCollision()||G->Cooldown[Veil]<=0)return false;
            const FVector N=Doors->Inward(0),Here=Walker->GetActorLocation();
            const FCollisionQueryParams Q(SCENE_QUERY_STAT(ClosedDoorPass),false,Walker);
            return (Here-Doors->Threshold(0)).Dot(N)>28.&&
                GetWorld()->LineTraceTestByChannel(QAStart,QAStart+N*160.,ECC_Pawn,Q)&&
                !GetWorld()->OverlapBlockingTestByChannel(Here,FQuat::Identity,ECC_Pawn,FCollisionShape::MakeCapsule(28.f,89.f),Q);
        }
        case 748:return Waypoint==1&&Ground&&G->IsPhasing()&&Walker->GetActorEnableCollision()&&
            TestEyeHeight-TestLowest>130.f&&FMath::Abs(Walker->GetActorLocation().Z-QAStart.Z)<12.;
        case 757:case 758:
        {
            const FVector Here=Walker->GetActorLocation();
            if(Waypoint!=2||!Ground||G->IsPhasing()||G->Cooldown[Veil]<=0||!Walker->GetActorEnableCollision()
                ||FMath::Abs(Here.Z-QAStart.Z)>4.||FVector::Dist2D(Here,QAStart)>260.)return false;
            const FCollisionQueryParams Q(SCENE_QUERY_STAT(CampusWallPass),false,Walker);
            const FVector Height(0,0,42);
            const int Room=CampusRooms::Find(Here);
            if(Room==INDEX_NONE||CampusRooms::Rooms[Room].Building!=0||
                CampusRooms::Rooms[Room].Number!=(Stage==757?101:102))return false;
            // Both the upper and lower portions of the wall still block rays.
            return GetWorld()->LineTraceTestByChannel(QAStart+Height,Here+Height,ECC_Pawn,Q)&&
                GetWorld()->LineTraceTestByChannel(QAStart-Height,Here-Height,ECC_Pawn,Q)&&
                !GetWorld()->OverlapBlockingTestByChannel(Here,FQuat::Identity,ECC_Pawn,FCollisionShape::MakeCapsule(28.f,89.f),Q);
        }
        case 759:return Waypoint==2&&Ground&&G->IsPhasing()&&G->ProtectsLanding()&&G->Health==100.f&&
            FVector::Dist(Walker->GetActorLocation(),QAStart)<4.;
        case 749:return Throws==1&&Waypoint==1&&G->SmokeBlind>.7f&&G->SmokeBlind<.98f;
        case 750:return Throws==1&&Waypoint==3&&G->SmokeBlind==0;
        case 751:return Shots==1&&G->CountFX(FDreamDebris::Mark)>0&&G->SmokeBlind==0;
        case 752:return Waypoint==1&&G->CountFX(FDreamDebris::Slash)>0;
        case 753:return Throws==1&&G->CountFX(FDreamDebris::Scorch)>0&&G->CountFX(FDreamDebris::Wave)>0;
        case 754:return FindInteraction().Kind==FCampusInteraction::Desk;
        case 755:return G->TorchOn()&&G->Selected==Kite&&G->StableHold();
        case 756:return Waypoint==1&&!G->ThroughScope()&&G->ContactOK()&&Walker->Lens->FieldOfView>81.f;
        case 761:return Waypoint==3&&CustomKeys.IsEmpty()&&G->TorchOn();
        case 762:case 763:return Waypoint==3&&G->ForecastVisible()&&G->HighToss()==(Stage==763);
        case 764:return Waypoint==1&&G->SmokeBlind==.98f;
        case 765:
        {
            if(Waypoint!=1||G->Selected!=Sword||!G->StableHold())return false;
            TInlineComponentArray<UStaticMeshComponent*> Parts(Walker.Get());
            const auto* Glove=DreamGear::Mesh(TEXT("MeleeGlove"));
            for(const auto* Part:Parts)if(Part->GetStaticMesh()==Glove&&Part->IsVisible()&&!Part->bHiddenInGame)return true;
            return false;
        }
    }
    return false;
}
