#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "ARDungeonCheckpointSubsystem.h"
#include "ARDungeonEncounterFlowComponent.generated.h"

class AActor;
class AARDungeonEncounterGroupActor;
class UARDungeonGridMovementComponent;
class UARDungeonCombatManagerComponent;
class UARDungeonCheckpointSubsystem;
class AARDungeonCombatArenaActor;
class UARDungeonCombatTimelineWidget;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FARDungeonEncounterFlowEvent, AARDungeonEncounterGroupActor*, EncounterGroup);

UCLASS(ClassGroup=(ARDungeon), meta=(BlueprintSpawnableComponent))
class ARDUNGEONPROTOTYPE_API UARDungeonEncounterFlowComponent : public UActorComponent
{
    GENERATED_BODY()
public:
    UARDungeonEncounterFlowComponent();
    virtual void BeginPlay() override;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Encounter Flow")
    TObjectPtr<UARDungeonCombatManagerComponent> CombatManager = nullptr;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Encounter Flow")
    TObjectPtr<AActor> CombatCameraActor = nullptr;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Encounter Flow")
    TObjectPtr<AARDungeonCombatArenaActor> CombatArenaActor = nullptr;
    
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Encounter Flow|UI")
    TSubclassOf<UARDungeonCombatTimelineWidget> CombatTimelineWidgetClass;
    
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Encounter Flow", meta=(ClampMin="0.0"))
    float CameraBlendDuration = 0.5f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Encounter Flow|Timing", meta=(ClampMin="0.0"))
    float CombatIntroDelay = 3.0f;

    UPROPERTY(BlueprintAssignable, Category="Encounter Flow")
    FARDungeonEncounterFlowEvent OnExplorationResumed;

    UFUNCTION(BlueprintCallable, Category="ARDungeon|Encounter")
    bool StartEncounter(AARDungeonEncounterGroupActor* EncounterGroup);

private:
    UPROPERTY()
    TObjectPtr<AARDungeonEncounterGroupActor> ActiveGroup = nullptr;

    UPROPERTY()
    TArray<TObjectPtr<AActor>> SpawnedEnemies;

    UPROPERTY()
    TObjectPtr<UARDungeonCombatTimelineWidget> CombatTimelineWidget = nullptr;
    
    UPROPERTY()
    TObjectPtr<UARDungeonGridMovementComponent> GridMovement = nullptr;

    UPROPERTY()
    TObjectPtr<UARDungeonCheckpointSubsystem> CheckpointSubsystem = nullptr;

    FTransform SavedExplorationTransform;
    FIntPoint SavedGridCoordinate = FIntPoint::ZeroValue;
    int32 SavedFacingIndex = 0;
    bool bEncounterInProgress = false;
    FTimerHandle CombatIntroTimerHandle;                                  
    void StartCombatAfterIntro();

    UFUNCTION()
    void HandleEncounterDetected(AARDungeonEncounterGroupActor* EncounterGroup);

    UFUNCTION()
    void HandleCombatEnded(bool bPlayerWon);

    UFUNCTION()
    void HandleCheckpointRestored(const FARDungeonCheckpointSnapshot& Snapshot, const TArray<FName>& DefeatedEncounterIds);

    void DestroySpawnedEnemies();
    void SetCameraTarget(AActor* ViewTarget);
    void ResumeExplorationAtSavedPosition();
    void ShowCombatTimelineWidget();
    void HideCombatTimelineWidget();
};
