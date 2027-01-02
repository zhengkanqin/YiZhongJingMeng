#include "CampusGuide.h"
#include "CampusDoors.h"
#include "CampusWalker.h"
#include "DreamGear.h"
#include "Camera/CameraComponent.h"
#include "Components/PointLightComponent.h"
#include "GameFramework/CharacterMovementComponent.h"

namespace WisdomLake
{
    // Match the boat, desk and return plaque modelled in Tools/WisdomLake.py.
    const FVector Boat(27635,10735,20);
    const FVector Origin(24870,8140,-900);
    const FVector Desk=Origin+FVector(105,0,107);
    const FVector Portal=Origin+FVector(-551,0,188);
}

void ACampusGuide::SetLakeStudy(bool Inside)
{
    bInLakeStudy=Inside&&IsValid(LakeStudy);
    if(!IsValid(LakeStudy))return;
    LakeStudy->SetActorHiddenInGame(!bInLakeStudy);
    LakeStudy->SetActorEnableCollision(bInLakeStudy);
    // Light sources live on the room, never in the surface actor or its sky capture.
    TInlineComponentArray<UPointLightComponent*> Lights;
    LakeStudy->GetComponents(Lights);
    if(bInLakeStudy&&Lights.IsEmpty())
    {
        auto Add=[this](FVector P,FLinearColor Color,float Power,float Range,float Radius)
        {
            auto* L=NewObject<UPointLightComponent>(LakeStudy);
            L->SetMobility(EComponentMobility::Movable);
            L->SetCastShadows(P.X>400.);
            L->SetIntensityUnits(ELightUnits::Lumens);
            L->SetLightColor(Color);
            L->SetIntensity(Power);
            L->SetAttenuationRadius(Range);
            L->SetSourceRadius(Radius);
            L->SetWorldLocation(WisdomLake::Origin+P);
            L->RegisterComponent();
        };
        Add({403,0,287},{.16f,.71f,1.f},346,625,69);
        Add({-390,0,260},{.28f,.57f,.76f},154,537,88);
        Add({99,-83,144},{1.f,.57f,.24f},49,253,20);
        for(double Side:{-1.,1.})Add({-15,331*Side,311},{1.f,.55f,.23f},174,491,60);
    }
    else for(auto* L:Lights)L->SetVisibility(bInLakeStudy);
}

bool ACampusGuide::InStudyBounds(const FVector& P) const
{
    const FVector D=P-WisdomLake::Origin;
    return FMath::Abs(D.X)<600. && FMath::Abs(D.Y)<500. && D.Z>0. && D.Z<560.;
}

FCampusInteraction ACampusGuide::LakeInteraction() const
{
    using namespace WisdomLake;
    using Target=FCampusInteraction;
    if(!IsValid(LakeStudy)||!Walker->GetCharacterMovement()->IsMovingOnGround())return {};
    const FVector Eye=Walker->Lens->GetComponentLocation();
    const FVector Aim=GetControlRotation().Vector();
    auto Seen=[&](const FVector& P,double Range)
    {
        const FVector Delta=P-Eye;
        return Delta.SizeSquared()<Range*Range&&Delta.GetSafeNormal().Dot(Aim)>.74;
    };
    if(!bInLakeStudy)
    {
        if(Seen(Boat,398.))return {Target::PaperBoat,Boat};
        return {};
    }
    if(Seen(Portal,324.))return {Target::Shore,Portal};
    if(Seen(Desk,237.))return {Target::Letter,Desk};
    return {};
}

void ACampusGuide::UseLake(const FCampusInteraction& Target)
{
    using namespace WisdomLake;
    if(Target.Kind==FCampusInteraction::Letter)
    {
        Message(TEXT("致未来的你　　那年没说完的话，替我带到明天吧。"),5.f);
        MenuTone(5);
        return;
    }
    if(Target.Kind==FCampusInteraction::Shore)
    {
        Visit(5);
        MenuTone(6);
        return;
    }
    FVector Standing;
    SetLakeStudy(true);
    if(!bInLakeStudy||!Walker->FindStandingPlace(Origin-FVector(408,0,0),Standing))
    {
        SetLakeStudy(false);
        return;
    }
    Walker->Gear->Suspend();
    Walker->Place(Standing,FRotator(1,0,0));
    Walker->Gear->Resume();
    LastGround=Standing;
    Walker->Lens->SetFieldOfView(Zoom);
    TravelFade=.62f;
    Message(TEXT("湖底书房　　转身可返回湖畔"),3.7f);
    MenuTone(6);
}
