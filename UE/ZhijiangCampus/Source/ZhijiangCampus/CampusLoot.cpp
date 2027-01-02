#include "CampusGuide.h"
#include "CampusDoors.h"
#include "CampusWalker.h"
#include "DreamGear.h"
#include "DreamPickup.h"
#include "Camera/CameraComponent.h"
#include "Engine/World.h"

void ACampusGuide::ClearLootActors()
{
    for(const auto& Pair:NearLoot)if(IsValid(Pair.Value))Pair.Value->Destroy();
    NearLoot.Reset();
    LootCentre.Reset();
}

void ACampusGuide::StreamLoot()
{
    // A desk can become an exam table. Hide loose objects for that scene and
    // the book archive, but don't regenerate any locations when returning.
    if(Page!=ECampusPage::Walk||Books||bInLakeStudy)
    {
        if(LootCentre.IsSet())ClearLootActors();
        return;
    }
    if(bDemo!=bLootInDemo)
    {
        ClearLootActors();
        bLootInDemo=bDemo;
    }
    const FVector Here=Walker->GetActorLocation();
    if(LootCentre.IsSet()&&FVector::DistSquared(Here,LootCentre.GetValue())<FMath::Square(185.))return;
    LootCentre=Here;
    auto& Sites=bDemo?DemoLoot:VisitLoot;
    if(Sites.IsEmpty())
    {
        const int32 Seed=bIsTest?(bDemo?29131:51773):int32(FPlatformTime::Cycles());
        CampusLootSites::Generate(GetWorld(),Seed,Sites);
    }
    // Use a larger exit radius so crossing a boundary doesn't rebuild meshes
    // every time the player changes direction.
    for(auto It=NearLoot.CreateIterator();It;++It)
    {
        auto* Actor=It.Value().Get();
        if(IsValid(Actor)&&FVector::DistSquared(Here,Actor->FocusPoint())<FMath::Square(3670.))continue;
        if(IsValid(Actor))Actor->Destroy();
        It.RemoveCurrent();
    }
    for(int I=0;I<Sites.Num();++I)
    {
        const auto& Site=Sites[I];
        if(!Site.Slot||FVector::DistSquared(Here,Site.Surface)>FMath::Square(2850.)||NearLoot.Contains(I))continue;
        if(auto* Actor=GetWorld()->SpawnActor<ADreamPickup>())
        {
            if(Actor->Place(Site.Slot,Site.Surface,Site.Yaw))NearLoot.Add(I,Actor);
            else Actor->Destroy();
        }
    }
}

FCampusInteraction ACampusGuide::FindPickup(bool DistantHint) const
{
    FCampusInteraction Result;
    if(bFree||bInLakeStudy||bDemo!=bLootInDemo||NearLoot.IsEmpty()||Walker->Gear->IsPhasing())return Result;
    const FVector Eye=Walker->Lens->GetComponentLocation(),Aim=GetControlRotation().Vector();
    const double Range=DistantHint?615.:255.;
    const FCollisionQueryParams Query(SCENE_QUERY_STAT(CampusPickup),true,Walker);
    double Best=DBL_MAX;
    for(const auto& Pair:NearLoot)
    {
        const auto* Actor=Pair.Value.Get();
        if(!IsValid(Actor))continue;
        const FVector Focus=Actor->FocusPoint();
        const FVector Offset=Focus-Eye;
        const double Along=Offset.Dot(Aim);
        if(Along<=0.||Offset.SizeSquared()>FMath::Square(Range))continue;
        // Include the ends of a rifle or broom without making the space around
        // a small charm take precedence over an entire exam desk.
        const double Miss=(Offset-Aim*Along).Size();
        const double Size=FMath::Min(57.,Actor->ItemBounds().GetExtent().Size());
        if(Miss>(DistantHint?.52*Along:FMath::Min(.39*Along,Size+12.+.151*Along)))continue;
        const double Score=Miss+Along*.092;
        if(Score>=Best)continue;
        const FVector Body=Walker->GetActorLocation();
        const FVector Reach(Body.X,Body.Y,Eye.Z);
        const bool Leaning=!DistantHint&&FVector::DistSquared2D(Reach,Eye)>16.;
        auto Visible=[&](const FVector& Point)
        {
            // A lean may expose the object through a doorway while the player
            // is still entirely behind the wall.
            return !GetWorld()->LineTraceTestByChannel(Eye,Point,ECC_Visibility,Query)&&
                (!Leaning||!GetWorld()->LineTraceTestByChannel(Reach,Point,ECC_Visibility,Query));
        };
        FVector Anchor=Focus;
        if(!Visible(Focus))
        {
            // A flask on a desk may obscure only the centre of a flat charm.
            // Trace to the item itself, keeping every sample inside its own box.
            const FVector Extent=Actor->LocalItemBounds().GetExtent();
            const FVector AlongItem=Actor->GetActorForwardVector()*(Extent.X*.76);
            const FVector Top(0,0,Extent.Z*.69);
            bool Seen=false;
            for(const FVector& Point:{Focus+AlongItem,Focus-AlongItem,Focus+Top})
                if(Visible(Point)){Anchor=Point;Seen=true;break;}
            if(!Seen)continue;
        }
        Best=Score;
        Result={FCampusInteraction::Pickup,Anchor,Pair.Key};
    }
    return Result;
}

void ACampusGuide::CollectPickup(int32 Index)
{
    auto& Sites=bDemo?DemoLoot:VisitLoot;
    auto* Actor=NearLoot.FindRef(Index).Get();
    if(!IsValid(Actor)||bDemo!=bLootInDemo||!Sites.IsValidIndex(Index)||Sites[Index].Slot!=Actor->Slot)return;
    auto* G=Walker->Gear.Get();
    const int Slot=Actor->Slot;
    const auto& Info=DreamGear::Item(Slot);
    if(!G->AdjustStock(Slot,1))
    {
        MenuTone(2);
        return;
    }
    Sites[Index].Slot=DreamGear::Empty;
    NearLoot.Remove(Index);
    Actor->Destroy();
    Message(FString::Printf(TEXT("%s   +1"),Info.Name),1.1f);
    MenuTone(1);
}
