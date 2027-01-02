#include "DreamPickup.h"
#include "DreamGear.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"

ADreamPickup::ADreamPickup()
{
    PrimaryActorTick.bCanEverTick=false;
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Surface")));
    SetActorEnableCollision(false);
}

FVector ADreamPickup::Footprint(int32 InSlot)
{
    using namespace DreamGear;
    if(Rune(InSlot))return FVector(20,9,3);
    if(Throwable(InSlot))return FVector(9,9,12);
    switch(InSlot)
    {
        case Kite:return FVector(22,17,6);
        case Rook:return FVector(32,17,7);
        case Reed:return FVector(70,32,11);
        case Dusk:return FVector(90,34,12);
        case Broom:return FVector(106,32,9);
        case Racket:return FVector(74,23,5);
        case Sword:return FVector(111,14,6);
        case Torch:return FVector(22,13,7);
        case Noodles:return FVector(14,14,12);
        case Chips:return FVector(18,16,10);
        case Coke:case CokeZero:case Pepsi:case PepsiZero:return FVector(7,7,13);
        default:return FVector::ZeroVector;
    }
}

namespace
{
    FQuat RestingPose(int32 Type)
    {
        using namespace DreamGear;
        // Guns lie on the right side. Paper and the snack bag have artwork on -X.
        if(Gun(Type))return FRotator(0,0,90).Quaternion();
        if(Type==Torch)return FRotator(0,0,-90).Quaternion()*FRotator(-90,0,0).Quaternion();
        if(Type==Broom)return FRotator(90,180,0).Quaternion(); // curled straw tips up
        if(Melee(Type)||Rune(Type)||Type==Chips)return FRotator(-90,0,0).Quaternion();
        return FQuat::Identity;
    }
}

bool ADreamPickup::Place(int32 InSlot,const FVector& Surface,float Yaw)
{
    using namespace DreamGear;
    const FVector Limit=Footprint(InSlot);
    if(Limit.IsZero()||Surface.ContainsNaN()||!FMath::IsFinite(Yaw))return false;
    const FTransform WorldPose(FRotator(0,Yaw,0),Surface);
    if(Slot==InSlot&&LocalBounds.IsValid)return SetActorTransform(WorldPose);

    // Validate the complete assembly before registering any of its components.
    // All meshes share the hand-held model's origin except the two loaded shells.
    struct FPiece {UStaticMesh* Asset;FVector Offset;};
    TArray<FPiece,TInlineAllocator<5>> Pieces;
    FBox Assembly(ForceInit);
    auto Add=[&](const TCHAR* Name,FVector Offset=FVector::ZeroVector)
    {
        auto* Asset=DreamGear::Mesh(Name);
        if(!Asset)return false;
        Pieces.Add(FPiece{Asset,Offset});
        Assembly+=Asset->GetBoundingBox().ShiftBy(Offset);
        return true;
    };
    const TCHAR* Base=Item(InSlot).Mesh;
    if(!Add(Base))return false;
    if(Gun(InSlot))
    {
        const bool Long=Rifle(InSlot);
        if(!Add(Long?TEXT("LongTrigger"):TEXT("ShortTrigger"))||
           !Add(*(FString(Base)+(Long?TEXT("Bolt"):TEXT("Slide")))))return false;
        if(InSlot==Rook)
        {
            if(!Add(TEXT("RookMag"),FVector(4.71,-1.355,.48))||
               !Add(TEXT("RookMag"),FVector(4.71,1.355,.48)))return false;
        }
        else if(!Add(*(FString(Base)+TEXT("Mag")))||!Add(Long?TEXT("LongFeed"):TEXT("ShortFeed")))return false;
    }

    // Centre the whole item once, preserving the relative offsets of moving parts.
    // Keep authored centimetres, with a uniform cap if an asset outgrows its site.
    const FQuat Pose=RestingPose(InSlot);
    const FBox Box=Assembly.TransformBy(FTransform(Pose));
    const FVector Size=Box.GetSize();
    if(!Box.IsValid||Size.GetMin()<=0.)return false;
    const double Scale=FMath::Min(1.,(Limit/Size).GetMin());
    const FVector BaseCentre(Box.GetCenter().X,Box.GetCenter().Y,Box.Min.Z);
    if(!SetActorTransform(WorldPose))return false;
    for(auto* Old:TInlineComponentArray<UStaticMeshComponent*>(this))Old->DestroyComponent();
    for(const auto& Part:Pieces)
    {
        auto* C=NewObject<UStaticMeshComponent>(this);
        C->SetupAttachment(GetRootComponent());
        C->SetMobility(EComponentMobility::Movable);
        C->SetStaticMesh(Part.Asset);
        C->SetRelativeTransform(FTransform(Pose,(Pose.RotateVector(Part.Offset)-BaseCentre)*Scale,FVector(Scale)));
        C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        C->SetGenerateOverlapEvents(false);
        C->SetCanEverAffectNavigation(false);
        C->SetCastShadow(true);
        C->SetCastContactShadow(true);
        C->SetReceivesDecals(false);
        // The lamp and red dot are off. Leave only a trace of phosphor in the
        // sights, canister bands and charm details under the scene's lighting.
        const int32 Glow=C->GetMaterialIndex(TEXT("M_Glow"));
        if(Glow!=INDEX_NONE)
        {
            const float Power=InSlot==Reed?0.f:InSlot==Torch?.012f:Rune(InSlot)?.13f:.052f;
            DreamGear::Paint(C,FLinearColor::White,Power,Glow);
        }
        C->RegisterComponent();
    }
    Slot=InSlot;
    LocalBounds=FBox((Box.Min-BaseCentre)*Scale,(Box.Max-BaseCentre)*Scale);
    return true;
}
