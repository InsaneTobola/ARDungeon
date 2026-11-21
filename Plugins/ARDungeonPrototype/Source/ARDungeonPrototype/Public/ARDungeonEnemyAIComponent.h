#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "ARDungeonPrototypeTypes.h"
#include "ARDungeonEnemyAIComponent.generated.h"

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

private:
    UPROPERTY()
    TMap<FName, int32> UsageCounts;

    UPROPERTY()
    TArray<FARDungeonEnemyActionOverride> EncounterActionOverrides;

    int32 EncounterActionsPerTurnOverride = -1;

    TArray<FARDungeonEnemyActionDefinition> GetEffectiveActions() const;
    bool IsActionAvailable(const FARDungeonEnemyActionDefinition& Action) const;
    float GetDynamicWeight(const FARDungeonEnemyActionDefinition& Action) const;
    int32 SelectWeightedIndex(const TArray<float>& Weights) const;
    FARDungeonActionSelection BuildSelection(const FARDungeonEnemyActionDefinition& Action, bool bFallback);
    FARDungeonActionSelection BuildFallbackSelection();
};
