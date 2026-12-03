#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "AbilitySystemComponent.h"
#include "Abilities/GameplayAbilityTypes.h"
#include "ARDungeonPrototypeTypes.h"
#include "ARDungeonEnemyAIComponent.generated.h"

class UWidgetComponent;
class UARDungeonCombatManagerComponent;

UCLASS(ClassGroup=(ARDungeon), meta=(BlueprintSpawnableComponent))
class ARDUNGEONPROTOTYPE_API UARDungeonEnemyAIComponent : public UActorComponent
{
    GENERATED_BODY()
public:
    UARDungeonEnemyAIComponent();

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="AI")
    TObjectPtr<UARDungeonEnemyDefinition> EnemyDefinition = nullptr;

    UFUNCTION(BlueprintCallable, Category="ARDungeon|AI")
    void ConfigureEncounterOverrides(const TArray<FARDungeonEnemyActionOverride>& InActionOverrides, int32 InActionsPerTurnOverride = -1);

    UFUNCTION(BlueprintCallable, Category="ARDungeon|AI")
    FARDungeonActionSelection SelectNextAction();

    UFUNCTION(BlueprintCallable, Category="ARDungeon|AI")
    void ResetUsageCountsForNewTurn();

    UFUNCTION(BlueprintPure, Category="ARDungeon|AI")
    int32 GetActionsPerTurn() const;

    UFUNCTION(BlueprintPure, Category="ARDungeon|AI")
    int32 GetUsageCount(FName ActionId) const;
    
    void BeginTurn(UARDungeonCombatManagerComponent* InCombatManager);

    UFUNCTION(BlueprintPure, Category = "ARDungeon|AI")
    FARDungeonActionSelection GetCurrentActionSelection() const
    {
        return CurrentActionSelection;
    }

private:
    UPROPERTY()
    TMap<FName, int32> UsageCounts;

    UPROPERTY()
    TArray<FARDungeonEnemyActionOverride> EncounterActionOverrides;
    
    int32 EncounterActionsPerTurnOverride = -1;
    
    UPROPERTY(Transient)
    TObjectPtr<UWidgetComponent> EnemyTurnWidgetComponent = nullptr;

    void SetEnemyTurnWidgetVisible(bool bVisible);

    TArray<FARDungeonEnemyActionDefinition> GetEffectiveActions() const;
    bool IsActionAvailable(const FARDungeonEnemyActionDefinition& Action) const;
    float GetDynamicWeight(const FARDungeonEnemyActionDefinition& Action) const;
    int32 SelectWeightedIndex(const TArray<float>& Weights) const;
    FARDungeonActionSelection BuildSelection(const FARDungeonEnemyActionDefinition& Action, bool bFallback);
    FARDungeonActionSelection BuildFallbackSelection();
    
    void ExecuteNextAction();
    void HandleAbilityEnded(const FAbilityEndedData& AbilityEndedData);
    void FinishTurn();

    UPROPERTY(Transient)
    FARDungeonActionSelection CurrentActionSelection;

    TWeakObjectPtr<UAbilitySystemComponent> BoundAbilitySystem;
    TWeakObjectPtr<UARDungeonCombatManagerComponent> ActiveCombatManager;

    FDelegateHandle AbilityEndedDelegateHandle;
    FGameplayAbilitySpecHandle CurrentAbilitySpecHandle;

    int32 RemainingActionSlots = 0;

    bool bIsExecutingTurn = false;
    bool bWaitingForAbility = false;
    
    
};
