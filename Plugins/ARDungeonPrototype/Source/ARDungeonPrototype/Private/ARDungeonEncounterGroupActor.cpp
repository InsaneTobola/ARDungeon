#include "ARDungeonEncounterGroupActor.h"
#include "Components/SceneComponent.h"

AARDungeonEncounterGroupActor::AARDungeonEncounterGroupActor()
{
    PrimaryActorTick.bCanEverTick = false;
    USceneComponent* SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
    SetRootComponent(SceneRoot);
}

bool AARDungeonEncounterGroupActor::TryTriggerFromPlayerGrid(const FIntPoint PlayerGridCoordinate)
{
    if (bTriggered || bCompleted) return false;
    const int32 ManhattanDistance = FMath::Abs(GridCoordinate.X - PlayerGridCoordinate.X) + FMath::Abs(GridCoordinate.Y - PlayerGridCoordinate.Y);
    if (ManhattanDistance != 1) return false;
    TriggerEncounter();
    return true;
}

void AARDungeonEncounterGroupActor::TriggerEncounter()
{
    if (bTriggered || bCompleted || !EncounterDefinition) return;
    if (EncounterDefinition->Members.Num() < 1 || EncounterDefinition->Members.Num() > 4) return;
    bTriggered = true;
    OnEncounterTriggered.Broadcast(this);
}

void AARDungeonEncounterGroupActor::MarkEncounterCompleted()
{
    bCompleted = true;
    bTriggered = false;
}

void AARDungeonEncounterGroupActor::ResetEncounter()
{
    bTriggered = false;
    bCompleted = false;
    OnEncounterReset.Broadcast(this);
}
