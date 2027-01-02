#include "CampusGuide.h"
#include "CampusBag.h"
#include "CampusHud.h"
#include "DreamBook.h"
#include "CampusWalker.h"
#include "CampusRooms.h"
#include "CampusDoors.h"
#include "ExamDesk.h"
#include "DreamGear.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "InputKeyEventArgs.h"
#include "Engine/World.h"
#include "Engine/Engine.h"
#include "Engine/DamageEvents.h"
#include "Engine/PointLight.h"

// Exercise the actual keyboard / pointer dispatch, not just component methods.
// Each case is isolated. A visitor's ammo, options and album are never used.
void ACampusGuide::ControlStage(int Stage)
{
    using namespace DreamGear;
    if(Page==ECampusPage::Exam)EndExam();
    const bool Room=Stage==687||Stage==695||Stage==696||Stage==700||(Stage>=732&&Stage<=742&&Stage!=736)||
        Stage==747||(Stage>=757&&Stage<=759)||Stage==768||Stage==770||Stage==834;
    Visit(Room?2:3);
    if(Room)Walker->Place(CampusRooms::Rooms[0].Local(0.,-3.05,.936),FRotator(-14,0,0));
    else Walker->Place(FVector(-2310,-21140,99.08),FRotator(-3,12,0));
    if(Stage==687||Stage==770)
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
            FRotator Look=(-H.ImpactNormal).Rotation();
            if(Stage==770)Look.Yaw-=90.;
            Walker->Place(P,Look);break;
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
            // Aim off-centre through the metal panel. Start outside its swing.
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
        if(Stage==758)
        {
            // The new full-width front door crosses the old starting capsule
            // when open. Close it from the aisle before testing the partition.
            if(Doors&&Doors->DoorCount()>1&&Doors->IsOpen(1))
            {
                Doors->Use({FCampusInteraction::Door,Doors->Threshold(1),1});
                Doors->Update(.55f);
            }
            Walker->Place(First.Local(4.25,5.,.936),FRotator::ZeroRotator);
        }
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
    if(Stage>=767&&Stage<=771)
    {
        QAStart=Walker->GetActorLocation();
        Waypoint=0;
        TimeLight(2);
    }
    if(Stage>=828&&Stage<=831)
    {
        Slot=Rook;
        Waypoint=0;
        TimeLight(2);
        if(Stage==829)SetControlRotation(FRotator(-56,12,0));
    }
    if(Stage>=772&&Stage<=776)
    {
        // Restore local overrides even when the master switch already has the
        // requested state. Stage 854 only turns off this classroom's circuit.
        Waypoint=0;
        Slot=Stage==774||Stage==775?NightSight:Sword;
        Walker->Place(CampusRooms::Rooms[0].Local(0.,-3.05,.936),FRotator(-7,0,0));
        TimeLight(Stage==776?2:3);
        if(bLights==(Stage!=776))SwitchLamps();
        if(Doors)Doors->SetLights(bLights);
        bHallDirty=true;
    }
    if(Stage>=832&&Stage<=835)
    {
        Slot=Racket;
        Waypoint=0;
        if(Stage==834&&Doors&&Doors->DoorCount())
        {
            const FVector N=Doors->Inward(0),Side=FVector::CrossProduct(FVector::UpVector,N);
            if(Doors->IsOpen(0))Doors->Use({FCampusInteraction::Door,Doors->Threshold(0),0});
            Doors->Update(.55f);
            Walker->Place(Doors->Threshold(0)-N*62.-Side*26.+FVector(0,0,92),N.Rotation());
        }
        QAStart=Walker->GetActorLocation();
    }
    if(Stage>=836&&Stage<=839)
    {
        Slot=Broom;
        Waypoint=0;
        TimeLight(Stage==838?3:2);
        SetControlRotation(FRotator(Stage==838?0.:-52.,0.,0.));
        if(Stage==839&&Doors&&Doors->DoorCount())
        {
            if(Doors->IsOpen(0))Doors->Use({FCampusInteraction::Door,Doors->Threshold(0),0});
            Doors->Update(.55f);
        }
    }
    if(Stage>=840&&Stage<=854)
    {
        // Identical camera placements isolate each of the contributions.
        TimeLight(Stage==848?2:3);
        const bool Lit=Stage==841||Stage==851||Stage>=853;
        if(Lit!=bLights)SwitchLamps();
        if(Doors)Doors->SetLights(Lit);
        bHallDirty=true;
        Slot=Stage>=847&&Stage<=850?Mist:Empty;
        if(Slot==Mist)SetControlRotation(FRotator(-86,0,0));
        else if(Stage>=853&&Doors&&Doors->DoorCount())
        {
            if(!Doors->IsOpen(0))Doors->Use({FCampusInteraction::Door,Doors->Threshold(0),0});
            Doors->Update(.55f);
            if(Stage==854)Doors->Use({FCampusInteraction::Light,Doors->LightSwitch(0),0});
            const FVector N=Doors->Inward(0);
            Walker->Place(Doors->Threshold(0)-N*94.+FVector(0,0,92),N.Rotation());
        }
        else if(Stage==845)
        {
            const auto& R=CampusRooms::Readings[0];
            Walker->Place(FVector(R.North*100.-R.Depth*32,R.East*100.,R.Floor*100.+94),FRotator(-8,0,0));
        }
        else if(Stage==846)
            Walker->Place(FVector(19040.+3.5*444,-23295.,106),FRotator(-5,90,0));
        else Walker->Place(CampusRooms::Rooms[0].Local(0.,-3.05,.936),FRotator(-7,0,0));
        Waypoint=0;
    }
    if(Stage==705)
    {
        G->Practice();G->Practice();
        G->Select(Dusk,true);G->Select(Ward,true);G->Select(Empty,true);
        GEngine->ForceGarbageCollection(true);
    }
    if(Stage>=873&&Stage<=884)
    {
        Waypoint=0;
        G->AssignQuick(0,Kite);G->AssignQuick(1,Rook);G->AssignQuick(2,Reed);
        TimeLight(2);
        Slot=Empty;
        if(Stage==873)Slot=EnergyCharm;
        if(Stage==874)Slot=NightSight;
        if(Stage==875){G->Health=11;G->Stock[Noodles]=2;}
        if(Stage==876){G->Energy=0;Slot=EnergyCharm;}
        if(Stage==877){G->AssignQuick(1,EnergyCharm);G->Stock[EnergyCharm]=0;Slot=Kite;}
        if(Stage==878)Slot=Coke;
        if(Stage>=879&&Stage<=882)
        {
            G->Energy=1;G->Stock[Ward]=1;
            BeginBooks();
            Walker->Place(FVector(-2310,-21140,99.08),FRotator(-3,12,0));
        }
        if(Stage==883)Slot=Pepsi;
    }
    if(Stage>=912&&Stage<=923)
    {
        Slot=Empty;Waypoint=0;
        TimeLight(2);
        G->AssignQuick(0,Kite);G->AssignQuick(1,Rook);G->AssignQuick(2,Reed);
        if(Stage==917||Stage==919||Stage==921||Stage==923)G->ClearPack();
        if(Stage==918)G->MoveCell(Sword,EnergyCharm);
        if(Stage==919)
        {
            G->Health=10;
            G->AdjustStock(Noodles,1);
            G->MoveCell(0,PepsiZero);
        }
        if(Stage==923)
        {
            G->AdjustStock(Ward,3);
            // Visit every physical cell, including both ends of every row.
            for(int I=1;I<BagCells;++I)
                if(G->MoveCell(I-1,I)&&G->CellItem(I-1)==Empty&&G->CellFor(Ward)==I)++Waypoint;
            if(G->MoveCell(BagCells-1,0))++Waypoint;
            G->AdjustStock(Kite,1);G->AdjustStock(Chips,2);
        }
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
    const float Dt=Stage==831?.075f:Stage==830||Stage==680||Stage==875||Stage==883||Stage==919||((Stage==727||Stage==728)&&TourFrames>19)?.05f:1.f/60.f;
    if(bDemo&&Page==ECampusPage::Walk)BookFrame(Dt);
    else if(Stage==769&&Page==ECampusPage::Walk)
    {
        TGuardValue<TMap<FKey,FKey>> Restore(CustomKeys,TMap<FKey,FKey>());
        CustomKeys.Add(EKeys::E,EKeys::J);
        Explore(Dt);
    }
    else if(Page==ECampusPage::Walk)Explore(Dt);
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
    if(Stage>=912&&Stage<=923)
    {
        // Never call the drop handler directly. Exercise both the HUD hit
        // regions and click-vs-drag decisions through the real input path.
        Key(EKeys::Tab);
        if(Stage<=916||Stage==920||Stage==922||Stage==923)
        {
            Key(EKeys::LeftMouseButton,12,Stage==923?Frames:26);
            if(TourFrames==20&&Stage!=923&&bBagDragging&&BagDragFrom!=INDEX_NONE&&G->bWheel)Waypoint=1;
        }
        switch(Stage)
        {
            case 913:
                // A stationary click after swapping cells equips the moved gun.
                Key(EKeys::LeftMouseButton,32);
                break;
            case 914:
                Key(EKeys::Tab,31);Key(EKeys::Two,36);break;
            case 916:
                Key(EKeys::Escape,22);break;
            case 917:
                Key(EKeys::LeftMouseButton,12);Key(EKeys::RightMouseButton,19);
                Key(EKeys::Enter,26);Key(EKeys::Delete,32);break;
            case 918:
                // The same screen coordinate means different items on the two tabs.
                Key(EKeys::E,9);Key(EKeys::RightMouseButton,16);
                if(TourFrames==20&&G->BagTab==Creative&&G->Stock[EnergyCharm]==5&&G->CellFor(EnergyCharm)==Sword)Waypoint=1;
                Key(EKeys::Q,23);Key(EKeys::Two,31);
                break;
            case 919:
                Key(EKeys::RightMouseButton,12);
                if(TourFrames==42&&!G->Stock[Noodles]&&G->Health>60&&G->CellItem(PepsiZero)==Empty&&
                    G->CellFor(Noodles)==INDEX_NONE&&G->AdjustStock(Noodles,2))Waypoint=1;
                Key(EKeys::Tab,46);
                break;
            case 920:
                Key(EKeys::Tab,31);
                if(TourFrames==36&&Waypoint==1&&!G->bWheel&&G->CellItem(0)==Rook&&G->CellItem(Rook)==Empty)
                {
                    G->BeginDemoBag();
                    G->MoveCell(Reed,0);
                    SaveBook();
                    G->EndDemoBag();
                    if(G->CellFor(Rook)==0&&G->CellFor(Reed)==Reed)++Waypoint;
                    G->ClearPack();LoadBook();
                }
                Key(EKeys::Tab,42);
                break;
            case 921:
                if(TourFrames==2)
                {
                    // Pre-layout Bag1 saves and a damaged layout must both
                    // preserve the quantities without duplicating an item.
                    TArray<FString> Legacy;
                    Legacy.Init(TEXT("0"),10);
                    Legacy.Add(TEXT("1"));Legacy.Add(TEXT("3"));Legacy.Add(TEXT("0"));
                    Legacy.Add(TEXT("Bag1=1,2,0,1,0,0,0,4,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0"));
                    G->LoadSupplies(Legacy);
                    if(G->CellItem(Kite)==Kite&&G->CellItem(Ward)==Ward&&G->CellItem(Rook)==Empty&&
                        G->Quick[1]==Reed&&G->Energy==1)Waypoint=1;
                    Legacy.Add(TEXT("Cells1=7,7,999,-1,x,0,3,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0"));
                    G->ClearPack();G->LoadSupplies(Legacy);
                }
                break;
            case 922:
                Key(EKeys::Two,31);
                if(TourFrames==36&&Waypoint==1&&G->Quick[1]==Sword&&G->CellItem(0)==Sword)++Waypoint;
                Key(EKeys::Delete,39);
                break;
        }
        return;
    }
    switch(Stage)
    {
        case 674:Key(EKeys::Tab);break;
        case 873:
            Key(EKeys::Tab);Key(EKeys::E,10);
            Key(EKeys::Enter,17);Key(EKeys::Enter,22);Key(EKeys::Enter,27);
            Key(EKeys::MouseScrollDown,34);
            break;
        case 874:
            Key(EKeys::Tab);Key(EKeys::LeftMouseButton,11);Key(EKeys::RightMouseButton,18);
            Key(EKeys::Q,24);Key(EKeys::Two,29);Key(EKeys::Tab,35);Key(EKeys::X,40);Key(EKeys::Two,44);
            break;
        case 875:
            Key(EKeys::Tab);Key(EKeys::RightMouseButton,12);
            if(TourFrames==24&&G->EatProgress()>.15f&&G->Stock[Noodles]==2)Waypoint=1;
            if(Waypoint==1&&G->Stock[Noodles]==1&&G->Health>=61&&G->Health<62)Waypoint=2;
            break;
        case 876:
            Key(EKeys::Tab);Key(EKeys::RightMouseButton,12);
            break;
        case 877:
            Key(EKeys::MouseScrollDown);
            if(TourFrames==24&&G->Selected==Reed)Waypoint=1;
            Key(EKeys::MouseScrollUp,29);
            break;
        case 878:
            Key(EKeys::Tab);Key(EKeys::Delete,10);Key(EKeys::Tab,16);
            if(TourFrames==24&&G->Selected==Empty&&!G->Stock[Coke])
            {
                G->Energy=1;G->Stock[Veil]=4;G->AssignQuick(1,Veil);
                SaveBook();
                G->ResetSupplies();G->AssignQuick(1,Rook);
                LoadBook();Waypoint=1;
            }
            break;
        case 879:
            Key(EKeys::Tab);Key(EKeys::Right,12);break;
        case 880:
            Key(EKeys::Tab);Key(EKeys::LeftMouseButton,12);Key(EKeys::LeftMouseButton,21);break;
        case 881:
            Key(EKeys::Tab);Key(EKeys::Enter,10);Key(EKeys::Tab,16);Key(EKeys::Enter,22);Key(EKeys::Tab,28);
            Key(EKeys::Down,33);Key(EKeys::Down,37);Key(EKeys::Enter,41);
            Key(EKeys::Down,45);Key(EKeys::Enter,49);
            if(TourFrames==53&&bDummy&&bFreeze&&Monsters.Num()==2)Waypoint=1;
            Key(EKeys::Down,54);Key(EKeys::Enter,58);
            break;
        case 882:
            if(TourFrames==3&&G->Stock[Ward]==3&&G->Energy==3)
            {
                G->CastRune(Ward);G->AssignQuick(0,Coke);SaveBook();Waypoint=1;
            }
            Key(EKeys::Escape,12);
            if(TourFrames==19&&!bDemo&&G->Energy==1&&G->Stock[Ward]==1&&G->Quick[0]==Kite)
            {
                G->ResetSupplies();LoadBook();Waypoint=2;
            }
            break;
        case 883:
            Key(EKeys::RightMouseButton,9,Frames-1);
            if(TourFrames==21&&G->EatProgress()>.1f)Waypoint=1;
            if(Waypoint==1&&!G->Stock[Pepsi]&&G->Health==97.f)Waypoint=2;
            break;
        case 884:
            Key(EKeys::W,4,Frames-3);Key(EKeys::LeftShift,4,Frames-3);
            if(Walker->GetCharacterMovement()->MaxWalkSpeed>=660.f&&Walker->GetVelocity().Size2D()>100.)Waypoint=1;
            break;
        case 675:Key(EKeys::Tab);Key(EKeys::LeftMouseButton,12);break;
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
            if(Waypoint!=2)Key(EKeys::W,4,53);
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
            if(Waypoint==1&&G->IsPhasing()&&Travel-TestWallContact>56.&&Walker->GetActorEnableCollision())
            {
                // Release on crossing. Holding for a fixed number of render
                // frames can phase through the next open leaf on a slow GPU.
                if(TourFrames<53)Key(EKeys::W,4,TourFrames);
                Waypoint=2;
            }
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
        case 853:case 854:
            if(TourFrames==12&&!bIndoors&&ClassLights.Num()==8&&Doors&&Doors->DoorCount())
            {
                // Cross the open doorway. Both sides must use the same sources.
                TArray<FVector> Before;
                for(auto& L:ClassLights)if(L&&L->GetLightComponent()->IsVisible())Before.Add(L->GetActorLocation());
                const FVector N=Doors->Inward(0);
                Walker->Place(Doors->Threshold(0)+N*71.+FVector(0,0,92),N.Rotation());
                RefreshClassLights();
                TArray<FVector> After;
                for(auto& L:ClassLights)if(L&&L->GetLightComponent()->IsVisible())After.Add(L->GetActorLocation());
                if(bIndoors&&Before==After&&After.Num()==(Stage==853?8:4))Waypoint=1;
            }
            break;
        case 842:case 843:case 844:case 845:case 846:case 851:case 852:
            if(TourFrames==5)
            {
                if(Stage==842||Stage==844||Stage==852)G->ToggleTorch();
                if(Stage!=842&&Stage!=852){G->CastRune(NightSight);G->Select(Kite,true);}
            }
            if(Stage==852&&TourFrames==30&&G->BeamLevel()>1.2f)
            {
                Waypoint=1;
                SetControlRotation(FRotator(-86,0,0));
            }
            break;
        case 847:case 848:case 849:case 850:
            if(TourFrames==8)
            {
                G->Trigger(true,true);G->Trigger(false,false);
                for(int J=0;J<39;++J)G->Update(.1f,this,false,bSound,82,false);
                if(G->SmokeBlind==.98f)Waypoint=1;
                if(Stage!=850)
                {
                    Walker->Place(Walker->GetActorLocation()-FVector(1140,0,0),FRotator(-1.,0,0));
                    for(int J=0;J<101;++J)G->Update(.1f,this,false,bSound,82,false);
                }
                G->Select(Empty,true);
                if(Stage==849)G->ToggleTorch();
            }
            break;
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
        case 767:
            // Place the target only after leaning. Shooting from the centre
            // of the capsule would miss the 18.4 cm plate by over 40 cm.
            Key(EKeys::Q,4,Frames);Key(EKeys::RightMouseButton,4,Frames);
            Key(EKeys::N,34);Key(EKeys::LeftMouseButton,Frames-9);
            if(TourFrames==37&&G->TargetUp()&&G->Aim>.995f&&G->SightError()<.035f&&
                G->KickOffset.Roll<-13.&&Walker->Lens->GetRelativeLocation().Y<-40.)Waypoint=1;
            break;
        case 768:
            // The same desk also exercises the two short taps in 695 and 696.
            Key(EKeys::E,4,30);Key(EKeys::Q,33,Frames);
            if(TourFrames==28&&AtDesk()&&G->KickOffset.Roll>11.&&Walker->Lens->GetRelativeLocation().Y>35.)Waypoint=1;
            break;
        case 769:
            Key(EKeys::J,4,20);Key(EKeys::Q,36,Frames);Key(EKeys::X,51);
            if(TourFrames==19&&Walker->Lens->GetRelativeLocation().Y>39.)Waypoint=1;
            if(TourFrames==35&&Waypoint==1&&FMath::Abs(Walker->Lens->GetRelativeLocation().Y)<1.)Waypoint=2;
            if(TourFrames==50&&Waypoint==2&&G->KickOffset.Roll<-12.)Waypoint=3;
            break;
        case 770:Key(EKeys::E,4,Frames);break;
        case 771:
            if(TourFrames==8)
            {
                // Use the exact sampler that Fire uses without consuming its stream.
                FRandomStream Sample(1961);
                auto CheckCone=[&]()
                {
                    const FVector Centre=(GetControlRotation().Quaternion()*G->KickOffset.Quaternion()).GetForwardVector();
                    double Sum=0.;
                    for(int I=0;I<256;++I)
                    {
                        const double Degrees=FMath::RadiansToDegrees(FMath::Acos(Centre.Dot(G->ShotDirection(Sample))));
                        if(Degrees>G->ShotHalfAngle()+.0001)return false;
                        Sum+=Degrees;
                    }
                    const double Mean=Sum/(256.*G->ShotHalfAngle());
                    return Mean>.58&&Mean<.75;
                };
                for(int Slot=Kite;Slot<=Dusk;++Slot)
                {
                    G->Select(Slot,true);
                    if(G->ShotHalfAngle()<1.f||!CheckCone())break;
                    G->BeginAim(true);
                    G->Update(.1f,this,false,bSound,82.f,false);
                    if(!FMath::IsNearlyEqual(G->ShotHalfAngle(),Item(Slot).Spread*(Slot==Rook?.78f:.09f),.0001f)||!CheckCone())break;
                    ++Waypoint;
                }
                G->Select(Reed,true);
            }
            break;
        case 828:
            Key(EKeys::RightMouseButton,4,Frames);Key(EKeys::N,31);
            if(TourFrames==39&&G->Aim>.999f&&G->SightError()<.02f&&G->ShotHalfAngle()>1.6f)Waypoint=1;
            Key(EKeys::LeftMouseButton,Frames-9);
            break;
        case 829:
            Key(EKeys::LeftMouseButton,9,Frames-2);
            if(TourFrames==7&&G->ShotHalfAngle()>4.f&&PelletDamage(Rook,200)==Item(Rook).Damage&&
                PelletDamage(Rook,1000)>PelletDamage(Rook,1800)&&PelletDamage(Rook,1800)>0&&
                PelletDamage(Rook,2700)==0&&PelletDamage(Kite,2700)==Item(Kite).Damage)Waypoint=1;
            break;
        case 830:
            Key(EKeys::LeftMouseButton);Key(EKeys::LeftMouseButton,14);Key(EKeys::R,17);
            if(TourFrames==17&&!G->Ammo[Rook]&&!G->CountFX(FDreamDebris::Casing))Waypoint=1;
            if(TourFrames==36&&Waypoint==1&&G->DryReload()&&G->CountFX(FDreamDebris::Casing)==2&&
                G->ContactOK()&&!G->Ammo[Rook])Waypoint=2;
            break;
        case 831:
            // Cancel after the spent shell has left, then resume the partial
            // reload. No second ejection, no loss of the unfired right shell.
            Key(EKeys::LeftMouseButton);Key(EKeys::R,8);Key(EKeys::X,20);
            if(TourFrames==18&&G->Ammo[Rook]==1&&!G->DryReload()&&G->ReloadProgress()>.3f&&
                G->ContactOK()&&G->CountFX(FDreamDebris::Casing)==1)Waypoint=1;
            if(TourFrames==27&&Waypoint==1&&G->Selected==Empty&&G->Ammo[Rook]==1)
            {
                G->Select(Rook,true);
                Waypoint=2;
            }
            Key(EKeys::R,29);
            if(TourFrames==38&&Waypoint==2&&G->ReloadProgress()>.3f&&G->ContactOK()&&
                G->CountFX(FDreamDebris::Casing)==1)Waypoint=3;
            break;
        case 773:
            if(TourFrames==9&&G->HasNightSight())Waypoint=1;
            Key(EKeys::X,12);
            break;
        case 774:
            Key(EKeys::LeftMouseButton);Key(EKeys::LeftMouseButton,32);
            break;
        case 775:
            if(TourFrames==5)
            {
                G->CastRune(NightSight);
                if(G->Remaining[NightSight]!=60.f||G->Energy!=2)break;
                G->Select(Kite,true);
                for(int J=0;J<599;++J)G->Update(.1f,this,false,bSound,82,false);
                if(!G->HasNightSight()||G->Remaining[NightSight]>.11f)break;
                G->Select(Sword,true);
                for(int J=0;J<2;++J)G->Update(.1f,this,false,bSound,82,false);
                if(G->Remaining[NightSight]>0||!G->HasNightSight())break;
                G->Select(Kite,true);
                if(G->HasNightSight())break;
                for(int J=0;J<20;++J)G->Update(.1f,this,false,bSound,82,false);
                G->CastRune(NightSight);
                if(!G->HasNightSight())break;
                G->Suspend();
                if(!G->HasNightSight()&&!G->Remaining[NightSight]&&!G->Cooldown[NightSight])Waypoint=1;
                G->Resume();
            }
            break;
        case 776:
            if(TourFrames==14&&G->HasNightSight()&&PlayerCameraManager)
            {
                const auto& PP=PlayerCameraManager->GetCameraCacheView().PostProcessSettings;
                if(PP.bOverride_ColorGammaShadows&&PP.ColorGammaShadows.W<1.1&&!PP.bOverride_AutoExposureBias)Waypoint=1;
            }
            Key(EKeys::Tab,16);Key(EKeys::Right,20);Key(EKeys::Right,24);Key(EKeys::Right,28);
            break;
        case 832:
            if(TourFrames==8)
            {
                // Quarter-second movement steps must still fill the meter in ten seconds.
                for(int I=0;I<20;++I)G->AdvanceRacket(.25f);
                if(G->RacketProgress()!=.5f||!FMath::IsNearlyEqual(G->SpeedFactor(),1.865f,.0001f))break;
                G->CastRune(Swift);
                if(!FMath::IsNearlyEqual(G->SpeedFactor(),2.1f))break;
                const auto Speed=[this](bool Run)
                {
                    Walker->Navigate(1,0,0,Run);
                    return Walker->GetCharacterMovement()->MaxWalkSpeed;
                };
                const float Walk=Speed(false),Run=Speed(true);
                for(int I=0;I<20;++I)G->AdvanceRacket(.25f);
                if(G->RacketProgress()!=1.f||Run<=Walk||!FMath::IsNearlyEqual(Speed(false),Walk*1.3f,.01f)||
                    !FMath::IsNearlyEqual(Speed(true),Run*1.3f,.01f))break;
                G->Remaining[Swift]=0;
                G->AdvanceRacket(.25f);
                if(G->RacketProgress()==1.f&&FMath::IsNearlyEqual(G->SpeedFactor(),2.73f,.0001f))Waypoint=1;
                Walker->Halt();
                if(G->RacketProgress()==0&&Waypoint==1)Waypoint=2;
            }
            break;
        case 833:
            Key(EKeys::W,4,36);Key(EKeys::LeftShift,4,36);Key(EKeys::SpaceBar,15);
            if(TourFrames==15&&G->RacketProgress()>0)
            {
                TestWallContact=G->RacketProgress();
                Waypoint=1;
            }
            if(Waypoint==1&&Walker->GetVelocity().Z>0&&G->RacketProgress()>TestWallContact)Waypoint=2;
            if(Waypoint==2&&TourFrames>36&&G->RacketProgress()==0)Waypoint=3;
            break;
        case 834:
            Key(EKeys::W,4,Frames-5);Key(EKeys::D,4,Frames-5);
            if(G->RacketProgress()>0&&Waypoint==0)Waypoint=1;
            if(Waypoint==1&&TourFrames<Frames-5&&G->RacketProgress()==0&&Doors&&Doors->DoorCount())
            {
                const FVector N=Doors->Inward(0),Side=FVector::CrossProduct(FVector::UpVector,N);
                const FVector Delta=Walker->GetActorLocation()-QAStart;
                if(Delta.Dot(N)>10&&Delta.Dot(Side)>10&&Walker->GetVelocity().Dot(Side)>20)Waypoint=2;
            }
            break;
        case 835:
            Key(EKeys::W,4,15);Key(EKeys::Tab,13);Key(EKeys::Tab,22);
            Key(EKeys::W,26,47);Key(EKeys::X,37);
            if(TourFrames==12&&G->RacketProgress()>0)Waypoint=1;
            if(Waypoint==1&&G->bWheel&&G->RacketProgress()==0)Waypoint=2;
            if(Waypoint==2&&TourFrames==36&&G->RacketProgress()>0)Waypoint=3;
            if(Waypoint==3&&G->Changing()&&G->RacketProgress()==0)Waypoint=4;
            break;
        case 836:
            // Dispatch a real light strike and capture the floor-level plume.
            Key(EKeys::LeftMouseButton,Frames-34);
            if(G->DustSweeps()==1&&FMath::IsNearlyEqual(G->DustTime(),2.f,.001f))Waypoint=1;
            break;
        case 837:case 838:case 839:
            if(TourFrames==Frames-(Stage==839?12:25))
            {
                auto Step=[&](int CountSteps)
                {
                    for(int I=0;I<CountSteps;++I)G->Update(.1f,this,false,false,82.f,false);
                };
                auto Sweep=[&](bool Heavy=false)
                {
                    G->Trigger(!Heavy,!Heavy,Heavy,Heavy);
                    Step(Heavy?5:2);
                };
                if(Stage==837)
                {
                    Sweep();
                    if(G->DustTime()!=2.f)break;
                    Step(4);
                    const float Small=G->DustExtent();
                    Sweep();
                    if(G->DustAreas()!=1||!FMath::IsNearlyEqual(G->DustTime(),3.4f,.001f))break;
                    for(int I=0;I<10;++I){Step(4);Sweep();}
                    if(G->DustAreas()!=1||G->DustTime()!=15.f||G->SmokeBlind>0)break;
                    Step(149);
                    if(!FMath::IsNearlyEqual(G->DustTime(),.1f,.001f))break;
                    Step(1);
                    if(G->DustAreas()||G->DustSweeps())break;
                    for(int I=1;I<=10;++I){Sweep();Step(4);}
                    const float Bank=G->DustExtent();
                    if(G->DustSweeps()!=10||Bank<Small*3.f||Bank<MistRing(MistPlumes-1)+MistRadiusMin)break;
                    for(int I=11;I<=20;++I){Sweep();Step(4);}
                    const float Largest=G->DustExtent();
                    if(G->DustSweeps()!=20||Largest<1.7f*Bank||Largest>2.2f*Bank)break;
                    Sweep();
                    if(G->DustTime()!=15.f||G->DustSweeps()!=20||G->SmokeBlind>0)break;
                    UE_LOG(LogTemp,Display,TEXT("DUST_SIZE first=%.1f tenth=%.1f twentieth=%.1f"),Small,Bank,Largest);
                    Walker->Place(Walker->GetActorLocation()-FVector(1740.,0.,0.),FRotator(-2.,0.,0.));
                    Waypoint=1;
                }
                if(Stage==838)
                {
                    Sweep();Step(4);
                    if(G->DustAreas())break;
                    SetControlRotation(FRotator(-55.,12.,0.));
                    Sweep(true);
                    if(G->DustTime()!=2.f)break;
                    G->Select(Sword,true);
                    Step(19);
                    if(!FMath::IsNearlyEqual(G->DustTime(),.1f,.001f))break;
                    Step(1);
                    SetControlRotation(FRotator(-84.,12.,0.));
                    G->Trigger(true,true);Step(4);
                    if(G->DustAreas()||!G->CountFX(FDreamDebris::Slash))break;
                    G->Select(Broom,true);
                    SetControlRotation(FRotator(-52.,0.,0.));
                    for(int I=0;I<10;++I){Sweep();Step(4);}
                    Walker->Place(Walker->GetActorLocation()-FVector(1140.,0.,0.),FRotator(-1.,0.,0.));
                    if(!G->TorchOn())G->ToggleTorch();
                    if(G->DustSweeps()==10&&G->DustExtent()>MistRing(MistPlumes-1)&&G->TorchOn())Waypoint=1;
                }
                if(Stage==839&&Doors&&Doors->DoorCount())
                {
                    // Two sweeps about 80 cm apart across a closed leaf, then
                    // a third on the same plan position one floor above.
                    const FVector Base=Doors->Threshold(0),N=Doors->Inward(0);
                    const FVector Door=Base+FVector(0,0,14);
                    if(!GetWorld()->LineTraceTestByChannel(Door-N*39.,Door+N*39.,ECC_Visibility,
                       FCollisionQueryParams(SCENE_QUERY_STAT(DustPartition),false,Walker)))break;
                    auto AtDoor=[&](FVector Threshold,FVector Look)
                    {
                        Walker->Place(Threshold-Look*66.+FVector(0,0,92),FRotator(-80.,Look.Rotation().Yaw,0.));
                        Sweep();Step(4);
                    };
                    AtDoor(Base,N);AtDoor(Base,-N);
                    if(G->DustAreas()!=2)break;
                    // The upper corridor is continuous, but its doors are
                    // staggered relative to the doors on the ground floor.
                    const FVector Below=Base-N*66.;
                    FHitResult Upper;
                    if(!GetWorld()->LineTraceSingleByChannel(Upper,Below+FVector(0,0,478.),Below+FVector(0,0,274.),
                       ECC_Visibility,FCollisionQueryParams(SCENE_QUERY_STAT(DustUpperFloor),false,Walker))||
                       Upper.ImpactNormal.Z<.8)break;
                    AtDoor(Upper.ImpactPoint+N*66.,N);
                    if(G->DustAreas()==3&&G->DustSweeps(0)==1&&G->DustSweeps(1)==1&&G->DustSweeps(2)==1)Waypoint=1;
                }
            }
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
    if(Stage==882)return Waypoint==2&&!bDemo&&Page==ECampusPage::Cover&&G->Stock[Ward]==1&&G->Energy==1&&G->Quick[0]==Kite;
    if(!G->Active()||Page!=ECampusPage::Walk||!G->CheckMeshes()||bFree)return false;
    if(Stage>=912&&Stage<=923)
    {
        if(Shots||Throws||G->BagTab!=Pack||G->bWheel!=(Stage!=913&&Stage!=914))return false;
        if(Stage!=923&&(bBagDragging||BagDragFrom!=INDEX_NONE))return false;
        int Occupied=0;
        for(int I=0;I<BagCells;++I)
        {
            const int Slot=G->CellItem(I);
            if(Slot==Empty)continue;
            if(Slot<0||Slot>=DreamGear::Count||G->CellFor(Slot)!=I||G->Stock[Slot]<=0)return false;
            ++Occupied;
        }
        for(int I=1;I<DreamGear::Count;++I)
            if(G->Stock[I]&&G->CellItem(G->CellFor(I))!=I)return false;
        switch(Stage)
        {
            case 912:return Waypoint==1&&G->CellItem(0)==Ward&&G->CellItem(Ward)==Empty&&G->Stock[Ward]==3;
            case 913:return Waypoint==1&&G->CellItem(PepsiZero)==Kite&&G->CellItem(Kite)==PepsiZero&&
                G->Selected==Kite&&G->Quick[0]==Kite;
            case 914:return Waypoint==1&&G->Quick[1]==NightSight&&G->CellFor(NightSight)==NightSight&&
                G->Selected==NightSight&&G->Stock[NightSight]==3;
            case 915:case 916:return Waypoint==1&&G->CellFor(Reed)==Reed&&G->CellFor(Chips)==Chips&&
                G->Stock[Reed]==1&&G->Selected==Empty;
            case 917:
            {
                const auto* H=Cast<ACampusHud>(GetHUD());
                if(!H||Occupied||G->Selected!=Empty||G->FeedbackLeft>0)return false;
                for(const auto& Zone:H->BagActions)
                    if(Zone.Id==CampusBag::Confirm||Zone.Id==CampusBag::Secondary||Zone.Id==CampusBag::Discard)return false;
                return true;
            }
            case 918:return Waypoint==1&&G->Quick[1]==Sword&&G->CellItem(EnergyCharm)==Sword&&
                G->CellFor(EnergyCharm)==Sword&&G->Stock[EnergyCharm]==5;
            case 919:return Waypoint==1&&Occupied==1&&G->CellItem(0)==Noodles&&G->Stock[Noodles]==2;
            case 920:return Waypoint==2&&G->CellFor(Rook)==0&&G->CellItem(Rook)==Empty&&
                G->CellFor(Reed)==Reed&&G->Quick[1]==Rook;
            case 921:return Waypoint==1&&Occupied==3&&G->CellFor(Ward)==0&&G->CellFor(Reed)==6&&
                G->Stock[Ward]==4&&G->Stock[Kite]==2&&G->Stock[Reed]==1&&G->Quick[1]==Reed;
            case 922:return Waypoint==2&&G->Quick[1]==Empty&&!G->Stock[Sword]&&G->CellItem(0)==Empty;
            case 923:return Waypoint==BagCells&&Occupied==3&&bBagDragging&&BagDragFrom==0&&
                G->CellItem(0)==Ward&&G->CellItem(22)==Empty;
        }
    }
    switch(Stage)
    {
        case 873:return G->bWheel&&G->BagTab==Creative&&G->Stock[EnergyCharm]==5&&G->WheelIndex==EnergyCharm;
        case 874:return !G->bWheel&&G->BagTab==Pack&&G->Quick[1]==NightSight&&G->Stock[NightSight]==5&&G->Selected==NightSight;
        case 875:return !G->bWheel&&Waypoint==2&&G->Stock[Noodles]==1&&G->Selected==Noodles;
        case 876:return !G->bWheel&&G->Stock[EnergyCharm]==2&&G->Energy==1;
        case 877:return Waypoint==1&&G->Selected==Kite&&!G->Changing();
        case 878:return Waypoint==1&&G->Energy==1&&!G->Stock[Coke]&&G->Stock[Veil]==4&&G->Quick[1]==Veil;
        case 879:return bDemo&&G->bWheel&&G->BagTab==Scenes&&SceneSubject==1&&Monsters.IsEmpty();
        case 880:return bDemo&&!G->bWheel&&Monsters.Num()==1&&Monsters[0]->Subject==4;
        case 881:return bDemo&&G->bWheel&&Waypoint==1&&Monsters.IsEmpty()&&bDummy&&bFreeze;
        case 883:return Waypoint==2&&G->Selected==Empty&&!G->Stock[Pepsi];
        case 884:return Ground&&Waypoint==1&&G->CanSprint()&&G->Health==100.f&&G->Energy==G->MaxEnergy;
    }
    if(Stage>=853&&Stage<=854)
    {
        int Visible=0;
        for(auto& L:HallLights)if(L&&L->GetLightComponent()->IsVisible())++Visible;
        return Waypoint==1&&bIndoors&&bRoomLit==(Stage==853)&&Visible>0&&bLights;
    }
    if(Stage>=840&&Stage<=852)
    {
        if(Stage>=847&&Stage<=850)
        {
            if(Waypoint!=1||G->CountFX(FDreamDebris::Fog)<20)return false;
            if(Stage==850)return G->SmokeBlind==.98f&&G->SmokeVeil().GetLuminance()<.07f;
            return G->SmokeBlind==0&&G->TorchOn()==(Stage==849)&&
                (Stage==848?G->SmokeVeil().R>.45f:Stage==847?G->SmokeVeil().R<.07f:G->SmokeVeil().R>.075f);
        }
        if(Stage==852)return Waypoint==1&&G->BeamLevel()>.6f&&G->BeamLevel()<1.f;
        if(!bIndoors||bRoomLit!=(Stage==841||Stage==851))return false;
        int ActiveLights=0;
        for(auto& L:ClassLights)if(L&&L->GetLightComponent()->IsVisible())++ActiveLights;
        if(Stage!=846&&ActiveLights!=(bRoomLit?8:4))return false;
        if(Stage==840||Stage==841)return !G->TorchOn()&&G->SightLevel()==0;
        if(Stage==842)return G->BeamLevel()>1.2f&&G->SightLevel()>.04f;
        if(Stage==851)return G->HasNightSight()&&G->SightLevel()>.04f&&G->SightLevel()<.12f;
        return G->HasNightSight()&&G->Selected==Kite&&G->SightLevel()>.2f&&G->TorchOn()==(Stage==844);
    }
    if(Stage>=772&&Stage<=776)
    {
        if(!PlayerCameraManager||Walker->Lens->PostProcessSettings.bOverride_ColorGammaShadows)return false;
        const auto& View=PlayerCameraManager->GetCameraCacheView();
        const auto& PP=View.PostProcessSettings;
        if(PP.bOverride_AutoExposureBias||PP.bOverride_ColorGammaHighlights)return false;
        if(Stage==772||Stage==774)
        {
            if(!G->HasNightSight()||!G->StableHold()||View.PostProcessBlendWeight<=0||
                !PP.bOverride_ColorGammaShadows||PP.ColorGammaShadows.W<1.5||TimeOfDay!=3||bLights)return false;
            if(Stage==772)return G->Selected==Sword&&G->Remaining[NightSight]==0&&G->Energy==UDreamGear::MaxEnergy;
            return G->Selected==NightSight&&G->Energy==2&&G->Remaining[NightSight]>0&&G->Remaining[NightSight]<60.f;
        }
        if(Waypoint!=1||PP.bOverride_ColorGammaShadows||G->HasNightSight())return false;
        if(Stage==773)return G->Selected==Empty;
        if(Stage==775)return G->Selected==Kite&&G->StableHold();
        return G->bWheel&&G->WheelIndex==NightSight&&TimeOfDay==2;
    }
    if(Stage>=832&&Stage<=835)
    {
        UE_LOG(LogTemp,Display,TEXT("RACKET_QA %d checkpoint=%d progress=%.4f factor=%.3f delta=%s"),
            Stage,Waypoint,G->RacketProgress(),G->SpeedFactor(),*(Walker->GetActorLocation()-QAStart).ToString());
        return Waypoint==(Stage==833?3:Stage==835?4:2)&&G->Selected==(Stage==835?Empty:Racket)&&
            !G->bWheel&&G->RacketProgress()==0&&FMath::IsNearlyEqual(G->SpeedFactor(),1.f);
    }
    if(Stage>=836&&Stage<=839)
    {
        UE_LOG(LogTemp,Display,TEXT("DUST_QA %d checkpoint=%d areas=%d left=%.3f smoke=%.2f strokes=%d radius=%.1f"),
            Stage,Waypoint,G->DustAreas(),G->DustTime(),G->SmokeBlind,G->DustSweeps(),G->DustExtent());
        return Waypoint==1&&G->SmokeBlind==0&&G->CountFX(FDreamDebris::Fog)==0&&
            G->DustAreas()==(Stage==839?3:1)&&G->DustSweeps()==(Stage==837?20:Stage==838?10:1);
    }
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
        case 714:return G->Energy==0&&G->Stock[Ward]==2&&G->Stock[Swift]==2&&G->Stock[Vault]==2;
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
            G->Selected==Kite&&!G->Changing();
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
            // Both casts consume a paper and one charge, even with a full cooldown between them.
            if(Waypoint!=1||G->Selected!=Cloak||!G->IsInvisible()||!Walker->GetMesh()->bHiddenInGame||
                G->Energy!=1||G->Stock[Cloak]!=1)return false;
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
        case 767:return Waypoint==1&&Shots==1&&G->Hits==1&&G->ContactOK()&&!G->CanSprint()&&
            FVector::Dist2D(QAStart,Walker->GetActorLocation())<1.;
        case 768:return Waypoint==1&&AtDesk()&&(Running[0]!=0)==TestFan&&G->KickOffset.Roll<-12.&&
            Walker->Lens->GetRelativeLocation().Y<-38.;
        case 769:return Waypoint==3&&G->Selected==Empty&&FMath::Abs(G->KickOffset.Roll)<.5&&
            FMath::Abs(Walker->Lens->GetRelativeLocation().Y)<1.;
        case 770:
        {
            const FVector Eye=Walker->Lens->GetComponentLocation(),Side=Walker->GetActorRightVector();
            const double Shift=(Eye-Walker->GetActorLocation()).Dot(Side);
            FHitResult Wall;
            return Shift>1.&&Shift<30.&&GetWorld()->LineTraceSingleByChannel(Wall,Eye,Eye+Side*42.,ECC_Visibility,
                FCollisionQueryParams(SCENE_QUERY_STAT(LeanWall),false,Walker))&&Wall.Distance>8.;
        }
        case 771:return Waypoint==4&&!Shots;
        case 828:return Waypoint==1&&Shots==1&&G->Ammo[Rook]==1&&G->Shots==1&&G->Hits==1&&
            G->PlateHits>=2&&G->PlateHits<=RookPellets&&G->CountFX(FDreamDebris::TargetHole)==G->PlateHits&&
            G->Score>0&&G->Score<=10&&G->ContactOK();
        case 829:return Waypoint==1&&Shots==1&&G->Ammo[Rook]==1&&G->CountFX(FDreamDebris::Mark)==RookPellets&&
            G->CountFX(FDreamDebris::Casing)==0&&G->ContactOK();
        case 830:case 831:return Waypoint==(Stage==830?2:3)&&Shots==(Stage==830?2:1)&&
            G->Selected==Rook&&G->Ammo[Rook]==2&&!G->ReloadLeft&&G->ContactOK();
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
