#include "DreamGear.h"
#include "Camera/CameraComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/CapsuleComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/AssetManager.h"
#include "Engine/StreamableManager.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Engine/World.h"

namespace DreamGear
{
    static FSoftObjectPath PropPath(const TCHAR* Name)
    {
        return FSoftObjectPath(FString::Printf(TEXT("/Game/Campus/Props/SM_%s.SM_%s"),Name,Name));
    }
    const FItem& Item(int Index)
    {
        static const FItem Items[]={
            {TEXT("空手"),TEXT("游览"),nullptr,TEXT("收起手中物件，恢复游览镜头"),0,0,0,0,0},
            {TEXT("纸鸢 K-17"),TEXT("手枪"),TEXT("Kite"),TEXT("轻巧的半自动手枪，后坐力较小"),15,.166f,1.22f,.38f,1.33f},
            {TEXT("玄鸦 R-45"),TEXT("手枪"),TEXT("Rook"),TEXT("银灰长套筒，射击后需要更长时间恢复准星"),8,.32f,2.13f,.26f,1.58f},
            {TEXT("芦影 R-16"),TEXT("步枪"),TEXT("Reed"),TEXT("轻型自动步枪，适合短促连射"),28,.095f,.84f,.47f,1.86f},
            {TEXT("暮隼 M-41"),TEXT("步枪"),TEXT("Dusk"),TEXT("配备高倍率瞄具的单发步枪"),12,.44f,1.68f,.14f,2.17f},
            {TEXT("鸣雷"),TEXT("投掷"),TEXT("Pulse"),TEXT("弹跳后迸发冲击波，高抛可越过低墙"),0,.83f,0,0,0},
            {TEXT("流岚"),TEXT("投掷"),TEXT("Mist"),TEXT("散开一团带光的烟雾，低抛可沿地面弹跳"),0,1.02f,0,0,0},
            {TEXT("力场符"),TEXT("护身"),TEXT("Ward"),TEXT("在身外结成护罩，抵消冲击"),0,0,0,0,0},
            {TEXT("速度符"),TEXT("疾行"),TEXT("Swift"),TEXT("步行与奔跑速度提升，持续十二秒"),0,0,0,0,0},
            {TEXT("跳跃符"),TEXT("轻身"),TEXT("Vault"),TEXT("提高起跳高度，持续十二秒"),0,0,0,0,0},
            {TEXT("穿墙符"),TEXT("穿行"),TEXT("Veil"),TEXT("短暂穿过障碍，再次使用可提前返回实体"),0,0,0,0,0},
            {TEXT("青篁扫帚"),TEXT("近战"),TEXT("Broom"),TEXT("短促横扫，重击可扫过更宽的扇面"),0,.46f,1.32f,.0f,.0f},
            {TEXT("羽毛球拍"),TEXT("近战"),TEXT("Racket"),TEXT("轻击快速抽打，重击抬腕扣杀"),0,.31f,.86f,.0f,.0f},
            {TEXT("照夜剑"),TEXT("近战"),TEXT("Sword"),TEXT("轻击斜斩，重击踏前下劈，触及更远"),0,.68f,1.74f,.0f,.0f},
        };
        static_assert(UE_ARRAY_COUNT(Items)==Count);
        return Items[FMath::Clamp(Index,0,int(Count)-1)];
    }
    const FLinearColor& Hue(int I)
    {
        static const FLinearColor Colors[]={
            FLinearColor(.7f,.58f,.37f),FLinearColor(.72f,.66f,.49f),FLinearColor(.85f,.64f,.43f),FLinearColor(.73f,.82f,.79f),FLinearColor(.75f,.48f,.2f),
            FLinearColor(1,.38f,.07f),FLinearColor(.166f,.81f,.91f),FLinearColor(.211f,.84f,1),FLinearColor(1,.59f,.126f),FLinearColor(.437f,.92f,.327f),FLinearColor(.736f,.435f,1),
            FLinearColor(.73f,.86f,.54f),FLinearColor(.91f,.68f,.34f),FLinearColor(.57f,.70f,1.f)
        };
        return Colors[FMath::Clamp(I,0,int(Count)-1)];
    }
    UStaticMesh* Mesh(const TCHAR* Name)
    {
        if(!Name||!*Name)return nullptr;
        const auto Path=PropPath(Name);
        if(auto* Ready=Cast<UStaticMesh>(Path.ResolveObject()))return Ready;
        return Cast<UStaticMesh>(Path.TryLoad());
    }
    UStaticMeshComponent* Prop(AActor* Owner,USceneComponent* Parent,const TCHAR* Name,bool First)
    {
        UStaticMesh* Asset=Mesh(Name);
        if(!Owner||!Asset)return nullptr;
        auto* C=NewObject<UStaticMeshComponent>(Owner);
        C->SetMobility(EComponentMobility::Movable);
        if(Parent)C->SetupAttachment(Parent);
        C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        C->SetGenerateOverlapEvents(false);
        C->SetCanEverAffectNavigation(false);
        C->SetStaticMesh(Asset);
        C->SetCastShadow(false);
        C->SetAffectDistanceFieldLighting(false);
        C->SetAffectDynamicIndirectLighting(false);
        C->SetReceivesDecals(false);
        if(First)
        {
            C->SetOnlyOwnerSee(true);
            C->SetFirstPersonPrimitiveType(EFirstPersonPrimitiveType::FirstPerson);
            C->SetBoundsScale(2.45f);
        }
        C->RegisterComponent();
        return C;
    }
    UMaterialInstanceDynamic* Paint(UStaticMeshComponent* Part,FLinearColor Color,float Power,int Slot)
    {
        if(!Part||Slot<0||Slot>=Part->GetNumMaterials())return nullptr;
        auto* Instance=Cast<UMaterialInstanceDynamic>(Part->GetMaterial(Slot));
        if(!Instance)Instance=Part->CreateDynamicMaterialInstance(Slot);
        if(Instance)
        {
            Instance->SetVectorParameterValue(TEXT("Dye"),Color);
            Instance->SetScalarParameterValue(TEXT("Strength"),Power);
        }
        return Instance;
    }
    static void Gain(UMaterialInstanceDynamic* V,float Str)
    {
        if(V)V->SetScalarParameterValue(TEXT("Strength"),Str);
    }
    static float Hermite(float X){return FMath::SmoothStep(0.f,1.f,X);}
    static UPointLightComponent* Point(AActor* Owner,USceneComponent* At,float Radius)
    {
        auto* P=NewObject<UPointLightComponent>(Owner);
        P->SetMobility(EComponentMobility::Movable);
        P->SetCastShadows(false);P->SetIntensity(0);
        P->SetAttenuationRadius(Radius); P->SetSourceRadius(4.f);
        P->SetVisibility(false);
        if(At)P->SetupAttachment(At);
        P->RegisterComponent();
        return P;
    }
}
using namespace DreamGear;
UDreamGear::UDreamGear()
{
    PrimaryComponentTick.bCanEverTick=false;
    for(int I=0;I<DreamGear::Count;I++)Ammo[I]=Item(I).Capacity;
}
void UDreamGear::Bind(ACharacter* Character,UCameraComponent* Eyes)
{
    if(!Character||!Eyes||Mount)return;
    Carrier=Character;Eye=Eyes;
    RestJump=Carrier->GetCharacterMovement()->JumpZVelocity;
    RestHeight=Carrier->GetCapsuleComponent()->GetUnscaledCapsuleHalfHeight();
    Eye->SetEnableFirstPersonFieldOfView(true);
    Eye->SetFirstPersonFieldOfView(75.f);
    Eye->SetEnableFirstPersonScale(true);
    Eye->SetFirstPersonScale(.266f);
    Mount=NewObject<USceneComponent>(Carrier);
    Mount->SetupAttachment(Eye);
    Mount->RegisterComponent();
    Flash=Point(Carrier,Mount,216.f);
    Flash->SetLightColor(FLinearColor(1,.47f,.168f));
    CharmLight=Point(Carrier,Mount,112.f);
    CharmLight->SetRelativeLocation(FVector(32,7,-9));
    Debris.Reserve(104);SoundEvents.Reserve(14);
    // The streamable manager holds GC references for this character's lifetime.
    // Load the small view rigs and their effects while the title screen is open.
    TArray<FSoftObjectPath> Paths;
    for(int I=Kite;I<DreamGear::Count;++I)
    {
        Paths.Add(PropPath(Item(I).Mesh));
        if(!Gun(I))continue;
        const FString Base(Item(I).Mesh);
        Paths.Add(PropPath(*(Base+TEXT("Mag"))));
        Paths.Add(PropPath(*(Base+(Rifle(I)?TEXT("Bolt"):TEXT("Slide")))));
    }
    for(const TCHAR* Id:{TEXT("SleeveR"),TEXT("SleeveL"),TEXT("RifleGlove"),TEXT("PistolGlove"),
        TEXT("FrontGlove"),TEXT("SupportGlove"),TEXT("RifleThumb"),TEXT("PistolThumb"),TEXT("RifleIndex"),
        TEXT("PistolIndex"),TEXT("LongTrigger"),TEXT("ShortTrigger"),TEXT("LongFeed"),TEXT("ShortFeed"),
        TEXT("LoadRifle"),TEXT("LoadPistol"),TEXT("Spark"),TEXT("CharmGlove"),TEXT("CastGlove"),TEXT("MeleeGlove"),
        TEXT("ReleaseGlove"),TEXT("Halo"),TEXT("Barrier"),TEXT("Shell"),TEXT("Target"),TEXT("Impact"),
        TEXT("Casing"),TEXT("Smoke"),TEXT("ShockRing"),TEXT("Speck"),TEXT("Sheet"),TEXT("Pen"),TEXT("ExamGlove")})
        Paths.Add(PropPath(Id));
    PropStream=UAssetManager::GetStreamableManager().RequestAsyncLoad(MoveTemp(Paths));
}
void UDreamGear::EndPlay(const EEndPlayReason::Type Reason)
{
    StopFX();PutTargetAway();
    if(ArcDashes)ArcDashes->DestroyComponent();
    if(ArcRing)ArcRing->DestroyComponent();
    if(ArcBounce)ArcBounce->DestroyComponent();
    for(auto& Pair:CachedParts)if(Pair.Value)Pair.Value->DestroyComponent();
    CachedParts.Empty();
    PropStream.Reset();
    Super::EndPlay(Reason);
}
void UDreamGear::Suspend(bool Reset)
{
    CancelThrow();
    bActive=bAim=bWheel=false;
    SwingLength=HitStop=0;
    bHeavy=bQueuedHeavy=false;
    bDoNotFire=true;bDry=false;
    OutOfAmmo=CastPower=0;
    NextSlot=INDEX_NONE;
    Wall=TriggerBend=EmptySlide=Lowering=QueuedPress=0;
    bBlocked=false;
    WheelIndex=INDEX_NONE;WheelHint=0;
    ReloadLeft=ClockShot=Punch=FireDelay=Recovery=Thrown=CastTime=0;
    DrawLeft=HitFlash=Aim=PulseFlash=ShieldFlash=Spread=Inspect=MeleeSwing=0;
    Pitch=Yaw=SideKick=Run=Sideways=Landing=LastUp=Bob=Stance=EyeDrop=0;
    Impulse=Drift=FVector2D::ZeroVector;
    KickOffset=FRotator::ZeroRotator;
    if(Mount)Mount->SetVisibility(false,true);
    if(Flash)Flash->SetVisibility(false);
    if(CharmLight)CharmLight->SetVisibility(false);
    if(Eye){Eye->ClearAdditiveOffset();Eye->SetRelativeLocation(FVector(0,0,70));}
    if(Carrier&&Carrier->GetCharacterMovement())Carrier->GetCharacterMovement()->JumpZVelocity=RestJump;
    StopFX();PutTargetAway();
    if(IsPhasing())ClearVeil();
    for(auto& V:Remaining)V=0;
    for(auto& V:Cooldown)V=0;
    RunePulse=0;
    if(Reset)Select(0,true);
    if(Reset){Health=100.f;Energy=MaxEnergy;Recharge=Exhausted=0;}
}
void UDreamGear::Resume()
{
    if(!Mount)return;
    bActive=true;
    Mount->SetVisibility(true,false);
    for(auto& Part:Parts)if(Part)Part->SetVisibility(true);
    if(Parts[Flame])Parts[Flame]->SetVisibility(false);
    if(Flash)Flash->SetVisibility(false);
    if(CharmLight)CharmLight->SetVisibility(false);
    Stance=Carrier->IsCrouched()?1.f:0.f;
    EyeDrop=Stance*(Carrier->GetCapsuleComponent()->GetUnscaledCapsuleHalfHeight()<50.f?103.f:42.f);
    Eye->SetRelativeLocation(FVector(0,0,70.+RestHeight-Carrier->GetCapsuleComponent()->GetUnscaledCapsuleHalfHeight()-EyeDrop));
    DrawLeft=Selected?.29f:0;
    LastUp=0;
    Position(0);
}
void UDreamGear::Cycle(int Direction)
{
    if(!bActive||bWheel||!Direction)return;
    // Keep wheel detents received during the lowering animation. Empty hands
    // remain a separate action, never a surprise stop between two weapons.
    constexpr int Slots=DreamGear::Count-Kite;
    const int Current=NextSlot==INDEX_NONE?Selected:NextSlot;
    const int From=Current==Empty?(Direction>0?-1:0):Current-Kite;
    Equip(Kite+(From+Direction%Slots+Slots)%Slots);
}
void UDreamGear::Equip(int Slot)
{
    if(!Mount||!bActive||Slot<0||Slot>=DreamGear::Count)return;
    if(Slot==Selected){NextSlot=INDEX_NONE;Lowering=0;return;}
    CancelThrow();
    if(Selected==Empty||DrawLeft>.18f){Select(Slot);return;}
    if(NextSlot==INDEX_NONE)Lowering=.138f;
    NextSlot=Slot;
    bAim=false;
    Recovery=Inspect=QueuedPress=0;
}
void UDreamGear::Select(int Slot,bool Instant)
{
    if(!Mount||Slot<0||Slot>=DreamGear::Count)return;
    NextSlot=INDEX_NONE;Lowering=0;
    if(Selected==Slot&&(Slot==Empty||Ready())){bWheel=false;Inspect=0;return;}
    CancelThrow();
    SwingLength=HitStop=0;
    bHeavy=bQueuedHeavy=false;
    bWheel=false;WheelIndex=INDEX_NONE;
    if(Selected>=0&&Selected<DreamGear::Count)
    {
        for(int I=0;I<ViewPartCount;I++)
        {
            if(Parts[I])CachedParts.Add(Selected*ViewPartCount+I,Parts[I]);
            if(Parts[I])Parts[I]->SetVisibility(false,true);
            Parts[I]=nullptr;
        }
    }
    SparkTint=TrailTint=DotTint=HaloTint=nullptr; Flash->SetVisibility(false);
    EmptySlide=TriggerBend=Punch=Pitch=Yaw=SideKick=CastPower=OutOfAmmo=QueuedPress=0;
    Impulse=FVector2D::ZeroVector;bDry=false;
    Selected=Slot;
    Accent=Hue(Slot);
    Aim=ReloadLeft=FireDelay=Spread=Inspect=Recovery=Thrown=CastTime=ClockShot=MeleeSwing=0;
    bAim=false;
    DrawLeft=Instant?0.f:.345f;
    WheelHint=Slot==Empty?0:4.85f;
    if(!Instant)Play(6,.75f);
    if(Slot==Empty){CharmLight->SetVisibility(false);return;}
    for(int I=0;I<ViewPartCount;I++)
    {
        const int Key=Slot*ViewPartCount+I;
        if(auto* Cached=CachedParts.Find(Key))
        {
            Parts[I]=Cached->Get();
            CachedParts.Remove(Key);
        }
    }
    auto Add=[&](int I,const TCHAR* Name)
    {
        if(!Parts[I])Parts[I]=Prop(Carrier,Mount,Name,true);
        if(Parts[I])Parts[I]->SetVisibility(bActive);
        else UE_LOG(LogTemp,Warning,TEXT("Missing view prop %s"),Name);
    };
    static_assert(UE_ARRAY_COUNT(Parts)==ViewPartCount);
    Add(Piece,Item(Slot).Mesh);
    Add(SleeveRight,TEXT("SleeveR"));
    if(Gun(Slot))
    {
        const bool Long=Rifle(Slot);
        Add(SleeveLeft,TEXT("SleeveL"));
        Add(Grip,Long?TEXT("RifleGlove"):TEXT("PistolGlove"));
        Add(Support,Long?TEXT("FrontGlove"):TEXT("SupportGlove"));
        Add(IndexFinger,Long?TEXT("RifleIndex"):TEXT("PistolIndex"));
        Add(Thumb,Long?TEXT("RifleThumb"):TEXT("PistolThumb"));
        Add(TriggerLever,Long?TEXT("LongTrigger"):TEXT("ShortTrigger"));
        Add(Feed,Long?TEXT("LongFeed"):TEXT("ShortFeed"));
        Add(LoadingGrip,Long?TEXT("LoadRifle"):TEXT("LoadPistol"));
        Add(Magazine,*(FString(Item(Slot).Mesh)+TEXT("Mag")));
        Add(Mechanism,*(FString(Item(Slot).Mesh)+(Long?TEXT("Bolt"):TEXT("Slide"))));
        Add(Flame,TEXT("Spark"));
        if(Parts[Flame])
        {
            SparkTint=Paint(Parts[Flame],FLinearColor::White,2.f,Parts[Flame]->GetMaterialIndex(TEXT("M_MuzzleFlame")));
            TrailTint=Paint(Parts[Flame],FLinearColor::White,2.f,Parts[Flame]->GetMaterialIndex(TEXT("M_Streak")));
        }
        if(Slot==Reed&&Parts[Piece])DotTint=Paint(Parts[Piece],FLinearColor::White,0,Parts[Piece]->GetMaterialIndex(TEXT("M_Glow")));
        EmptySlide=Ammo[Selected]==0?1.f:0.f;
    }
    else if(Rune(Slot))
    {
        Add(Grip,TEXT("CharmGlove"));
        Add(SealHalo,TEXT("Halo"));
        HaloTint=Paint(Parts[SealHalo],Accent,0);
    }
    else if(Melee(Slot))Add(Grip,TEXT("MeleeGlove"));
    else
    {
        Add(Grip,TEXT("CastGlove"));
        Add(ReleaseGrip,TEXT("ReleaseGlove"));
    }
    Position(0.f);
}
bool UDreamGear::CheckMeshes() const
{
    for(const auto& Pair:CachedParts)if(!IsValid(Pair.Value)||Pair.Value->IsVisible())return false;
    if(!Selected)return !Parts[Piece];
    if(!(Parts[Piece]&&Parts[Grip]&&Parts[SleeveRight]))return false;
    if(Melee(Selected))return !Parts[ReleaseGrip]&&Parts[Grip]->GetStaticMesh()==Mesh(TEXT("MeleeGlove"));
    if(Throwable(Selected))return !!Parts[ReleaseGrip];
    if(Rune(Selected))return Parts[SealHalo]&&HaloTint;
    return Parts[Support]&&Parts[Magazine]&&Parts[Mechanism]&&Parts[Flame]&&Parts[SleeveLeft]
        &&Parts[IndexFinger]&&Parts[Thumb]&&Parts[TriggerLever]&&Parts[Feed]&&Parts[LoadingGrip]&&SparkTint&&TrailTint;
}
void UDreamGear::AssignQuick(int Index,int Slot)
{
    if(Index<0||Index>=UE_ARRAY_COUNT(Quick)||Slot<0||Slot>=DreamGear::Count)return;
    for(int& Previous:Quick)
        if(Previous==Slot&&Slot!=Empty){Swap(Quick[Index],Previous);return;}
    Quick[Index]=Slot;
}
void UDreamGear::SetWheel(bool Open)
{
    bWheel=Open;
    WheelIndex=Open?Selected:INDEX_NONE;
    bDoNotFire=true;
    if(Open){CancelThrow();Inspect=QueuedPress=MeleeSwing=HitStop=0;bAim=false;}
}
void UDreamGear::BeginAim(bool Held)
{
    bAim=Held&&Gun(Selected)&&ReloadLeft<=0&&!Changing()&&!bWheel&&!IsPhasing()&&Wall<.38f;
    if(bAim)Inspect=0;
}
float UDreamGear::SpeedFactor() const
{
    return (Remaining[Swift]>0?1.67f:1.f)*(1-Aim*.51f)*(1-.61f*Stance)*(HeavySwing()?.67f:1.f);
}
float UDreamGear::ZoomFactor(float Base) const
{
    const float F=Selected==Dusk?27.f:Selected==Reed?51.f:59.f;
    return FMath::Lerp(Base,FMath::Min(Base,F),Aim);
}

void UDreamGear::Update(float Dt,APlayerController* Input,bool InMenu,bool Audio,float BaseFov,bool Accept)
{
    if(!bActive||!Eye||!Carrier||!Input)return;
    bSound=Audio;
    if(!bSound)SoundEvents.Empty();
    Dt=FMath::Min(Dt,.1f);
    Clock+=Dt;
    if(NextSlot!=INDEX_NONE)
    {
        Lowering-=Dt;
        if(Lowering<=0)Select(NextSlot);
    }
    UpdateClearance(Dt);
    if(Wall>.38f)bAim=false;
    auto Dec=[Dt](float& Time){Time=FMath::Max(0.f,Time-Dt);};
    if(MeleeSwing>0)TickMelee(Dt,InMenu||NextSlot!=INDEX_NONE);
    for(float* K:{&WheelHint,&HitFlash,&LastResult,&ShieldFlash,&PulseFlash,&RunePulse,&ClockShot,&DrawLeft,&Thrown,&Inspect,&OutOfAmmo,&CastTime})Dec(*K);
    TickResources(Dt);
    if(InMenu&&Throwable(Selected))CancelThrow();
    if(Windup&&Thrown<=.574f)ReleaseThrow();
    if(Thrown==0&&CastPower>0){CastPower=0;DrawLeft=.345f;}
    for(int I=Ward;I<=Veil;++I)
    {
        Dec(Cooldown[I]);
        if(I==Veil&&Remaining[I]>0&&Remaining[I]<=Dt){ClearVeil();continue;}
        Dec(Remaining[I]);
    }
    Carrier->GetCharacterMovement()->JumpZVelocity=Remaining[Vault]>0?RestJump*1.81f:RestJump;
    if(Remaining[Ward]<=0&&Shell)
    {
        Shell->DestroyComponent();Shell=nullptr;ShellTint=nullptr;
        if(Lattice){Lattice->DestroyComponent();Lattice=nullptr;LatticeTint=nullptr;}
    }
    if(Shell)
    {
        const float Fade=Hermite(Remaining[Ward]/.53f);
        Gain(ShellTint,Fade*(.048f+.185f*ShieldFlash));
        Gain(LatticeTint,Fade*(.55f+ShieldFlash));
        if(Lattice)Lattice->SetRelativeRotation(FRotator(0,Clock*8.91,0));
    }
    if(Target)
    {
        const float TargetYaw=(Carrier->GetActorLocation()-FieldAt).Rotation().Yaw+180.f;
        const float Rebound=FMath::Pow(HitFlash/.39f,2.f)*FMath::Sin(HitFlash*27.3f);
        Target->SetWorldLocationAndRotation(FieldAt+FVector(0,0,FMath::Sin(Clock*1.39f)*2.8),FRotator(Rebound*18.f,TargetYaw,0.f));
        if(FVector::DistSquared(Carrier->GetActorLocation(),FieldAt)>FMath::Square(3400.))PutTargetAway();
    }
    Spread=FMath::FInterpConstantTo(Spread,0.f,Dt,Gun(Selected)?4.89f:9.f);
    DecayKick(Dt);
    // A swap freezes the old pose during lowering. It cannot feed a magazine
    // after the player has already given the switch command.
    if(ReloadLeft>0&&NextSlot==INDEX_NONE)
    {
        Dec(ReloadLeft);
        const float F=ReloadLeft>0?ReloadProgress():1.f;
        if(!bReloadClick&&F>=.237f){Play(5,.86f);bReloadClick=true;}
        if(!bReadyClick&&F>=.733f)
        {
            Play(6,1.f);
            Ammo[Selected]=Item(Selected).Capacity;
            bReadyClick=true;
        }
        if(bDry&&!bSlideClick&&F>=.836f){Play(7,1.f);bSlideClick=true;}
    }
    FireDelay=FMath::Max(FireDelay-Dt,-FMath::Min(.034f,Dt));
    Dec(QueuedPress);
    if(!InMenu&&Accept)
    {
        const bool AltHeld=Input->IsInputKeyDown(EKeys::RightMouseButton);
        BeginAim(AltHeld);
        if(Input->WasInputKeyJustPressed(EKeys::R))Reload();
        if(Input->WasInputKeyJustPressed(EKeys::I))InspectItem();
        const bool Held=Input->IsInputKeyDown(EKeys::LeftMouseButton);
        const bool RightIsAttack=Melee(Selected)||Throwable(Selected);
        if(!Held&&(!AltHeld||!RightIsAttack))bDoNotFire=false;
        if(!bDoNotFire)Trigger(Input->WasInputKeyJustPressed(EKeys::LeftMouseButton),Held,
            Input->WasInputKeyJustPressed(EKeys::RightMouseButton),AltHeld);
    }
    else if(InMenu)
    {
        bAim=false;Recovery=Inspect=0;bDoNotFire=true;
    }
    Aim=FMath::FInterpTo(Aim,bAim?1.f:0.f,Dt,14.131f);
    if(Aim>.999)Aim=1.f;
    if(Selected)
    {
        const float F=ZoomFactor(BaseFov);
        Eye->SetFieldOfView(FMath::FInterpTo(Eye->FieldOfView,F,Dt,18.f));
    }
    AdvanceFX(Dt);
    if(Throwable(Selected)&&Recovery>0&&!InMenu)Recovery=FMath::Min(1.36f,Recovery+Dt);
    if(Recovery>0||Windup)UpdateForecast();
}
void UDreamGear::InspectItem()
{
    if(bActive&&Selected&&!Changing()&&!ReloadLeft&&!bAim&&Thrown<=0&&Recovery<=0&&CastTime<=0&&!bWheel&&MeleeSwing==0)
        Inspect=Inspect>0?0.f:1.82f;
}
void UDreamGear::Reload()
{
    if(!bActive||!Gun(Selected)||ReloadLeft>0||Changing()||Ammo[Selected]>=Item(Selected).Capacity||bWheel||IsPhasing())return;
    bReloadClick=bReadyClick=bSlideClick=bAim=false;
    bDry=Ammo[Selected]==0;
    Inspect=QueuedPress=0;
    ReloadLeft=Item(Selected).Reload+(bDry?.32f:0.f);
    Play(5,.54f);
}
void UDreamGear::Trigger(bool Pressed,bool Held,bool AltPressed,bool AltHeld)
{
    if(!bActive||Selected==Empty||Changing()||ReloadLeft>0||bWheel||Thrown>0)return;
    if(IsPhasing()&&Selected!=Veil)return;
    if(Pressed||(AltPressed&&(Melee(Selected)||Throwable(Selected))))Inspect=0;
    if(Inspect>0){QueuedPress=0;return;}
    if(Rune(Selected))
    {
        if(Pressed)CastRune(Selected);
        return;
    }
    if(Melee(Selected))
    {
        if(Pressed||AltPressed)
        {
            if(MeleeSwing<=0)Swing(AltPressed);
            else if(MeleeSwing<.105f){QueuedPress=.128f;bQueuedHeavy=AltPressed;}
        }
        else if(QueuedPress>0&&MeleeSwing<=0)Swing(bQueuedHeavy);
        return;
    }
    if(Throwable(Selected))
    {
        if((Pressed||AltPressed)&&FireDelay<=0&&Recovery<=0){Recovery=.012f;bHighToss=AltPressed;}
        if(Recovery>0&&!(bHighToss?AltHeld:Held))Throw();
        return;
    }
    if(!Gun(Selected)||Obstructed()){QueuedPress=0;return;}
    // Preserve a distinct semi-auto click just before the previous recovery ends.
    if(FireDelay>0)
    {
        if(Pressed&&Selected!=Reed&&FireDelay<.078f&&Ammo[Selected]>0)QueuedPress=.131f;
        return;
    }
    if(!Pressed&&QueuedPress<=0&&!(Selected==Reed&&Held))return;
    QueuedPress=0;
    if(Ammo[Selected]<=0)
    {
        if(OutOfAmmo<=0){Play(4,.66f);OutOfAmmo=.53f;}
        if(Pressed)Reload();
        return;
    }
    Fire();
}
void UDreamGear::Fire()
{
    const auto& Weapon=Item(Selected);
    --Ammo[Selected];++RoundsFired;
    Inspect=0;
    FireDelay=Weapon.Interval+(Selected==Reed?FMath::Min(0.f,FireDelay):0.f);
    const FVector At=Eye->GetComponentLocation();
    FRotator R=OpticalAxis().Rotator();
    const float Width=(Weapon.Spread+Spread*.22f+Bob*.507f)*(1-Aim*.91f)*(1-Stance*.16f);
    R.Yaw+=Stream.FRandRange(-Width,Width);
    R.Pitch+=Stream.FRandRange(-Width,Width);
    FHitResult Hit;
    FCollisionQueryParams Params(SCENE_QUERY_STAT(DreamFeedback),false,Carrier);
    const FVector D=R.Vector();
    const FVector Right=FRotationMatrix(R).GetUnitAxis(EAxis::Y),Up=FRotationMatrix(R).GetUnitAxis(EAxis::Z);
    const FVector Muzzle=WorldSocket(MuzzlePosition());
    bool Contact=GetWorld()->LineTraceSingleByChannel(Hit,At,At+D*24600.,ECC_Visibility,Params);
    float Limit=Contact?Hit.Distance:24600.f;
    if(Target)
    {
        ++Shots;
        HitFlash=0;LastPoints=0;LastResult=.76f;
        const auto& Plate=Target->GetComponentTransform();
        const FVector Local=Plate.InverseTransformPosition(At);
        const FVector Ray=Plate.InverseTransformVectorNoScale(D);
        // Intersect the actual moving target plane. Rebound and oblique views do not
        // turn a shot outside the rim into a point, and scenery still occludes it.
        const double Len=Ray.X>.001?(-.51-Local.X)/Ray.X:-1.;
        if(Len>0&&Len<Limit)
        {
            const FVector P=Local+Ray*Len;
            const double Offset=FMath::Sqrt(P.Y*P.Y+P.Z*P.Z);
            if(Offset<=18.4)
            {
                LastPoints=FMath::Clamp(10-FMath::FloorToInt(Offset/1.84),1,10);
                Score+=LastPoints;++Hits;
                Limit=float(Len);
                HitFlash=.39f;
                Contact=false;
                Pop(FDreamDebris::TargetHole,At+Len*D,FVector(-.681,P.Y,P.Z),20.f,0,.647f);
                for(int I=0;I<7;I++)
                    Pop(FDreamDebris::Shard,At+Len*D,(FxStream.VRand()-D*.3)*FxStream.FRandRange(72,280),.217f,Kite,.77f);
                Play(11,.62f);
            }
        }
    }
    if(Contact)
    {
        const FVector A=Hit.ImpactPoint,N=Hit.ImpactNormal.GetSafeNormal();
        Pop(FDreamDebris::Mark,A+N*.154,N,9.9f,0,FxStream.FRandRange(.923f,1.46f));
        Pop(FDreamDebris::Vapour,A+N*2.8,N*29.+FVector(0,0,14.),.435f,Empty,10.38f);
        if(N.Z<.67)
            for(int I=0;I<6;I++)
                Pop(FDreamDebris::Shard,A+N,(N+FxStream.VRand()*.95)*FxStream.FRandRange(67,217),FxStream.FRandRange(.123f,.246f),Rook,.606f);
    }
    const FVector End=At+D*FMath::Min(1560.f,Limit);
    const bool Long=Rifle(Selected);
    const bool Suppressed=Selected==Dusk;
    if(Limit>207&&Aim<.87f&&(Target||!Long||RoundsFired%3==1))
        Pop(FDreamDebris::Tracer,Muzzle+D*11,End-(Muzzle+D*11),.079f,Selected,Suppressed?.336f:.611f);
    const FVector Port=WorldSocket(Long?FVector(10.28,3.26,.704):FVector(3.142,1.724,.627));
    const FVector DriftSpeed=Carrier->GetVelocity()*.426;
    Pop(FDreamDebris::Casing,Port,DriftSpeed+Right*FxStream.FRandRange(154,206)+Up*FxStream.FRandRange(97,147)-D*42,1.694f,Selected,Long?.92f:.657f);
    Pop(FDreamDebris::Vapour,Muzzle+D*1.8,D*51.+Up*24.+Right*FxStream.FRandRange(-5,7),.392f,Selected,Suppressed?3.9f:6.67f);
    if(!Suppressed)
        Pop(FDreamDebris::Vapour,Muzzle+D*6.,D*112.+Up*32.+Right*FxStream.FRandRange(-9,11),.317f,Selected,8.631f);
    Impulse.X+=Weapon.Kick*29.3f;
    Impulse.Y+=Weapon.Kick*Stream.FRandRange(-9.8f,10.21f);
    Spread=FMath::Min(Spread+.72f,3.54f);
    SideKick+=Stream.FRandRange(-.78,.78);
    Punch+=Weapon.Kick*.858f;
    ClockShot=.128f;
    TriggerBend=1;
    Play(Selected-1,1.f);
}
void UDreamGear::CastRune(int Type)
{
    if(!Rune(Type)||!bActive)return;
    if(Type==Veil&&IsPhasing()){ClearVeil();Play(8,.69f);return;}
    if(Cooldown[Type]>0||IsPhasing())return;
    if(Energy<=0){Exhausted=.48f;return;}
    --Energy;
    Remaining[Type]=Type==Ward?11.f:Type==Veil?6.f:12.f;
    Cooldown[Type]=Remaining[Type]+(Type==Veil?3.f:2.f);
    if(Type==Veil)
    {
        SafePlace=Carrier->GetActorLocation();
        Carrier->GetCharacterMovement()->StopMovementImmediately();
        Carrier->SetActorEnableCollision(false);
        Carrier->GetCharacterMovement()->SetMovementMode(MOVE_Flying);
    }
    if(Type==Ward)
    {
        Shell=Prop(Carrier,Carrier->GetRootComponent(),TEXT("Shell"));
        Lattice=Prop(Carrier,Carrier->GetRootComponent(),TEXT("Barrier"));
        for(auto* V:{Shell.Get(),Lattice.Get()})
        {
            if(!V)continue;
            V->SetRelativeLocation(FVector(0,0,10));
            V->SetWorldScale3D(FVector(132,132,146));
        }
        LatticeTint=Paint(Lattice,Hue(Ward),1.12f);
        ShellTint=Paint(Shell,Hue(Ward),.24f);
        ShieldFlash=.623f;
    }
    RuneIndex=Type;RunePulse=1.f;
    CastTime=.55f; Play(8);
}
void UDreamGear::TickResources(float Dt)
{
    if(!bActive)return;
    Exhausted=FMath::Max(0.f,Exhausted-Dt);
    if(Energy<MaxEnergy)
    {
        Recharge+=Dt;
        if(Recharge>=RechargeSeconds)
        {
            ++Energy;
            Recharge=Energy==MaxEnergy?0.f:Recharge-RechargeSeconds;
        }
    }
    if(Health<100.f)Health=FMath::Min(100.f,Health+Dt*.18f);
}
bool UDreamGear::Absorb(float Damage)
{
    if(Damage<=0||Remaining[Ward]<=0)return false;
    ShieldFlash=.88f;
    ++Blocks;
    Play(11);
    return true;
}
bool UDreamGear::SafeStand(FVector Here,FVector& Valid) const
{
    const auto* Body=Carrier->GetCapsuleComponent();
    const double H=Body->GetScaledCapsuleHalfHeight();
    FCollisionQueryParams Query(SCENE_QUERY_STAT(DreamExit),false,Carrier);
    for(int J=0;J<3;J++)
    {
        const int N=J==0?1:8*J;
        for(int K=0;K<N;K++)
        {
            const double Th=2.*UE_DOUBLE_PI*K/N;
            const FVector Point=Here+FVector(32*J*FMath::Cos(Th),32*J*FMath::Sin(Th),0);
            FHitResult Floor;
            if(!GetWorld()->LineTraceSingleByChannel(Floor,Point+FVector(0,0,17),Point-FVector(0,0,227),ECC_Pawn,Query)||
                Floor.bStartPenetrating||Floor.ImpactNormal.Z<.71||Floor.ImpactPoint.Z<Here.Z-H-115.||Floor.ImpactPoint.Z>Here.Z-H+44.)continue;
            const FVector P=Floor.ImpactPoint+FVector(0,0,H+2.61);
            if(!GetWorld()->OverlapBlockingTestByChannel(P,FQuat::Identity,ECC_Pawn,
                FCollisionShape::MakeCapsule(Body->GetScaledCapsuleRadius()+.3,H),Query)){Valid=P;return true;}
        }
    }
    return false;
}
void UDreamGear::ClearVeil()
{
    if(!IsPhasing()||!Carrier)return;
    Remaining[Veil]=0;Cooldown[Veil]=2.74f;
    FVector To;
    if(!SafeStand(Carrier->GetActorLocation(),To))To=SafePlace;
    auto* Move=Carrier->GetCharacterMovement();
    Move->StopMovementImmediately();Carrier->SetActorLocation(To,false,nullptr,ETeleportType::TeleportPhysics);
    Carrier->SetActorEnableCollision(true);Move->SetMovementMode(MOVE_Walking);
}
void UDreamGear::Practice()
{
    if(Target){PutTargetAway();return;}
    if(!Carrier||!Eye||!bActive)return;
    FHitResult H;
    const FVector At=Eye->GetComponentLocation();
    const FVector D=Carrier->GetControlRotation().Vector();
    const double Range=Melee(Selected)?109.:840.;
    const bool Blocked=GetWorld()->LineTraceSingleByChannel(H,At,At+D*(Range+26.),ECC_Visibility,FCollisionQueryParams(SCENE_QUERY_STAT(Practice),false,Carrier));
    const double Dist=Blocked?H.Distance-26.:Range;
    if(Dist<95)return;
    Target=Prop(Carrier,nullptr,TEXT("Target"));
    if(!Target)return;
    ++PracticeId;
    FieldAt=At+D*Dist;Score=Shots=LastPoints=Hits=0;LastResult=0;
    Target->SetWorldLocationAndRotation(FieldAt,D.Rotation());
    Play(6);
}
void UDreamGear::PutTargetAway()
{
    if(Target){Target->DestroyComponent();Target=nullptr;}
    Score=Shots=LastPoints=Hits=0;HitFlash=LastResult=0;
    for(int i=Debris.Num()-1;i>=0;--i)
        if(Debris[i].Kind==FDreamDebris::TargetHole)
        {
            if(Debris[i].Mesh.IsValid())Debris[i].Mesh->DestroyComponent();
            Debris.RemoveAtSwap(i,1,EAllowShrinking::No);
        }
}
void UDreamGear::StopFX()
{
    for(auto& FX:Debris)if(FX.Mesh.IsValid())FX.Mesh->DestroyComponent();
    Debris.Reset();
    if(Shell)Shell->DestroyComponent();
    if(Lattice)Lattice->DestroyComponent();
    Shell=Lattice=nullptr;
    LatticeTint=ShellTint=nullptr;
    SoundEvents.Reset();
}
int UDreamGear::CountFX(FDreamDebris::EKind Kind) const
{
    int Total=0;
    for(const auto& FX:Debris)if(FX.Mesh.IsValid()&&FX.Kind==Kind)Total++;
    return Total;
}
void UDreamGear::Pop(FDreamDebris::EKind Kind,FVector At,FVector V,float Lifetime,int Index,float Factor)
{
    using F=FDreamDebris;
    static const TCHAR* Names[]={
        TEXT("Casing"),TEXT("Impact"),TEXT("Impact"),nullptr,TEXT("Smoke"),
        TEXT("Shell"),TEXT("Speck"),TEXT("ShockRing"),TEXT("Smoke"),TEXT("Speck")};
    static_assert(UE_ARRAY_COUNT(Names)==F::KindCount);
    if(Kind>=F::KindCount||Lifetime<=0||!Carrier)return;
    // Cosmetic limits must never remove an in-flight throw or discard a pending pulse.
    const bool LimitHoles=Kind==F::TargetHole&&CountFX(Kind)>=16;
    if(Debris.Num()>=96||LimitHoles)
    {
        int Old=INDEX_NONE;
        float Priority=-1;
        for(int i=0;i<Debris.Num();i++)
        {
            const auto& X=Debris[i];
            if(X.Kind==F::Canister||(LimitHoles&&X.Kind!=F::TargetHole))continue;
            const float P=X.Age/X.Duration+(X.Kind==F::Mark||X.Kind==F::Shard||X.Kind==F::TargetHole?1.f:0.f);
            if(P>Priority){Priority=P;Old=i;}
        }
        if(Old<0)return;
        if(Debris[Old].Mesh.IsValid())Debris[Old].Mesh->DestroyComponent();
        Debris.RemoveAtSwap(Old,1,EAllowShrinking::No);
    }
    UStaticMeshComponent* Piece=Prop(Carrier,nullptr,Kind==F::Canister?Item(Index).Mesh:Names[Kind]);
    if(!Piece)return;
    Piece->SetWorldLocation(At);
    Piece->SetWorldScale3D(FVector(Factor));
    auto& Fx=Debris.AddDefaulted_GetRef();
    Fx.Kind=Kind;Fx.Mesh=Piece;Fx.Speed=V;Fx.Duration=Lifetime;Fx.Factor=Factor;Fx.Origin=At;Fx.Selector=Index;
    if(Kind==F::Canister&&Index==Pulse&&Target)
    {
        Fx.PracticeId=PracticeId;
        ++Shots;
    }
    if(Kind==F::Mark){Piece->SetWorldRotation(V.Rotation());return;}
    if(Kind==F::TargetHole&&Target)
    {
        Piece->SetWorldLocationAndRotation(Target->GetComponentTransform().TransformPosition(V),(-Target->GetForwardVector()).Rotation());
        return;
    }
    if(Kind==F::Casing)Piece->SetWorldRotation(FRotator(13.,Carrier->GetControlRotation().Yaw+32.,23.));
    if(Kind==F::Tracer)
    {
        Piece->SetWorldRotation(V.Rotation());
        Piece->SetWorldScale3D(FVector(.015f));
        Fx.Tint=Paint(Piece,FLinearColor(1,.584f,.183f),Factor);
    }
    if(Kind==F::Fog||Kind==F::Vapour)
    {
        const auto Color=Kind==F::Fog?FLinearColor(.398f,.659f,.711f):Index==Empty?FLinearColor(.56f,.483f,.406f):FLinearColor(.592f,.596f,.583f);
        Fx.Tint=Paint(Piece,Color,0.f);
        if(Fx.Tint.IsValid())Fx.Tint->SetScalarParameterValue(TEXT("Age"),FxStream.FRandRange(.01f,11.7f));
        Piece->SetWorldRotation(FRotator(0.,FxStream.FRandRange(-180.f,180.f),0.));
        Piece->SetWorldScale3D(FVector(.08));
    }
    if(Kind==F::Ring)
    {
        Piece->SetWorldRotation(FRotationMatrix::MakeFromZ(V).Rotator());
        Fx.Tint=Paint(Piece,Hue(Index),.528f);
    }
    if(Kind==F::Wave)Fx.Tint=Paint(Piece,Hue(Index),1.687f);
    if(Kind==F::Shard)Fx.Tint=Paint(Piece,Hue(Index),1.64f);
}
void UDreamGear::Burst(FVector At,int Kind,int PracticeAtRelease)
{
    using F=FDreamDebris;
    LastBurstPoint=At;
    if(Kind==Pulse)
    {
        const float Distance=FVector::Dist(At,Carrier->GetActorLocation());
        if(Distance<528.f&&!Absorb(1.f))
        {
            PulseFlash=FMath::Clamp(1.f-Distance/592.f,.16f,.89f);
            Impulse.X+=42.f*PulseFlash;SideKick+=1.44f*PulseFlash;
        }
        // Count exactly one attempt at release. A later target must never inherit
        // hits from canisters thrown before it was set up.
        if(Target&&PracticeId==PracticeAtRelease)
        {
            LastPoints=0;LastResult=.76f;HitFlash=0;
            if(FVector::Dist(Target->GetComponentLocation(),At)<236.)
            {
                HitFlash=.39f;Score+=5;Hits++;LastPoints=5;
            }
        }
        Play(9,FMath::Clamp(1.31f-Distance/1970.f,.21f,1.f));
        Pop(F::Wave,At,FVector::ZeroVector,.462f,Pulse);
        FHitResult Floor;
        if(GetWorld()->LineTraceSingleByChannel(Floor,At,At-FVector(0,0,226),ECC_Visibility,FCollisionQueryParams(SCENE_QUERY_STAT(DreamWave),false,Carrier)))
        {
            const FVector N=Floor.ImpactNormal,A=Floor.ImpactPoint+N*2.31;
            Pop(F::Ring,A,N,.632f,Pulse,247.f);
            Pop(F::Ring,A+N*2.35,N,.456f,Pulse,161.f);
            for(int J=0;J<8;J++)
            {
                const FVector Side=FRotator(0,45*J,0).Vector();
                Pop(F::Vapour,A+Side*27,Side*153+N*51,.859f,Empty,31.47f);
            }
        }
        for(int K=0;K<19;++K)
        {
            FVector V=FxStream.VRand();V.Z=FMath::Abs(V.Z)+.16;
            Pop(F::Shard,At,V*FxStream.FRandRange(121,513),FxStream.FRandRange(.246f,.758f),Pulse,1.65f);
        }
    }
    else
    {
        Play(10,.85f);
        for(int K=0;K<15;K++)
        {
            const FVector N=FxStream.VRand();
            Pop(F::Fog,At+FVector(0,0,28)+N*24,FVector(N.X*52,N.Y*52,32+N.Z*27),
                FxStream.FRandRange(4.62f,6.2f),Mist,FxStream.FRandRange(58.9f,91.5f));
        }
    }
}
void UDreamGear::AdvanceFX(float Dt)
{
    using F=FDreamDebris;
    struct FBurst {FVector At;int Kind,Session;};
    TArray<FBurst,TInlineAllocator<3>> Bursts;
    for(int i=Debris.Num()-1;i>=0;--i)
    {
        auto& Fx=Debris[i];
        auto* Part=Fx.Mesh.Get();
        Fx.Age+=Dt;
        if(Part&&Fx.Kind==F::Canister)AdvanceCanister(Fx,Dt);
        float Life=Fx.Age/Fx.Duration;
        if(Part==nullptr||Life>=1.f)
        {
            const bool PopNow=Part&&Fx.Kind==F::Canister;
            const FVector Loc=Part?Part->GetComponentLocation():Fx.Origin;
            const int Kind=Fx.Selector,Session=Fx.PracticeId;
            if(Part)Part->DestroyComponent();
            Debris.RemoveAtSwap(i,1,EAllowShrinking::No);
            if(PopNow)Bursts.Add(FBurst{Loc,Kind,Session});
            continue;
        }
        if(Fx.Kind==F::Canister)continue;
        if(Fx.Kind==F::Mark){if(Life>.91f)Part->SetWorldScale3D(FVector(Fx.Factor*Hermite((1.f-Life)*11)));continue;}
        if(Fx.Kind==F::TargetHole)
        {
            if(Target)
            {
                Part->SetWorldLocationAndRotation(Target->GetComponentTransform().TransformPosition(Fx.Speed),(-Target->GetForwardVector()).Rotation());
                if(Life>.91f)Part->SetWorldScale3D(FVector(Fx.Factor*Hermite((1.f-Life)*11)));
            }
            continue;
        }
        if(Fx.Kind==F::Tracer)
        {
            const float Head=Hermite(Life*1.25f);
            const float Tail=FMath::Max(0.f,Head-.145f*(1-Life));
            const double Segment=FMath::Min(79.,Fx.Speed.Size()*(Head-Tail));
            const FVector P=Fx.Origin+Fx.Speed*Head-Fx.Speed.GetSafeNormal()*Segment*.36;
            Part->SetWorldLocation(P);
            Part->SetWorldScale3D(FVector(.48*Segment,.97*Fx.Factor,.97*Fx.Factor));
            Gain(Fx.Tint.Get(),Fx.Factor*(1-Life)*1.463f);
            continue;
        }
        if(Fx.Kind==F::Fog||Fx.Kind==F::Vapour)
        {
            const bool Cloud=Fx.Kind==F::Fog;
            const float Expand=Cloud?.091f+Hermite(Life*3.48f)+Life*.66f:.246f+Hermite(Life*1.51f)*.88f;
            const float Density=Cloud?.814f*Hermite(Life*5.9f)*Hermite((1-Life)*2.69f):
                (Fx.Selector==Empty?.768f:.439f)*Hermite(Life*10.f)*(1.f-Life)*(1.f-Life);
            Part->SetWorldScale3D(FVector(1.126,.965,Cloud?.97:.852)*(Fx.Factor*Expand));
            Gain(Fx.Tint.Get(),Density);
            const FVector DriftSide(Cloud?2.61*Fx.Age*Fx.Age:0.,FMath::Sin(Fx.Age*3.)*Fx.Factor*.05,0.);
            Part->SetWorldLocation(Fx.Origin+Fx.Speed*(Fx.Age/(1+Life*.895f))+DriftSide);
            Part->AddLocalRotation(FRotator(1.62*Dt,(Cloud?8.1:41.)*Dt,0.));
            continue;
        }
        if(Fx.Kind==F::Ring)
        {
            Part->SetWorldScale3D(FVector(Fx.Factor*(1.-(1.-Life)*(1.-Life))));
            Gain(Fx.Tint.Get(),.74f*Hermite((1.f-Life)*1.423f));
            continue;
        }
        if(Fx.Kind==F::Wave)
        {
            Part->SetWorldScale3D(FVector(262.f*(1-(1-Life)*(1-Life))));
            Gain(Fx.Tint.Get(),(1-Life)*(1-Life)*1.58f);continue;
        }
        if(Fx.Kind==F::Casing)
        {
            if(Fx.Speed.IsNearlyZero(.01))continue;
            FVector PositionNow=Part->GetComponentLocation();
            float Left=Dt;
            while(Left>.0001f)
            {
                const float Step=FMath::Min(Left,.034f);
                Left-=Step;
                const FVector Next=PositionNow+Fx.Speed*Step+FVector(0,0,-490*Step*Step);
                Fx.Speed.Z-=980*Step;
                FHitResult Impact;
                const FCollisionQueryParams Q(SCENE_QUERY_STAT(DreamArc),false,Carrier);
                if(GetWorld()->SweepSingleByChannel(Impact,PositionNow,Next,FQuat::Identity,ECC_Visibility,FCollisionShape::MakeSphere(.25f),Q))
                {
                    const FVector N=Impact.Normal.GetSafeNormal();
                    const double SpeedN=FVector::DotProduct(Fx.Speed,N);
                    PositionNow=Impact.Location+N*.14;
                    if(SpeedN<-102.)Play(4,.12f);
                    Fx.Speed=(Fx.Speed-N*SpeedN)*.721-N*FMath::Min(0.,SpeedN)*.393;
                    if(Fx.Speed.SizeSquared()<2700.||Impact.bStartPenetrating)
                    {Fx.Speed=FVector::ZeroVector;break;}
                }
                else PositionNow=Next;
            }
            Part->SetWorldLocation(PositionNow);
            Part->AddLocalRotation(FRotator(257*Dt,409*Dt,843*Dt));
        }
        else
        {
            Fx.Speed.Z-=690*Dt;
            Part->AddWorldOffset(Fx.Speed*Dt);
            Part->SetWorldRotation(Fx.Speed.Rotation());
            Part->SetWorldScale3D(FVector(3.67,1.27,1.27)*(Fx.Factor*(1-Life)*(1-Life)*1.55));
            Gain(Fx.Tint.Get(),2.114f*(1-Life));
        }
    }
    for(const auto& Event:Bursts)Burst(Event.At,Event.Kind,Event.Session);
}

void UDreamGear::Play(int Type,float Level)
{
    if(!bSound||Level<=0)return;
    if(SoundEvents.Num()>=12)SoundEvents.RemoveAt(0,1,EAllowShrinking::No);
    auto& E=SoundEvents.AddDefaulted_GetRef();
    E.Type=Type;E.Amp=Level;E.Length=Type<4?.524f:Type==9?1.439f:Type==10?1.618f:Type==8?.677f:Type==11?.438f:.18f;
    if(Type>=12&&Type<=14)
    {
        E.Length=SwingLength;
        E.bHeavyStrike=bHeavy;
    }
    E.Roll=SoundStream.FRandRange(.955f,1.041f);
}
void UDreamGear::MixAudio(float* Buffer,int32 N,float Step)
{
    if(!bSound||!bActive||!SoundEvents.Num())return;
    for(int32 j=SoundEvents.Num()-1;j>=0;--j)
    {
        auto& A=SoundEvents[j];
        const int K=A.Type;
        for(int i=0;i<N && A.Phase<A.Length;i++,A.Phase+=Step)
        {
            const float Time=A.Phase*A.Roll;
            const float Noise=SoundStream.FRandRange(-1.f,1.f);
            A.Noise+=(Noise-A.Noise)*(K==9?.047f:.271f);
            A.Bass+=(Noise-A.Bass)*(K==9?.013f:.038f);
            const float High=Noise-A.Noise;
            auto Fall=[Time](float Rate){return FMath::Exp(-Time*Rate);};
            auto Tone=[Time](float Hz){return FMath::Sin(Time*2.f*PI*Hz);};
            float Value=0.f;
            if(K<4)
            {
                constexpr float Low[]={117,80,145,89},Tail[]={16,11,17.7f,12.5f};
                const float Triggered=FMath::Min(1.f,Time*2300.f);
                const float Thump=Tone(Low[K]+151.f*Fall(92.f));
                const float Crack=(High*.57f+A.Noise*.741f)*Fall(K==3?117.f:68.f);
                const float Hit=Thump*.301f*Fall(36.f)+(A.Bass*.95f+A.Noise*.263f)*Fall(Tail[K]);
                const float Snap=FMath::Exp(-FMath::Abs(Time-.0431f)*273)*(Tone(K==0?1127.f:1433.f)*.109f+.17f*High);
                const float Answer=FMath::Exp(-FMath::Abs(Time-.086f)*41.f)*.145f*A.Noise+FMath::Exp(-FMath::Abs(Time-.171f)*26)*.172f*A.Bass;
                Value=Triggered*(Crack+Hit+Snap+Answer);
            }
            else if(K==8)
                Value=(A.Noise*.166f*Fall(4.f)+(.081f*Tone(410.f+299.f*Time)+.034f*Tone(813.f-116.f*Time))*Fall(6.f))*FMath::Min(1.f,Time*32);
            else if(K==9)
                Value=(A.Bass*3.123f*Fall(3.46f)+.54f*Tone(42.f+53.f*Fall(8.f))*Fall(9.f)+High*.417f*Fall(34.f)+A.Noise*.62f*Fall(11.119f))*FMath::Min(1.f,Time*1500.f);
            else if(K==10)Value=(High*.066f+.088f*A.Noise)*Fall(1.76f)*FMath::Min(1.f,Time*181);
            else if(K==11)
                Value=(Tone(1244)*.067f+Tone(1821)*.064f+High*.074f)*Fall(15.f)+A.Noise*.37f*Fall(100);
            else if(K>=12&&K<=14)
            {
                const float Phase=Time/A.Length;
                const bool Heavy=A.bHeavyStrike;
                const float Sweep=FMath::Exp(-FMath::Square(Phase-(Heavy?.54f:.416f))*(K==12?29.f:54.f));
                const float Air=.63f*A.Noise+1.16f*A.Bass;
                const float Bristles=(.19f+.085f*Tone(71.f))*High;
                const float Edge=.047f*Tone((K==13?612.f:1078.f)-Phase*274.f);
                Value=Sweep*(Air+(K==12?Bristles:Edge)+(Heavy?.78f*A.Bass:0.f));
            }
            else if(K==15)Value=.6f*A.Noise*Fall(49)+.38f*Tone(104+Fall(80)*97)*Fall(38);
            else
            {
                const float Click=K==4?3117.f:K==5?1036.f:K==6?729.f:1716.f;
                const float Slide=K==6?FMath::Exp(-FMath::Abs(Time-.072f)*58)*.122f:0.f;
                Value=(High*.246f+Tone(Click)*.194f)*Fall(133.f)+Tone(Click*.41f)*.073f*Fall(38.f)+A.Noise*(.47f*Fall(65)+Slide);
            }
            Buffer[i]+=A.Amp*Value;
        }
        if(A.Phase>=A.Length)SoundEvents.RemoveAtSwap(j,1,EAllowShrinking::No);
    }
}
