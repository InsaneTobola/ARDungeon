#include "ARDungeonCheckpointSubsystem.h"

#include "GameFramework/Actor.h"

#include "Kismet/GameplayStatics.h"
#include "ARDungeonParticipantComponent.h"

UARDungeonCheckpointSaveGame* UARDungeonCheckpointSubsystem::LoadCheckpoint() const
{
    if (!UGameplayStatics::DoesSaveGameExist(SaveSlotName, SaveUserIndex)) return nullptr;
    return Cast<UARDungeonCheckpointSaveGame>(UGameplayStatics::LoadGameFromSlot(SaveSlotName, SaveUserIndex));
}

bool UARDungeonCheckpointSubsystem::HasCheckpoint() const
{
    return UGameplayStatics::DoesSaveGameExist(SaveSlotName, SaveUserIndex);
}

bool UARDungeonCheckpointSubsystem::CreateCheckpoint(const FARDungeonCheckpointSnapshot& Snapshot)
{
    UARDungeonCheckpointSaveGame* Save = Cast<UARDungeonCheckpointSaveGame>(UGameplayStatics::CreateSaveGameObject(UARDungeonCheckpointSaveGame::StaticClass()));
    if (!Save) return false;
    Save->Snapshot = Snapshot;
    Save->DefeatedEncounterIds.Reset();
    return UGameplayStatics::SaveGameToSlot(Save, SaveSlotName, SaveUserIndex);
}

bool UARDungeonCheckpointSubsystem::RegisterEncounterDefeated(const FName EncounterId)
{
    if (EncounterId.IsNone()) return false;
    UARDungeonCheckpointSaveGame* Save = LoadCheckpoint();
    if (!Save) return false;
    Save->DefeatedEncounterIds.AddUnique(EncounterId);
    return UGameplayStatics::SaveGameToSlot(Save, SaveSlotName, SaveUserIndex);
}

bool UARDungeonCheckpointSubsystem::RestoreCheckpoint(AActor* PlayerActor)
{
    UARDungeonCheckpointSaveGame* Save = LoadCheckpoint();
    if (!Save) return false;

    const FARDungeonCheckpointSnapshot Snapshot = Save->Snapshot;
    if (IsValid(PlayerActor))
    {
        PlayerActor->SetActorTransform(Snapshot.PlayerTransform);
        if (UARDungeonParticipantComponent* Participant = PlayerActor->FindComponentByClass<UARDungeonParticipantComponent>())
        {
            Participant->SetHealthValue(Snapshot.Health);
            Participant->SetManaValue(Snapshot.Mana);
        }
    }

    OnCheckpointRestored.Broadcast(Snapshot, Save->DefeatedEncounterIds);
    return true;
}
