#include "CampusGuide.h"
#include "CampusDoors.h"
#include "CampusRooms.h"
#include "CampusWalker.h"
#include "DreamGear.h"
#include "DreamPickup.h"
#include "Camera/CameraComponent.h"
#include "Components/PrimitiveComponent.h"
#include "InputKeyEventArgs.h"
#include "Engine/World.h"

// Approach actual sampled sites on foot, without placing a test prop in front
// of the camera. This also exercises the interaction priority on top of desks.
bool ACampusGuide::ApproachLoot(int Slot)
{
    for(int I=0;I<VisitLoot.Num();++I)
    {
        const auto& Site=VisitLoot[I];
        if(Site.Slot!=Slot)continue;
        for(float Angle:{90.f,-90.f,45.f,-45.f,135.f,-135.f,0.f,180.f})
        {
            const FVector Front=FRotator(0,Site.Yaw+Angle,0).Vector();
            FVector Stand;
            if(!Walker->FindStandingPlace(Site.Surface-Front*89.-FVector(0,0,36),Stand))continue;
            if(FVector::DistSquared2D(Stand,Site.Surface)>FMath::Square(158.)||
               Stand.Z<Site.Surface.Z-20.||Stand.Z>Site.Surface.Z+119.)continue;
            Walker->Place(Stand,Front.Rotation());
            StreamLoot();
            auto* Actor=NearLoot.FindRef(I).Get();
            if(!IsValid(Actor))continue;
            const auto Bounds=Actor->ItemBounds();
            if(!Bounds.IsValid||FMath::Abs(Bounds.Min.Z-Site.Surface.Z)>1.5||
               FVector::DistSquared2D(Bounds.GetCenter(),Site.Surface)>FMath::Square(2.))return false;
            SetControlRotation((Actor->FocusPoint()-Walker->Lens->GetComponentLocation()).Rotation());
            const auto Target=FindInteraction();
            if(Target.Kind!=FCampusInteraction::Pickup||Target.Index!=I)continue;
            LootTestIndex=I;
            QAStart=Stand;
            return true;
        }
    }
    return false;
}

void ACampusGuide::LootStage(int Stage)
{
    using namespace DreamGear;
    ClearLootActors();
    VisitLoot.Reset();
    Visit(0);
    TimeLight(2);
    auto* G=Walker->Gear.Get();
    G->Select(Empty,true);
    Waypoint=0;
    LootTestIndex=INDEX_NONE;
    if(Stage==911)
    {
        // A real, closed classroom door between the eye and a within-reach can.
        const auto Base=Doors->Threshold(0),N=Doors->Inward(0);
        if(Doors->IsOpen(0))Doors->Use({FCampusInteraction::Door,Base,0});
        Doors->Update(.55f);
        Walker->Place(Base-N*93.+FVector(0,0,92),N.Rotation());
        VisitLoot.Add({Base+N*56.,0.f,Coke});
    }
    const double Begin=FPlatformTime::Seconds();
    StreamLoot();
    if(Stage==910)
    {
        Report+=FString::Printf(TEXT("Site generation + gate meshes %.2f ms\n"),(FPlatformTime::Seconds()-Begin)*1000.);
        Waypoint=1;
        for(int Seed=0;Seed<8;Seed++)
        {
            TArray<CampusLootSites::FSite> Sample;
            if(Seed==0)Sample=VisitLoot;
            else CampusLootSites::Generate(GetWorld(),Seed,Sample);
            int Amount[DreamGear::Count]={};
            int Rooms=0,OnTable=0,NearGate=0,Bad=0;
            FCollisionQueryParams Params(SCENE_QUERY_STAT(CheckCampusLoot),true,Walker);
            for(const auto& Site:Sample)
            {
                if(Site.Slot<=0||Site.Slot>=DreamGear::Count){++Bad;continue;}
                ++Amount[Site.Slot];
                const FVector P=Site.Surface;
                const int Room=CampusRooms::Find(P+FVector(0,0,3));
                if(Room!=INDEX_NONE)
                {
                    ++Rooms;
                    if(P.Z>CampusRooms::Rooms[Room].Origin().Z+55.)++OnTable;
                }
                if(FVector::DistSquared(P,Walker->Lens->GetComponentLocation())<FMath::Square(252.))++NearGate;
                FHitResult Hit;
                if(!GetWorld()->LineTraceSingleByChannel(Hit,P+FVector(0,0,2),P-FVector(0,0,2),ECC_Pawn,Params)||
                    Hit.ImpactNormal.Z<.94)++Bad;
            }
            int Minimum=Sample.Num();
            for(int I=1;I<DreamGear::Count;++I)Minimum=FMath::Min(Minimum,Amount[I]);
            Report+=FString::Printf(TEXT("Seed=%d sites=%d min=%d rooms=%d desks=%d gate=%d unsupported=%d\n"),
                Seed,Sample.Num(),Minimum,Rooms,OnTable,NearGate,Bad);
            int Changed=FMath::Abs(Sample.Num()-VisitLoot.Num());
            for(int I=0;I<FMath::Min(Sample.Num(),VisitLoot.Num());++I)
                if(Sample[I].Slot!=VisitLoot[I].Slot||!Sample[I].Surface.Equals(VisitLoot[I].Surface,.5))++Changed;
            if(Bad||!NearGate||!OnTable||Minimum<3||(Seed&&Changed<Sample.Num()/2))Waypoint=0;
        }
    }
    else if(Stage<=907)
    {
        const int Slot=Stage-884;
        G->Stock[Slot]=1;
        if(ApproachLoot(Slot))Waypoint=1;
        if(Slot==Reed)G->Select(Kite,true);
    }
    else
    {
        if(Stage==909)BeginBooks();
        StreamLoot();
        if(auto* Actor=NearLoot.FindRef(0).Get())
        {
            SetControlRotation((Actor->FocusPoint()-Walker->Lens->GetComponentLocation()).Rotation());
            LootTestIndex=0;
            if(Stage==908)G->Stock[Actor->Slot]=StackLimit(Actor->Slot);
            Waypoint=1;
        }
    }
    NoticeTime=HintTime=TravelFade=G->WheelHint=0;
}

void ACampusGuide::LootTick(int Stage)
{
    using namespace DreamGear;
    auto* G=Walker->Gear.Get();
    if(bDemo)BookFrame(1.f/60.f);
    else if(Page==ECampusPage::Walk)Explore(1.f/60.f);
    if(!Waypoint||Stage>=910)return;
    if(TourFrames==6&&FindInteraction().Kind!=FCampusInteraction::Pickup)
    {
        const auto* ItemActor=NearLoot.FindRef(LootTestIndex).Get();
        if(!ItemActor)return;
        const FVector From=Walker->Lens->GetComponentLocation(),To=ItemActor->FocusPoint();
        FHitResult Hit;
        GetWorld()->LineTraceSingleByChannel(Hit,From,To,ECC_Visibility,FCollisionQueryParams(SCENE_QUERY_STAT(CheckLootSight),true,Walker));
        Report+=FString::Printf(TEXT("Loot sight %d eye=%s prop=%s aim=%s hit=%s point=%s\n"),
            Stage,*From.ToString(),*To.ToString(),*GetControlRotation().Vector().ToString(),
            *GetNameSafe(Hit.GetComponent()),*Hit.ImpactPoint.ToString());
    }
    if(TourFrames==6||TourFrames==8)
        InputKey(FInputKeyEventArgs::CreateSimulated(KeyFor(EKeys::E),TourFrames==6?IE_Pressed:IE_Released,TourFrames==6?1.f:0.f));
    if(TourFrames!=17||Stage==908)return;
    if(Stage==909)
    {
        if(DemoLoot.IsEmpty()||DemoLoot[0].Slot||NearLoot.Contains(0))return;
        EndBooks();
        Visit(0);
        StreamLoot();
        Waypoint=2;
    }
    else
    {
        const int Slot=Stage-884;
        if(G->Stock[Slot]!=2||VisitLoot[LootTestIndex].Slot||NearLoot.Contains(LootTestIndex))return;
        SaveBook();
        G->ResetSupplies();LoadBook();
        if(G->Stock[Slot]!=2)return;
        // Unload and reload the area, then find another instance for visual review.
        ClearLootActors();StreamLoot();
        if(NearLoot.Contains(LootTestIndex))return;
        G->Select(Empty,true);
        if(ApproachLoot(Slot))Waypoint=2;
    }
    NoticeTime=TravelFade=G->WheelHint=0;
}

bool ACampusGuide::LootAudit(int Stage)
{
    const auto Target=FindInteraction();
    const auto* G=Walker->Gear.Get();
    const auto* Actor=NearLoot.FindRef(LootTestIndex).Get();
    const int Slot=Actor?Actor->Slot:0;
    Report+=FString::Printf(TEXT("Loot %d checkpoint=%d sites=%d nearby=%d target=%d/%d prop=%d slot=%d stock=%d\n"),
        Stage,Waypoint,VisitLoot.Num(),NearLoot.Num(),int(Target.Kind),Target.Index,LootTestIndex,Slot,G->Stock[Slot]);
    if(Stage==910)return Waypoint==1;
    if(!Actor||!Slot)return false;
    if(Stage==911)
    {
        const FVector Eye=Walker->Lens->GetComponentLocation();
        return FVector::Dist(Eye,Actor->FocusPoint())<255.&&FindPickup().Kind==FCampusInteraction::None&&
            GetWorld()->LineTraceTestByChannel(Eye,Actor->FocusPoint(),ECC_Visibility,
                FCollisionQueryParams(SCENE_QUERY_STAT(CheckClosedDoor),true,Walker));
    }
    if(Stage==909)return Waypoint==2&&!bDemo&&VisitLoot[0].Slot==Slot&&G->Stock[Slot]==(DreamGear::Rune(Slot)?3:1);
    if(Target.Kind!=FCampusInteraction::Pickup||Target.Index!=LootTestIndex)return false;
    if(Stage==908)return Waypoint==1&&G->Stock[Slot]==DreamGear::StackLimit(Slot)&&NoticeTime==0;
    return Waypoint==2&&Slot==Stage-884&&G->Stock[Slot]==2;
}
