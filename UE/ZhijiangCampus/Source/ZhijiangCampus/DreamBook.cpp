#include "DreamBook.h"
#include "CampusGuide.h"
#include "CampusWalker.h"
#include "DreamGear.h"
#include "Camera/CameraComponent.h"
#include "Components/BoxComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/DamageEvents.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace Archive
{
    // Use a private stage high above the track. Only the preview owns its floor.
    const FVector Base(-2310,-21140,9100);
    const FVector Stand=Base+FVector(0,0,91.2);
    constexpr FBookSubject List[]={
        {TEXT("语文"),TEXT("泼墨"),TEXT("墨锥直刺，侧移避开"),TEXT("墨障"),TEXT("墨迹遮挡视线"),0xF06147,3.5f,15,1.04f,1.f},
        {TEXT("数学"),TEXT("三角围猎"),TEXT("三线扇射，撤出扇面"),TEXT("束缚"),TEXT("移动速度降低 55%"),0x53C3FF,3.2f,14,.96f,1.32f},
        {TEXT("英语"),TEXT("回声"),TEXT("两翼回旋，离开交点"),TEXT("倒读"),TEXT("左右移动颠倒"),0xC592FF,3.f,12,1.36f,1.17f},
        {TEXT("物理"),TEXT("弧光放电"),TEXT("电弧锁定，亮起时横移"),TEXT("麻痹"),TEXT("无法起跳"),0x62F1FF,3.f,20,.52f,1.53f},
        {TEXT("化学"),TEXT("蚀液"),TEXT("抛射后留下毒池，撤离绿圈"),TEXT("腐蚀"),TEXT("每秒损失 4 点生命值"),0xD9F75A,4.f,6,1.15f,.84f},
        {TEXT("生物"),TEXT("刺藤"),TEXT("地刺穿出，跳起或离开根圈"),TEXT("缠足"),TEXT("无法奔跑"),0x58E69A,4.f,16,.93f,1.12f},
        {TEXT("历史"),TEXT("更鼓"),TEXT("环形冲击，跃过光环"),TEXT("迟暮"),TEXT("转身速度降低 60%"),0xFFAB54,3.f,16,1.25f,.74f},
        {TEXT("地理"),TEXT("星坠"),TEXT("陨星垂落，撤出落点"),TEXT("失向"),TEXT("前后移动颠倒"),0x82A1FF,3.f,22,1.18f,.95f},
        {TEXT("政治"),TEXT("裁决"),TEXT("两道光墙夹击，沿纵深撤离"),TEXT("封印"),TEXT("能量暂时归零"),0xFF83AD,4.f,18,1.26f,1.24f}
    };
    static_assert(UE_ARRAY_COUNT(List)==ADreamBook::Count);
    UPointLightComponent* Light(AActor* Owner,FVector P,FLinearColor Hue,float Power,float Range,float Size)
    {
        auto* L=NewObject<UPointLightComponent>(Owner);
        L->SetupAttachment(Owner->GetRootComponent());
        L->SetRelativeLocation(P);L->SetLightColor(Hue);L->SetIntensity(Power);
        L->SetSourceRadius(Size);L->SetAttenuationRadius(Range);L->SetCastShadows(false);
        L->RegisterComponent();
        return L;
    }
    float Ramp(float T){return FMath::SmoothStep(0.f,1.f,T);}
    FLinearColor Hue(const FBookSubject& S)
    {
        return FLinearColor::FromSRGBColor(FColor(S.Color>>16,(S.Color>>8)&255,S.Color&255));
    }
}

ADreamBook::ADreamBook()
{
    Body=CreateDefaultSubobject<USphereComponent>(TEXT("BookBody"));
    Body->InitSphereRadius(20.f);
    Body->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
    Body->SetCollisionObjectType(ECC_WorldDynamic);
    Body->SetCollisionResponseToAllChannels(ECR_Ignore);
    Body->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
    Body->SetGenerateOverlapEvents(false);
    RootComponent=Body;
    Hinge=CreateDefaultSubobject<USceneComponent>(TEXT("Binding"));
    Hinge->SetupAttachment(Body);
}
const FBookSubject& ADreamBook::SubjectInfo(int Which){return Archive::List[DreamMenu::Wrap(Which,Count)];}
const FBookSubject& ADreamBook::Leaf() const{return SubjectInfo(Subject);}

void ADreamBook::BuildArchive()
{
    SavedAmmo.Append(Player->Gear->Ammo,DreamGear::Count);
    Archive=GetWorld()->SpawnActor<AActor>();
    if(!Archive)return;
    auto* Floor=NewObject<UBoxComponent>(Archive);
    Archive->SetRootComponent(Floor);
    Floor->InitBoxExtent(FVector(671,671,26));
    Floor->SetWorldLocation(Archive::Base-FVector(0,0,26));
    Floor->SetCollisionProfileName(TEXT("BlockAll"));
    Floor->RegisterComponent();
    // The visible shelves have no collision mesh. Match the sixteen bays for
    // projectile bounces, wall hits and the ceiling of the test range.
    for(int I=0;I<=16;I++)
    {
        const bool Roof=I==16;
        auto* Wall=NewObject<UBoxComponent>(Archive);
        Wall->SetupAttachment(Floor);
        const FRotator Facing(0,I*22.5,0);
        Wall->InitBoxExtent(Roof?FVector(684,684,14):FVector(14,129,666));
        Wall->SetRelativeLocationAndRotation(Roof?FVector(0,0,1358):
            Facing.Vector()*(I==0?651:610)+FVector(0,0,684),Facing);
        Wall->SetCollisionProfileName(TEXT("BlockAll"));Wall->RegisterComponent();
    }
    if(auto* Hall=DreamGear::Prop(Archive,Floor,TEXT("BookArchive")))Hall->SetRelativeLocation(FVector(0,0,26));
    Archive::Light(Archive,FVector(515,-202,252),FLinearColor(1,.42f,.14f),155,265,18);
    Archive::Light(Archive,FVector(515,202,231),FLinearColor(1,.42f,.14f),125,265,18);
    Archive::Light(Archive,FVector(472,60,280),FLinearColor(.22f,.50f,.92f),160,550,85);
    Archive::Light(Archive,FVector(-60,-120,382),FLinearColor(.54f,.67f,1),220,730,65);
    Archive::Light(Archive,FVector(43,86,266),FLinearColor(.47f,.69f,1),98,421,36);
}
void ADreamBook::Open(ACampusWalker* Reader,bool Campus)
{
    using DreamGear::Prop;
    Player=Reader;
    bCampus=Campus;
    if(!Campus)
    {
        BuildArchive();
        Archive::Light(this,FVector(-73,-65,68),FLinearColor(1,.77f,.57f),43,196,29);
        AimPoint=Prop(this,nullptr,TEXT("Target"));
    }
    Lantern=Archive::Light(this,FVector(38,14,4),FLinearColor::White,12,151,20);
    auto Make=[&](const TCHAR* Id,USceneComponent* Parent)
    {
        auto* Part=Prop(this,Parent,Id);
        if(Part)Tinted.Add(Part);
        return Part;
    };
    Make(TEXT("Folio"),Hinge);
    Cover=Make(TEXT("Binding0"),Hinge);
    Eye=Make(TEXT("Iris"),Hinge);
    Wings[0]=Make(TEXT("QuireL"),Hinge);Wings[1]=Make(TEXT("QuireR"),Hinge);
    for(auto& P:Tail)P=Make(TEXT("Bookmark"),Hinge);
    for(auto& P:Leaves)P=Make(TEXT("Flyleaf"),Hinge);
    Halo=Make(TEXT("BookAura"),Hinge);
    Dial=Make(TEXT("BookDial"),Hinge);
    Circle=Make(TEXT("BookDial"),nullptr);
    for(auto& P:Nibs)P=Make(TEXT("Nib"),nullptr);
    for(auto& P:Rays)P=Make(TEXT("BookRay"),nullptr);
}
bool ADreamBook::Complete() const
{
    if(Tinted.Num()!=46||!Cover||!Cover->GetStaticMesh())return false;
    return bCampus||(Archive&&AimPoint&&Archive->FindComponentByClass<UStaticMeshComponent>());
}
void ADreamBook::EndPlay(const EEndPlayReason::Type Reason)
{
    if(IsValid(Archive))Archive->Destroy();
    Super::EndPlay(Reason);
}

void ADreamBook::ClearSpell()
{
    Circle->SetVisibility(false);
    for(auto& P:Nibs)P->SetVisibility(false);
    for(auto& P:Rays)P->SetVisibility(false);
}
void ADreamBook::Choose(int Which,bool Trial)
{
    Subject=DreamMenu::Wrap(Which,Count);
    bTrial=Trial;bFrozen=false;Test=ETest::Combat;
    if(!bCampus)
    {
        AimPoint->SetVisibility(false);
        TInlineComponentArray<UPointLightComponent*> Lamps(this);
        for(auto* Lamp:Lamps)Lamp->SetVisibility(true);
        auto* Gear=Player->Gear.Get();
        Gear->Suspend(true);
        Gear->Health=100;
        Gear->Energy=Gear->MaxEnergy;
        Gear->bEnergySealed=false;
        Gear->SmokeBlind=0;
        Player->Place(Archive::Stand,FRotator::ZeroRotator);
        Player->SetFreeCamera(false);
        Gear->Resume();
        Player->Lens->SetFieldOfView(Trial?82:57);
        if(Trial)
        {
            for(int I=DreamGear::Kite;I<=DreamGear::Dusk;I++)Gear->Ammo[I]=DreamGear::Item(I).Capacity;
            Gear->Select(DreamGear::Kite,true);
        }
        else
        {
            int W=0,H=0;
            if(auto* PC=Cast<APlayerController>(Player->GetController()))PC->GetViewportSize(W,H);
            if(H>0&&W*9>H*16)
                Player->Lens->SetFieldOfView(FMath::RadiansToDegrees(2*FMath::Atan(.543f*W*9.f/(H*16.f))));
        }
    }
    HP=100;
    Age=Moving=Status=Down=Recoil=Impact=Turn=Poison=0;
    bMiss=bEvaded=bStruck=false;
    Hinge->SetVisibility(true,true);
    ClearSpell();
    Cover->SetStaticMesh(DreamGear::Mesh(*FString::Printf(TEXT("Binding%d"),Subject)));
    const auto Color=Archive::Hue(Leaf());
    Lantern->SetLightColor(Color);
    for(auto& P:Tinted)
    {
        DreamGear::Paint(P,Color,P==Halo?.96f:P==Dial?.54f:P==Eye?4.f:2.25f,P->GetMaterialIndex(TEXT("M_BookLamp")));
        DreamGear::Paint(P,Color,1,P->GetMaterialIndex(TEXT("M_BookThread")));
    }
    DreamGear::Paint(Halo,Color,.38f);
    Body->SetCollisionEnabled(Trial?ECollisionEnabled::QueryOnly:ECollisionEnabled::NoCollision);
    if(!bCampus)
    {
        SetActorLocation(Archive::Base+FVector(Trial?246:155,0,161));
        Position(0);
    }
}
void ADreamBook::CycleTest()
{
    if(!bTrial)return;
    auto* Gear=Player->Gear.Get();
    if(Cursed(8)){Gear->Energy=StoredEnergy;Gear->bEnergySealed=false;}
    if(Gear->TargetUp())Gear->Practice();
    Test=Test==ETest::Combat?ETest::Dummy:Test==ETest::Dummy?ETest::Range:ETest::Combat;
    HP=Gear->Health=100;
    Age=Down=Status=Impact=Recoil=0;
    bMiss=bEvaded=bStruck=false;
    ClearSpell();
    const bool Empty=Test==ETest::Range;
    Body->SetCollisionEnabled(Empty?ECollisionEnabled::NoCollision:ECollisionEnabled::QueryOnly);
    Hinge->SetVisibility(!Empty,true);
    TInlineComponentArray<UPointLightComponent*> Lamps(this);
    for(auto* Lamp:Lamps)Lamp->SetVisibility(!Empty);
    SetActorLocation(Archive::Base+FVector(156,0,161));
    if(!Empty)Position(0);
}
bool ADreamBook::Strike(float Damage)
{
    if(!bTrial||Test==ETest::Range||Down>0||Damage<=0)return false;
    Recoil=.26f;
    HP=FMath::Max(0.f,HP-Damage);
    if(HP<=0)
    {
        Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Down=2.3f;
        ClearSpell();
    }
    return true;
}
FVector ADreamBook::PlayerHeart() const
{
    return Player->GetActorLocation()+FVector(0,0,43-Player->BaseAdjustment()*.45);
}
bool ADreamBook::Visible(const FVector& Target) const
{
    const FCollisionQueryParams Q(SCENE_QUERY_STAT(BookSight),false,Player);
    return !GetWorld()->LineTraceTestByChannel(GetActorLocation(),Target,ECC_Pawn,Q);
}
void ADreamBook::ResetAttack()
{
    Age=Impact=Status=Poison=0;
    bStruck=bEvaded=bMiss=false;
    ClearSpell();
}
void ADreamBook::PlaceOnCampus(const FVector& Spot,bool Fixed,int Order)
{
    ResetAttack();
    Delay=Fixed?0.f:.28f*(Order%9);
    Moving=.38f*Order;
    Test=Fixed?ETest::Dummy:ETest::Combat;
    Anchor=Spot;
    Separation=FVector::ZeroVector;
    Trail.Reset();
    Trail.Add(PlayerHeart());
    SetActorLocation(Spot);
    Position(0);
}
void ADreamBook::Follow(float Dt)
{
    if(Test==ETest::Dummy||Player->Gear->IsInvisible()||Down>0||Dt<=0)return;
    const FVector Target=PlayerHeart();
    // Follow the walker's recent turns and stair landings. Re-test the edges as
    // doors move, and discard old waypoints once the shortcut is open again.
    const FCollisionQueryParams Q(SCENE_QUERY_STAT(BookFlight),false,Player);
    const auto Hull=FCollisionShape::MakeSphere(21.f);
    auto Clear=[&](const FVector& To)
    {
        return !GetWorld()->SweepTestByChannel(Anchor,To,FQuat::Identity,ECC_Pawn,Hull,Q);
    };
    const bool Direct=Clear(Target);
    if(Direct)Trail.Reset();
    if(Trail.IsEmpty()||FVector::DistSquared(Trail.Last(),Target)>36.*36.)
    {
        if(Trail.Num()>=144)Trail.RemoveAt(0,1,EAllowShrinking::No);
        Trail.Add(Target);
    }
    if(Age>=Wind&&Age<Release+Leaf().Flight)return;
    FVector Goal=Target;
    if(!Direct)
    {
        while(Trail.Num()>1&&(FVector::DistSquared(Anchor,Trail[0])<22.*22.||Clear(Trail[1])))
            Trail.RemoveAt(0,1,EAllowShrinking::No);
        Goal=Trail[0];
    }
    else
    {
        const float T=Moving*Leaf().Tempo;
        const FVector Away=(Anchor-Target).GetSafeNormal2D(UE_SMALL_NUMBER,GetActorForwardVector());
        const FVector Side=FVector::CrossProduct(FVector::UpVector,Away);
        Goal+=Away*(202+56*FMath::Cos(T*.95f))+Side*(31*FMath::Sin(T*1.41f));
        Goal.Z+=19;
    }
    const double Speed=FMath::Clamp((Goal-Anchor).Size()*3.,90.,483.);
    const FVector Step=FMath::VInterpConstantTo(Anchor,Goal,Dt,Speed)-Anchor+Separation*Dt;
    if(Step.IsNearlyZero())return;
    FHitResult Block;
    if(!GetWorld()->SweepSingleByChannel(Block,Anchor,Anchor+Step,FQuat::Identity,ECC_Pawn,Hull,Q))
        Anchor+=Step;
    else if(Block.bStartPenetrating)
    {
        // A moving door can overlap the book between two flight steps.
        const FVector Outside=Anchor+Block.Normal*(Block.PenetrationDepth+.5f);
        if(!GetWorld()->OverlapBlockingTestByChannel(Outside,FQuat::Identity,ECC_Pawn,Hull,Q))Anchor=Outside;
    }
    else
    {
        // Slide around the door frame or rise over a desk. Never move a book
        // through a shut door just because the player is on the other side.
        const FVector Slide=FVector::VectorPlaneProject(Step,Block.Normal);
        if(Slide.SizeSquared()>Step.SizeSquared()*.09&&Clear(Anchor+Slide))Anchor+=Slide;
        else if(!Direct&&Anchor.Z<Target.Z+68.)
        {
            const FVector Lift=FVector::UpVector*Dt*153.;
            if(Clear(Anchor+Lift))Anchor+=Lift;
        }
    }
}
void ADreamBook::Position(float Dt)
{
    const float T=Moving*Leaf().Tempo;
    const float Charge=Archive::Ramp((Age-Wind)/(Release-Wind));
    const float Fold=Charge*(1-Archive::Ramp((Age-Release)/.32f));
    const float Beat=FMath::Sin(T*5.6f+Subject*.7f)*.74f+FMath::Sin(T*11.2f)*.13f;
    const float Burst=FMath::Sin(PI*FMath::Clamp((Age-Release)/.51f,0.f,1.f));
    const float Stun=Recoil/.26f;
    const float Break=Down>0?Archive::Ramp((2.3f-Down)/.59f):0.f;
    const float Width=1-Break;
    FVector Here=Archive::Base+FVector(182+3.7*FMath::Sin(T*1.6f),7.3*FMath::Sin(T*.92f),165+3*Beat);
    FRotator Face(4*FMath::Sin(T*.89f),13*FMath::Sin(T*1.22f+.7f)+Turn,5.7*FMath::Cos(T*1.14f));
    if(bCampus)
    {
        Follow(Dt);
        Here=Anchor;
        if(Test!=ETest::Dummy)
        {
            const FVector Hover(0,0,9*Beat+5*FMath::Sin(T*1.4f));
            const FCollisionQueryParams Q(SCENE_QUERY_STAT(BookHover),false,Player);
            if(!GetWorld()->SweepTestByChannel(Here,Here+Hover,FQuat::Identity,ECC_Pawn,
                FCollisionShape::MakeSphere(20.f),Q))Here+=Hover;
        }
        Face.Yaw=Player->Gear->IsInvisible()?GetActorRotation().Yaw:(Here-PlayerHeart()).Rotation().Yaw;
    }
    else if(bTrial)
    {
        const FVector Target=Player->GetActorLocation();
        const FVector Delta=(GetActorLocation()-Target).GetSafeNormal2D();
        const FVector Side=FVector::CrossProduct(FVector::UpVector,Delta);
        const FVector Desired=Target+Delta*(195+97*FMath::Cos(T*1.23f))+Side*(37*FMath::Sin(T*1.41f));
        Here=GetActorLocation();
        if(Test==ETest::Combat&&!Player->Gear->IsInvisible()&&Age<Wind&&Down<=0)
            Here=FMath::VInterpConstantTo(Here,Desired,Dt,132);
        FVector Offset=(Here-Archive::Base);Offset.Z=0;
        Here=Archive::Base+Offset.GetClampedToMaxSize(493);
        Here.Z+=Test==ETest::Dummy?161:152+9*Beat+11*FMath::Sin(T*1.4f);
        Face.Yaw=Player->Gear->IsInvisible()?GetActorRotation().Yaw:Delta.Rotation().Yaw;
    }
    SetActorLocationAndRotation(Here,FRotator(0,Face.Yaw,0));
    Face.Yaw=0;
    Face.Roll+=Stun*19+Break*194+Fold*(Subject==1?57:Subject==2?-36:Subject==7?25:12);
    Face.Pitch+=Stun*22-Fold*17+Burst*23;
    Hinge->SetRelativeLocationAndRotation(FVector(Stun*12+Fold*9-14*Burst,0,Fold*6-Break*39),Face);
    Hinge->SetRelativeScale3D(FVector(FMath::Max(.001f,Width)));
    Hinge->SetVisibility(Width>.001f,true);
    const float Blink=FMath::Pow(FMath::Abs(FMath::Cos(T*1.09f+1)),58.f);
    Eye->SetRelativeLocation(FVector(-4.69,-.68*FMath::Sin(T*2.5),-2.4+.41*Beat));
    Eye->SetRelativeScale3D(FVector(1,1+Fold*.24f,(1-.94f*Blink)*(1+.18f*Fold)));
    for(int I=0;I<2;I++)
    {
        const int S=I?1:-1;
        constexpr float FeatherAngles[]={-3,11,-8,6,12,-7,0,8,-9};
        constexpr float WingSpan[]={1,.86f,1.06f,1.1f,.88f,1.f,.92f,1.07f,1.f};
        Wings[I]->SetRelativeLocationAndRotation(FVector(1,S*10.33,4),
            FRotator(0,S*(Beat*17+18+Fold*39-Burst*46),S*(FeatherAngles[Subject]-Beat*14+Fold*16-Burst*25)));
        Wings[I]->SetRelativeScale3D(FVector(1,WingSpan[Subject],.94f));
        Tail[I]->SetRelativeLocationAndRotation(FVector(0,S*6,-13),FRotator(-13+Beat*12,17*S,S*(14+7*FMath::Sin(T*3+I))));
    }
    Dial->SetRelativeLocationAndRotation(FVector(7,0,0),FRotator(0,0,T*17+Fold*107));
    Dial->SetRelativeScale3D(FVector(.79+.27*Fold));
    Halo->SetRelativeLocation(FVector(6,0,0));Halo->SetRelativeScale3D(FVector(45+Fold*33));
    Lantern->SetIntensity(Width*(16+Fold*54+Stun*38));
    for(int I=0;I<12;I++)
    {
        const float A=I*2.399963f+T*(.36f+.023f*I);
        const float R=(38+8*FMath::Sin(2*A+T*.81f))*(1-.57f*Fold+Break*2);
        Leaves[I]->SetRelativeLocationAndRotation(FVector(9+13*FMath::Sin(A*2.11),R*FMath::Cos(A),R*.74*FMath::Sin(A)),
            FRotator(A*153,A*94,A*62));
        Leaves[I]->SetRelativeScale3D(FVector(.31+.23*(I%4)));
    }
}

void ADreamBook::Inflict()
{
    if(bStruck||bMiss)return;
    auto* Gear=Player->Gear.Get();
    bMiss=true; // The shield also consumes the strike.
    if(!Gear->Active()||Gear->IsInvisible()||Gear->bWheel||(bCampus&&!Visible(PlayerHeart())))return;
    if(Player->TakeDamage(Leaf().Damage,FDamageEvent(),nullptr,this)<=0)return;
    Status=Leaf().Duration;Impact=.59f;
    bStruck=true;Poison=0;
    if(!bCampus&&Subject==8){StoredEnergy=Gear->Energy;Gear->Energy=0;Gear->bEnergySealed=true;}
}
void ADreamBook::Attack(float T,float Previous)
{
    // Lock once on wind-up. A ray and its hit test always share the same ends.
    const FVector Up=FVector::UpVector;
    const FVector Fwd=(Lock-Origin).GetSafeNormal2D();
    const FVector Side=FVector::CrossProduct(Fwd,Up);
    const FVector P=Player->GetActorLocation();
    const FVector Foot=P-FVector(0,0,89-Player->BaseAdjustment());
    const FVector Floor(Lock.X,Lock.Y,FloorZ+3);
    const FVector Heart=PlayerHeart();
    const float U=FMath::Clamp(T,0.f,1.f),V=FMath::Clamp(Previous,0.f,1.f);
    const float Rise=FMath::Sin(U*PI);
    const bool NearFloor=FMath::Abs(Foot.Z-Floor.Z)<53;
    auto Beam=[&](int I,FVector A,FVector B,float Wide)
    {
        auto* C=Rays[I].Get();
        C->SetVisibility(true);
        C->SetWorldLocationAndRotation(A,(B-A).Rotation());
        C->SetWorldScale3D(FVector((B-A).Size(),Wide,Wide));
    };
    auto Bolt=[&](int I,FVector A,FVector B,float Scale)
    {
        auto* C=Nibs[I].Get();
        C->SetVisibility(true);C->SetWorldLocationAndRotation(B,(A-B).Rotation());
        C->SetWorldScale3D(FVector(Scale));
    };
    auto Hit=[&](FVector A,FVector B,double Radius)
    {
        if(FMath::PointDistToSegment(Heart,A,B)<Radius)Inflict();
    };
    auto Warning=[&](FVector Where,float Range)
    {
        Circle->SetVisibility(true);
        Circle->SetWorldLocationAndRotation(Where,FRotator(90,Moving*87,0));
        Circle->SetWorldScale3D(FVector(Range/32));
    };
    ClearSpell();
    if(T<0)
    {
        if(Subject==6)Warning(FVector(Origin.X,Origin.Y,Floor.Z),46);
        else if(Subject>=4)Warning(Floor,Subject==4?99.f:Subject==5?91.f:Subject==7?119.f:103.f);
        else
        {
            for(int I=0;I<(Subject==1?3:Subject==2?2:1);I++)
            {
                const FVector End=Lock+Side*(Subject==1?(I-1)*93:Subject==2?(I?86:-86):0);
                Beam(I,Origin,FMath::Lerp(Origin,End,.85f),.31f);
            }
        }
        return;
    }
    if(T>1&&Previous>=1&&Subject!=4)return;
    switch(Subject)
    {
    case 0:case 1:case 2:
        for(int I=0;I<(Subject==1?3:Subject==2?2:1);I++)
        {
            auto Path=[&](float X)
            {
                const float Arc=FMath::Sin(PI*X);
                const double Offset=Subject==2?(I?1:-1)*Arc*114:Subject==1?(I-1)*93*X:0;
                return FMath::Lerp(Origin,Lock,double(X))+Side*Offset+Up*Arc*(Subject==2?55:17);
            };
            FVector A=Path(V),B=Path(U);
            Bolt(I,A,B,Subject==0?2.4f:1.3f);
            Beam(I,Path(FMath::Max(U-.23f,0.f)),B,Subject==0?4:1.6);
            Hit(A,B,Subject==0?44:36);
        }
        break;
    case 3:
        for(int I=0;I<12;I++)
        {
            auto Node=[&](int K)
            {
                return FMath::Lerp(Origin,Lock,K/12.)+(K==0||K==12?FVector::ZeroVector:
                    Side*FMath::Cos(K*17+U*42)*11+Up*FMath::Sin(K*9+U*37)*14);
            };
            Beam(I,Node(I),Node(I+1),.7+2.2*Rise);
        }
        Hit(Origin,Lock,47);
        break;
    case 4:
        Warning(Floor,99);
        if(T<1)
        {
            auto B=FMath::Lerp(Origin,Floor,double(U))+Up*Rise*97;
            Bolt(0,B+Up,B,2.27f);
        }
        else
        {
            for(int I=0;I<10;I++)
            {
                float A=I*2.4f+T*2;
                FVector B=Floor+(Fwd*FMath::Cos(A)+Side*FMath::Sin(A))*(34+5*I);
                Bolt(I,B,B+Up*(10+7*FMath::Sin(12*T+I)),.81f);
            }
            if(NearFloor&&FVector::Dist2D(P,Floor)<99)Inflict();
        }
        break;
    case 5:
        Warning(Floor,91);
        for(int I=0;I<10;I++)
        {
            float A=I*PI*.2f;
            FVector Root=Floor+FVector(FMath::Sin(A),FMath::Cos(A),0)*87;
            FVector Thorn=FMath::Lerp(Root,Floor,double(U*.84f))+Up*Archive::Ramp((U-.32f)*1.5f)*(147+25*FMath::Sin(I*3.f));
            Beam(I,Root,Thorn,2.7f);Bolt(I,Root,Thorn,1.38f);
        }
        if(U>.64f&&NearFloor&&FVector::Dist2D(P,Floor)<91)Inflict();
        break;
    case 6:
        {
            const FVector Core(Origin.X,Origin.Y,Floor.Z+29);
            const double Size=FVector::Dist2D(Core,Floor)+220;
            const double Distance=FVector::Dist2D(P,Core);
            Warning(Core,12+Size*U);
            if(NearFloor&&Distance<Size*U+33&&Distance>=Size*V-25)Inflict();
        }
        break;
    case 7:
        Warning(Floor,119);
        for(int I=0;I<7;I++)
        {
            float A=I*PI/3;
            FVector B=Floor+Up*(730*(1-U*U)+19)+FVector(FMath::Cos(A),FMath::Sin(A),0)*(I?87:0);
            Beam(I,B,B+Up*174,I?2.5:7);Bolt(I,B+Up,B,I?2.6:5.1);
        }
        if(U>.945f&&FVector::Dist2D(P,Floor)<119&&FMath::Abs(Foot.Z-Floor.Z)<167)Inflict();
        break;
    case 8:
        for(int I=0;I<12;I++)
        {
            FVector Edge=Floor+Up*(23+I%6*32)+Side*((I<6?1:-1)*(171-170*U));
            Beam(I,Edge-Fwd*103,Edge+Fwd*103,2.5);
            Bolt(I,Edge,Edge+Side*(I<6?-8:8),1);
        }
        if(FMath::Abs((P-Floor).Dot(Fwd))<103&&FMath::Abs(Foot.Z-Floor.Z)<181)
        {
            const double D=FMath::Abs((P-Floor).Dot(Side));
            if(D<=191-170*V&&D>=151-170*U)Inflict();
        }
        break;
    }
}
void ADreamBook::Demonstrate()
{
    // Pull the observer out of the target before the telegraph. This keeps
    // the entire arena in view for ground hazards and the returning volleys.
    const float End=Release+Leaf().Flight+(Subject==4?1.72f:0.f);
    const float Blend=Archive::Ramp((Age-2.24f)/1.35f)*(1-Archive::Ramp((Age-End-.46f)/1.22f));
    Player->Lens->ClearAdditiveOffset();
    AimPoint->SetVisibility(Blend>.19f);
    if(Blend<=0)return;
    const FVector Offset=(Subject<4?FVector(-151,-369,159):FVector(-179,-422,197))*Blend;
    const FVector Focus=FMath::Lerp(FVector(182,0,0),FVector(84,-24,Subject<4?-22:-67),double(Blend));
    Player->Lens->AddAdditiveOffset(FTransform((Focus-Offset).Rotation(),Offset),0);
    AimPoint->SetWorldLocationAndRotation(Archive::Base+FVector(0,0,134),FRotator(-12,109,Impact*53));
    AimPoint->SetWorldScale3D(FVector(Archive::Ramp((Blend-.18f)*3)*(1+Impact*.56f)));
}
void ADreamBook::Advance(float Dt)
{
    auto* Gear=Player->Gear.Get();
    if(Gear->bWheel||Test==ETest::Range)return;
    Moving+=Dt;
    Recoil=FMath::Max(0.f,Recoil-Dt);Impact=FMath::Max(0.f,Impact-Dt);
    if(Status>0)
    {
        if(Subject==4)
        {
            Poison+=FMath::Min(Status,Dt);
            if(Poison>.998f){Poison-=1;Player->TakeDamage(4,FDamageEvent(),nullptr,this);}
        }
        if(!bCampus&&Subject==8)Gear->Energy=0;
        Status=FMath::Max(0.f,Status-Dt);
        if(!bCampus&&Status<=0&&Subject==8){Gear->Energy=StoredEnergy;Gear->bEnergySealed=false;}
    }
    if(Down>0)
    {
        Down=FMath::Max(0.f,Down-Dt);
        if(Down<=0)
        {
            HP=100;Age=0;bStruck=bEvaded=bMiss=false;
            Body->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
        }
        Position(Dt);return;
    }
    if(Test==ETest::Dummy){Position(Dt);return;}
    if(bCampus&&Age<Wind)
    {
        Delay=FMath::Max(0.f,Delay-Dt);
        if(Delay>0||Gear->IsInvisible()||FVector::DistSquared(GetActorLocation(),PlayerHeart())>520.*520.||
            !Visible(PlayerHeart()))
        {
            Age=0;
            Position(Dt);
            return;
        }
    }
    const float Prev=Age;
    Age+=Dt;
    Position(Dt);
    if(!bTrial)Demonstrate();
    if(Age<Wind)return;
    if(Prev<Wind)
    {
        bMiss=Gear->IsInvisible();
        Lock=PlayerHeart();
        Origin=GetActorLocation();
        FloorZ=Archive::Base.Z;
        if(bCampus)
        {
            FHitResult Ground;
            const FCollisionQueryParams Q(SCENE_QUERY_STAT(BookGround),false,Player);
            if(GetWorld()->LineTraceSingleByChannel(Ground,Lock,Lock-FVector(0,0,362),ECC_Pawn,Q))
                FloorZ=Ground.ImpactPoint.Z;
            else if(Subject>=4)bMiss=true;
        }
    }
    const float Stop=Release+Leaf().Flight+(Subject==4?1.72f:0);
    if(!bMiss&&(Gear->IsInvisible()||(bCampus&&!Visible(Lock))))bMiss=true;
    if(Age>=Release&&Prev<Release)Origin=GetActorLocation();
    if(Age<Stop&&(!bMiss||bStruck))
        Attack((Age-Release)/Leaf().Flight,(Prev-Release)/Leaf().Flight);
    else ClearSpell();
    if(Age>=Stop&&!bStruck)bEvaded=true;
    if(Age>Stop+1.92f)
    {
        if(!bTrial)Gear->Health=100;
        Age=0;bMiss=bStruck=bEvaded=false;
    }
}

void ACampusGuide::BeginBooks()
{
    if(!Walker||bDemo)return;
    auto* Gear=Walker->Gear.Get();
    DemoStop=LastStop;
    DemoLight=TimeOfDay;
    DemoAmmo.Reset();
    DemoAmmo.Append(Gear->Ammo,DreamGear::Count);
    Gear->BeginDemoBag();
    DemoLoot.Reset();
    bDemo=true;
    bDummy=bFreeze=false;
    SceneSubject=0;
    Visit(DemoStop);
    for(int I=DreamGear::Kite;I<=DreamGear::Dusk;I++)Gear->Ammo[I]=DreamGear::Item(I).Capacity;
    LastReader=Walker->GetActorLocation();
}
void ACampusGuide::EndBooks()
{
    if(!bDemo)return;
    auto* Gear=Walker->Gear.Get();
    if(Gear->bWheel)ToggleGearList(false);
    if(Books)LeavePreview();
    ClearMonsters();
    ClearLootActors();
    Gear->Suspend(true);
    Gear->SmokeBlind=0;
    for(int I=0;I<DreamGear::Count;I++)Gear->Ammo[I]=DemoAmmo[I];
    DemoAmmo.Reset();
    Gear->EndDemoBag();
    bDemo=bDummy=bFreeze=bQuiet=false;
    HomeChoice=int(DreamMenu::EEntry::Demo);
    LastStop=DemoStop;
    Zoom=82;
    NoticeTime=HintTime=0;
    TimeLight(DemoLight);
    SetPage(ECampusPage::Cover);
}
void ACampusGuide::ChooseSubject(int Which)
{
    SceneSubject=DreamMenu::Wrap(Which,ADreamBook::Count);
}
bool ACampusGuide::MonsterSpot(FVector& Spot,const ADreamBook* Ignore) const
{
    // Cast from the body, so leaning a camera around a corner cannot place a
    // monster through the wall. Prefer clear space directly in front of the eyes.
    const FVector Start=Walker->GetActorLocation()+FVector(0,0,43-Walker->BaseAdjustment()*.45);
    const FCollisionQueryParams Q(SCENE_QUERY_STAT(BookSpawn),false,Walker);
    const auto Hull=FCollisionShape::MakeSphere(23.f);
    const double Yaw=GetControlRotation().Yaw;
    for(double Radius:{318.,204.,435.,128.,545.})
        for(int I=0;I<16;I++)
        {
            const double Angle=Yaw+(I%2?1:-1)*((I+1)/2)*22.5;
            const FVector To=Start+FRotator(0,Angle,0).Vector()*Radius+FVector(0,0,23);
            if(GetWorld()->SweepTestByChannel(Start,To,FQuat::Identity,ECC_Pawn,Hull,Q))continue;
            bool Occupied=false;
            for(const auto& Other:Monsters)
                if(Other!=Ignore&&FVector::DistSquared(To,Other->GetActorLocation())<91.*91.)
                {
                    Occupied=true;break;
                }
            if(!Occupied){Spot=To;return true;}
        }
    return false;
}
bool ACampusGuide::AddMonster()
{
    if(!bDemo||Books||Page!=ECampusPage::Walk||bFree)return false;
    FVector Spot;
    if(!MonsterSpot(Spot))return false;
    auto* Spirit=GetWorld()->SpawnActor<ADreamBook>();
    if(!Spirit)return false;
    Spirit->Open(Walker,true);
    if(Spirit->Complete())Spirit->Choose(SceneSubject,true);
    if(!Spirit->Complete()){Spirit->Destroy();return false;}
    Spirit->PlaceOnCampus(Spot,bDummy,Monsters.Num());
    Monsters.Add(Spirit);
    LastReader=Walker->GetActorLocation();
    return true;
}
void ACampusGuide::ClearMonsters()
{
    for(auto& Spirit:Monsters)if(IsValid(Spirit))Spirit->Destroy();
    Monsters.Reset();
    UpdateSeal();
}
void ACampusGuide::RegroupMonsters()
{
    LastReader=Walker->GetActorLocation();
    for(int I=0;I<Monsters.Num();I++)
    {
        auto* Spirit=Monsters[I].Get();
        FVector Spot;
        if(MonsterSpot(Spot,Spirit))Spirit->PlaceOnCampus(Spot,bDummy,I);
        else Spirit->ResetAttack();
    }
    UpdateSeal();
}
void ACampusGuide::ToggleDummy()
{
    bDummy=!bDummy;
    for(int I=0;I<Monsters.Num();I++)
    {
        auto* Spirit=Monsters[I].Get();
        Spirit->PlaceOnCampus(Spirit->GetActorLocation(),bDummy,I);
    }
    UpdateSeal();
}
void ACampusGuide::ToggleFreeze()
{
    bFreeze=!bFreeze;
    if(bFreeze)
    {
        for(auto& Spirit:Monsters)Spirit->ResetAttack();
        UpdateSeal();
    }
}
bool ACampusGuide::Cursed(int Subject) const
{
    if(bFree)return false;
    if(Books)return Books->Cursed(Subject);
    for(const auto& Spirit:Monsters)if(Spirit->Cursed(Subject))return true;
    return false;
}
void ACampusGuide::UpdateSeal()
{
    // More than one politics book can seal the same player. Only the first
    // saves energy and only the last restores it.
    auto* Gear=Walker->Gear.Get();
    Gear->bEnergySealed=Cursed(8);
    if(Gear->bEnergySealed)
    {
        if(SealedEnergy==INDEX_NONE)SealedEnergy=Gear->Energy;
        Gear->Energy=0;
    }
    else if(SealedEnergy!=INDEX_NONE)
    {
        Gear->Energy=SealedEnergy;
        SealedEnergy=INDEX_NONE;
    }
}
void ACampusGuide::AdvanceMonsters(float Dt)
{
    auto* Gear=Walker->Gear.Get();
    if(Page!=ECampusPage::Walk||bFree||Gear->bWheel||Books)return;
    const FVector Here=Walker->GetActorLocation();
    if(FVector::DistSquared(Here,LastReader)>700.*700.)RegroupMonsters();
    LastReader=Here;
    // Freezing the opponents still allows a player to drink and respawn.
    if(!bFreeze)for(auto& Spirit:Monsters)
    {
        FVector Push=FVector::ZeroVector;
        for(const auto& Other:Monsters)
        {
            if(Other==Spirit||Other->Down>0)continue;
            const FVector Delta=Spirit->GetActorLocation()-Other->GetActorLocation();
            if(Delta.SizeSquared()<112.*112.)Push+=Delta.GetSafeNormal2D()*(112.-Delta.Size())*3.;
        }
        Spirit->Separate(Push.GetClampedToMaxSize(174.));
        const float Earlier=Spirit->Age;
        const bool Hit=Spirit->bStruck;
        Spirit->Advance(Dt);
        if(Earlier<ADreamBook::Wind&&Spirit->Age>=ADreamBook::Wind)MenuTone(8);
        if(Earlier<ADreamBook::Release&&Spirit->Age>=ADreamBook::Release)MenuTone(9);
        if(Spirit->bStruck&&!Hit)MenuTone(10);
    }
    UpdateSeal();
    if(Gear->Health<=0)
    {
        Gear->Health=100;
        RegroupMonsters();
        Message(TEXT("生命值已恢复，书灵重新就位"),2.f);
    }
}
void ACampusGuide::PreviewBooks()
{
    if(!bDemo||Books||bFree)return;
    Books=GetWorld()->SpawnActor<ADreamBook>();
    if(!Books)return;
    Books->Open(Walker);
    if(!Books->Complete())
    {
        Books->Destroy();Books=nullptr;
        Message(TEXT("藏书阁资源未能载入"));return;
    }
    auto* Gear=Walker->Gear.Get();
    if(Gear->bWheel)ToggleGearList(false);
    PreviewStart=Walker->GetActorLocation()+FVector(0,0,Walker->BaseAdjustment());
    PreviewLook=GetControlRotation();
    PreviewSlot=Gear->Selected;
    Gear->BeginPreviewBag();
    PreviewZoom=Zoom;
    bPreviewAtLake=bInLakeStudy;
    if(bPreviewAtLake)SetLakeStudy(false);
    NoticeTime=HintTime=TravelFade=0;
    const int SavedTime=TimeOfDay;
    TimeLight(3);TimeOfDay=SavedTime;
    LastGround=Archive::Stand;
    Books->Choose(SceneSubject,false);
}
void ACampusGuide::LeavePreview()
{
    if(!Books)return;
    auto* Gear=Walker->Gear.Get();
    if(Gear->bWheel)ToggleGearList(false);
    Gear->Suspend(true);
    Gear->SmokeBlind=0;
    for(int I=0;I<DreamGear::Count;I++)Gear->Ammo[I]=Books->SavedAmmo[I];
    ChooseSubject(Books->Subject);
    Books->Destroy();Books=nullptr;
    TimeLight(TimeOfDay);
    if(bPreviewAtLake)SetLakeStudy(true);
    Walker->Place(PreviewStart,PreviewLook);
    LastReader=LastGround=PreviewStart;
    Zoom=PreviewZoom;
    Walker->Lens->SetFieldOfView(Zoom);
    Gear->Resume();
    Gear->EndPreviewBag();
    UpdateSeal();
    Gear->Select(PreviewSlot,true);
    TravelFade=.2f;
}
void ACampusGuide::BookFrame(float Dt)
{
    auto* Gear=Walker->Gear.Get();
    auto Press=[this](FKey K){return WasInputKeyJustPressed(K);};
    if(Gear->bWheel){GearInput(Dt);return;}
    if(Press(EKeys::Escape)||Press(EKeys::Gamepad_FaceButton_Right))
    {
        if(Books)LeavePreview();else EndBooks();
        return;
    }
    if(!Books)
    {
        Explore(Dt);
        AdvanceMonsters(FMath::Min(Dt,.086f));
        return;
    }
    if((Press(EKeys::Enter)&&!IsInputKeyDown(EKeys::LeftAlt)&&!IsInputKeyDown(EKeys::RightAlt))||Press(EKeys::Gamepad_FaceButton_Bottom))
    {
        Zoom=82;Books->Choose(Books->Subject,!Books->bTrial);MenuTone(1);return;
    }
    if(!Books->bTrial)
    {
        int Step=int(Press(EKeys::Right)||Press(EKeys::D)||Press(EKeys::Gamepad_DPad_Right))-
            int(Press(EKeys::Left)||Press(EKeys::A)||Press(EKeys::Gamepad_DPad_Left));
        if(Step){Books->Choose(Books->Subject+Step,false);MenuTone(0);return;}
        if(Press(EKeys::SpaceBar))Books->bFrozen=!Books->bFrozen;
        if(Press(EKeys::R)){Books->Choose(Books->Subject,false);return;}
        if(IsInputKeyDown(EKeys::LeftMouseButton))
        {
            float DX,DY;GetInputMouseDelta(DX,DY);
            Books->Turn=FRotator::NormalizeAxis(Books->Turn+DX*.39f);
        }
        else Books->Turn=FMath::FInterpTo(Books->Turn,0.f,Dt,5.f);
    }
    else
    {
        if(Press(EKeys::F1)){Books->CycleTest();MenuTone(1);return;}
        const bool Upright=Books->Down<=0;
        Explore(Dt);
        if(Upright&&Books->Down>0)MenuTone(11);
        FVector Delta=Walker->GetActorLocation()-Archive::Base;
        if(Delta.SizeSquared2D()>340.*340.)
        {
            Delta=Delta.GetClampedToMaxSize2D(340.);
            Walker->SetActorLocation(Archive::Base+Delta);
        }
        if(Delta.Z<-2||Gear->Health<=0){Books->Choose(Books->Subject,true);return;}
    }
    const float Earlier=Books->Age;
    const bool Hit=Books->bStruck;
    Books->Advance(Books->bFrozen?0.f:FMath::Min(Dt,.086f));
    if(Earlier<ADreamBook::Wind&&Books->Age>=ADreamBook::Wind)MenuTone(8);
    if(Earlier<ADreamBook::Release&&Books->Age>=ADreamBook::Release)MenuTone(9);
    if(Books->bStruck&&!Hit)MenuTone(10);
}
