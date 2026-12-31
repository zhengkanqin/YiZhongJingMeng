#include "CampusPaths.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/CollisionProfile.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Engine/Level.h"
#include "GameFramework/Actor.h"

void CampusPaths::Install(UWorld* World)
{
    if(!IsValid(World)||!World->PersistentLevel)return;
    const FName Id(TEXT("CampusLinks"));
    if(FindObjectFast<AActor>(World->PersistentLevel,Id))return;

    auto* Asset=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Campus/Props/SM_CampusLinks.SM_CampusLinks"));
    if(!Asset)
    {
        UE_LOG(LogTemp,Warning,TEXT("Missing campus paths. Run Tools/BuildFieldArt.ps1 to import them."));
        return;
    }
    // The mesh is in world centimetres with its plinths buried below the grass.
    // It remains in the world when the controller respawns or changes viewpoints.
    FActorSpawnParameters Spawn;
    Spawn.Name=Id;
    Spawn.ObjectFlags|=RF_Transient;
    Spawn.OverrideLevel=World->PersistentLevel;
    auto* Owner=World->SpawnActor<AActor>(Spawn);
    if(!Owner)return;
    auto* Surface=NewObject<UStaticMeshComponent>(Owner,Id,RF_Transient);
    Owner->SetRootComponent(Surface);
    Surface->SetMobility(EComponentMobility::Static);
    Surface->SetStaticMesh(Asset);
    Surface->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);
    Surface->SetGenerateOverlapEvents(false);
    Surface->SetCanEverAffectNavigation(false);
    Surface->SetCastShadow(false);
    Surface->SetReceivesDecals(true);
    Surface->RegisterComponent();
}
