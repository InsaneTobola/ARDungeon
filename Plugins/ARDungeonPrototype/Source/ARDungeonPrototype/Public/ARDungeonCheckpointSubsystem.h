#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "GameFramework/SaveGame.h"

class AActor;
#include "ARDungeonCheckpointSubsystem.generated.h"

class UARDungeonParticipantComponent;

USTRUCT(BlueprintType)
struct FARDungeonCheckpointSnapshot
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame)
    FName LevelName = NAME_None;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame)
    FTransform PlayerTransform = FTransform::Identity;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame)
    FIntPoint GridCoordinate = FIntPoint::ZeroValue;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame)
    int32 FacingIndex = 0;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame)
    float Health = 100.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame)
    float Mana = 100.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame)
    int32 PlayerLevel = 1;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame)
    TMap<FName, float> AttributeValues;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame)
    TArray<FName> InventoryItemIds;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame)
    TArray<FName> EquipmentItemIds;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame)
    TArray<FName> UnlockedAbilityIds;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame)
    TArray<FName> OpenedPassageIds;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame)
    TMap<FName, bool> WorldFlags;
};

UCLASS()
class ARDUNGEONPROTOTYPE_API UARDungeonCheckpointSaveGame : public USaveGame
{
    GENERATED_BODY()
public:
    UPROPERTY(SaveGame)
    FARDungeonCheckpointSnapshot Snapshot;

    // Defeated encounters since this checkpoint are persisted so they can be reset after death/reload.
    UPROPERTY(SaveGame)
    TArray<FName> DefeatedEncounterIds;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FARDungeonCheckpointRestoredEvent, const FARDungeonCheckpointSnapshot&, Snapshot, const TArray<FName>&, DefeatedEncounterIds);

UCLASS()
class ARDUNGEONPROTOTYPE_API UARDungeonCheckpointSubsystem : public UGameInstanceSubsystem
{
    GENERATED_BODY()
public:
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Checkpoint")
    FString SaveSlotName = TEXT("ARDungeonCheckpoint");

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Checkpoint")
    int32 SaveUserIndex = 0;

    UPROPERTY(BlueprintAssignable, Category="Checkpoint Events")
    FARDungeonCheckpointRestoredEvent OnCheckpointRestored;

    UFUNCTION(BlueprintCallable, Category="ARDungeon|Checkpoint")
    bool CreateCheckpoint(const FARDungeonCheckpointSnapshot& Snapshot);

    UFUNCTION(BlueprintCallable, Category="ARDungeon|Checkpoint")
    bool RegisterEncounterDefeated(FName EncounterId);

    UFUNCTION(BlueprintCallable, Category="ARDungeon|Checkpoint")
    bool RestoreCheckpoint(AActor* PlayerActor);

    UFUNCTION(BlueprintPure, Category="ARDungeon|Checkpoint")
    bool HasCheckpoint() const;

private:
    UARDungeonCheckpointSaveGame* LoadCheckpoint() const;
};
