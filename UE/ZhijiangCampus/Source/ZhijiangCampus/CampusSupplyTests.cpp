#include "CampusGuide.h"
#include "CampusWalker.h"
#include "DreamGear.h"
#include "Camera/CameraComponent.h"
#include "Components/StaticMeshComponent.h"

namespace
{
    using namespace DreamGear;
    constexpr int SupplyItems[]={EnergyCharm,Noodles,Chips,Coke,CokeZero,Pepsi,PepsiZero};
    constexpr int Meals[]={Noodles,Chips,Coke,CokeZero,Pepsi,PepsiZero};
    constexpr float MealHealthDelta[]={50.f,25.f,30.f,22.f,-3.f,32.f};
    static_assert(UE_ARRAY_COUNT(MealHealthDelta)==UE_ARRAY_COUNT(Meals));

    int SupplySlot(int Stage)
    {
        if(Stage<=861)return SupplyItems[Stage-855];
        if(Stage<=867)return Meals[Stage-862];
        if(Stage==870)return Swift;
        if(Stage==871)return Noodles;
        if(Stage==872)return Pepsi;
        return EnergyCharm;
    }

    bool SupplyPose(ACampusWalker* Walker,int Slot,bool Eating)
    {
        TInlineComponentArray<UStaticMeshComponent*> Parts(Walker);
        auto Visible=[&](const TCHAR* Name)->const UStaticMeshComponent*
        {
            const auto* Asset=DreamGear::Mesh(Name);
            for(const auto* Part:Parts)
                if(Asset&&Part->GetStaticMesh()==Asset&&Part->IsVisible()&&!Part->bHiddenInGame&&
                    !Part->GetComponentTransform().ContainsNaN())return Part;
            return nullptr;
        };
        const auto* Held=Visible(Item(Slot).Mesh);
        if(!Held)return false;
        const auto Eye=Walker->Lens->GetComponentTransform();
        const FVector Center=Eye.InverseTransformPosition(Held->GetComponentLocation());
        if(Center.X<16.||Center.X>55.||FMath::Abs(Center.Y)>Center.X*.66)return false;
        if(Slot==EnergyCharm)return !!Visible(TEXT("CharmGlove"));
        if(Slot==Noodles||Slot==Chips)
        {
            const bool Cup=Slot==Noodles;
            if(!Visible(Cup?TEXT("CupGlove"):TEXT("BagGlove")))return false;
            const auto* Hand=Visible(Cup?TEXT("ChopstickGlove"):TEXT("PinchGlove"));
            const auto* Bite=Visible(Cup?TEXT("NoodleBite"):TEXT("ChipBite"));
            if(!Eating)return !Bite&&(Cup?Hand!=nullptr:Hand==nullptr);
            return Hand&&Bite&&Bite->GetComponentLocation().Equals(Hand->GetComponentLocation(),.02)&&
                Held->GetComponentTransform().InverseTransformPosition(Bite->GetComponentLocation()).Z>(Cup?6.:8.);
        }
        // A drink actually turns toward the eye. Grip and can stay together.
        const auto* Hand=Visible(TEXT("CanGlove"));
        const auto Axis=Eye.InverseTransformVectorNoScale(Held->GetUpVector());
        return Hand&&FVector::Dist(Hand->GetComponentLocation(),Held->GetComponentLocation())<2.&&
            (Eating?Axis.X<-.35&&Center.X<30.:Axis.Z>.92&&Center.X>30.);
    }
}

void ACampusGuide::SupplyStage(int Stage)
{
    Visit(3);
    Walker->Place(FVector(-2310,-21140,99.08),FRotator(-3,12,0));
    TimeLight(2);
    auto* G=Walker->Gear.Get();
    G->ResetSupplies();
    G->Health=100.f;
    G->Select(SupplySlot(Stage),true);
    HintTime=NoticeTime=TravelFade=G->WheelHint=0;
    Waypoint=0;
}

void ACampusGuide::SupplyTick(int Stage)
{
    using namespace DreamGear;
    // Freeze each preview at the same instant while the renderer warms up.
    if(TourFrames!=1)return;
    auto* G=Walker->Gear.Get();
    auto Advance=[&](int Steps,float Dt=.05f)
    {
        for(int J=0;J<Steps;++J)G->Update(Dt,this,false,false,Zoom,false);
        G->MoveCamera(Dt,FVector2D::ZeroVector,0,false,false);
    };
    Advance(2);
    if(G->Energy!=UDreamGear::MaxEnergy||G->Health!=100.f||G->bEnergySealed)return;
    for(int I:Runes)if(G->Stock[I]!=3)return;
    for(int I:Meals)if(G->Stock[I]!=1)return;
    if(G->Stock[EnergyCharm]!=3)return;
    Waypoint=1;
    if(Stage<=861)return;
    if(Stage<=867)
    {
        G->Trigger(false,false,true,true);
        Advance(Stage<=863?10:11);
        return;
    }
    if(Stage==868)
    {
        G->CastRune(EnergyCharm);
        if(G->Stock[EnergyCharm]!=3||G->Energy!=UDreamGear::MaxEnergy)return;
        G->Energy=0;
        Advance(180,.1f);
        if(G->Energy!=0)return;
        for(int Used=1;Used<=3;++Used)
        {
            G->CastRune(EnergyCharm);
            Advance(2);
            if(G->Stock[EnergyCharm]!=3-Used||G->Energy!=Used||G->Selected!=EnergyCharm||!G->StableHold())return;
            Advance(10);
        }
        Waypoint=2;
    }
    else if(Stage==869)
    {
        G->Energy=1;
        G->bEnergySealed=true;
        G->CastRune(EnergyCharm);
        if(G->Energy==1&&G->Stock[EnergyCharm]==3)
        {
            G->CastRune(Swift);
            Waypoint=2;
        }
        G->bEnergySealed=false;
    }
    else if(Stage==870)
    {
        G->CastRune(Swift);
        Advance(15);
        if(G->Stock[Swift]!=2||G->Energy!=UDreamGear::MaxEnergy-1||G->Remaining[Swift]<=0)return;
        const float Before=G->Cooldown[Swift];
        G->CastRune(Swift);
        if(Before>0&&G->Cooldown[Swift]==Before)Waypoint=2;
    }
    else if(Stage==871)
    {
        for(int I=0;I<UE_ARRAY_COUNT(Meals);++I)
        {
            const int Slot=Meals[I];
            G->Select(Slot,true);
            G->Health=10.f;
            G->Trigger(false,false,true,true);
            Advance(19,.06f); // Only passive regeneration before the last bite.
            if(G->EatProgress()<.97f||G->Stock[Slot]!=1||!FMath::IsNearlyEqual(G->Health,10.f+.18f*1.14f,.01f))return;
            Advance(1,.02f);
            const float Expected=10.f+.18f*1.16f+MealHealthDelta[I];
            if(G->Selected!=Empty||G->EatProgress()!=0||G->Stock[Slot]!=0||
                !FMath::IsNearlyEqual(G->Health,Expected,.01f))return;
            G->Trigger(false,false,true,true);
            Advance(1);
            if(G->EatProgress()!=0||G->Stock[Slot]!=0||!FMath::IsNearlyEqual(G->Health,Expected+.009f,.01f))return;
            ++Waypoint;
        }
        for(int Slot:{Pepsi,PepsiZero})
        {
            G->AdjustStock(Slot,1);
            G->Select(Slot,true);
            G->Health=Slot==Pepsi?2.f:98.f;
            G->Trigger(false,false,true,true);
            Advance(12,.1f);
            if(G->Stock[Slot]||G->Health!=(Slot==Pepsi?1.f:100.f))return;
            ++Waypoint;
        }
    }
    else if(Stage==872)
    {
        G->Trigger(false,false,true,true);
        Advance(12);
        if(G->EatProgress()<.5f||G->Stock[Pepsi]!=1)return;
        G->Equip(Kite);
        Advance(26);
        Waypoint=2;
    }
}

bool ACampusGuide::SupplyAudit(int Stage) const
{
    using namespace DreamGear;
    const auto* G=Walker->Gear.Get();
    const int Slot=SupplySlot(Stage);
    UE_LOG(LogTemp,Display,TEXT("SUPPLY_QA %d checkpoint=%d held=%d stock=%d energy=%d hp=%.2f eating=%.3f"),
        Stage,Waypoint,G->Selected,G->Stock[G->Selected],G->Energy,G->Health,G->EatProgress());
    if(!Waypoint||Page!=ECampusPage::Walk||bFree||G->bWheel||G->Changing()||!G->Active())return false;
    if(Stage==868||Stage==871)
    {
        if(G->Selected!=Empty||!G->CheckMeshes()||G->EatProgress()!=0||G->Energy!=UDreamGear::MaxEnergy)return false;
        if(Stage==868)return Waypoint==2&&G->Stock[EnergyCharm]==0;
        for(int I:Meals)if(G->Stock[I]!=0)return false;
        return Waypoint==9;
    }
    if(!G->StableHold())return false;
    if(Stage<=867)
    {
        const bool Eating=Stage>=862;
        const float Progress=G->EatProgress();
        return G->Selected==Slot&&G->Stock[Slot]==(Slot==EnergyCharm?3:1)&&G->Health==100.f&&
            (Eating?(Progress>.42f&&Progress<.5f):Progress==0)&&
            SupplyPose(Walker.Get(),Slot,Eating);
    }
    if(G->EatProgress()!=0)return false;
    if(Stage==869)return Waypoint==2&&G->Energy==1&&G->Stock[Swift]==3&&!G->Remaining[Swift]&&!G->Cooldown[Swift];
    if(Stage==870)return Waypoint==2&&G->Stock[Swift]==2&&G->Energy==UDreamGear::MaxEnergy-1;
    return Stage==872&&Waypoint==2&&G->Selected==Kite&&G->Stock[Pepsi]==1&&G->Health==100.f;
}
