#include "ARDungeonEnemyAIComponent.h"

#include "GameFramework/Actor.h"

#include "AbilitySystemInterface.h"
#include "AbilitySystemComponent.h"
#include "ARDungeonParticipantComponent.h"

UARDungeonEnemyAIComponent::UARDungeonEnemyAIComponent()
{
    PrimaryComponentTick.bCanEverTick = false;
}

void UARDungeonEnemyAIComponent::ConfigureEncounterOverrides(
    const TArray<FARDungeonEnemyActionOverride>& InActionOverrides,
    const int32 InActionsPerTurnOverride)
{
    EncounterActionOverrides = InActionOverrides;
    EncounterActionsPerTurnOverride = InActionsPerTurnOverride;
    UsageCounts.Reset();
}

TArray<FARDungeonEnemyActionDefinition> UARDungeonEnemyAIComponent::GetEffectiveActions() const
{
    if (!EnemyDefinition) return {};
    TArray<FARDungeonEnemyActionDefinition> EffectiveActions = EnemyDefinition->Actions;
    for (const FARDungeonEnemyActionOverride& Override : EncounterActionOverrides)
    {
        if (Override.ActionId.IsNone()) continue;
        const int32 ExistingIndex = EffectiveActions.IndexOfByPredicate([&Override](const FARDungeonEnemyActionDefinition& Existing)
        {
            return Existing.ActionId == Override.ActionId;
        });
        if (ExistingIndex != INDEX_NONE) EffectiveActions[ExistingIndex].HitSequence = Override.HitSequence;
    }
    return EffectiveActions;
}

int32 UARDungeonEnemyAIComponent::GetActionsPerTurn() const
{
    if (EncounterActionsPerTurnOverride >= 1) return EncounterActionsPerTurnOverride;
    return EnemyDefinition ? FMath::Max(1, EnemyDefinition->ActionsPerTurn) : 1;
}

int32 UARDungeonEnemyAIComponent::GetUsageCount(const FName ActionId) const
{
    return UsageCounts.FindRef(ActionId);
}

void UARDungeonEnemyAIComponent::ResetUsageCountsForNewTurn()
{
    UsageCounts.Reset();
}

bool UARDungeonEnemyAIComponent::IsActionAvailable(const FARDungeonEnemyActionDefinition& Action) const
{
    const int32 Uses = UsageCounts.FindRef(Action.ActionId);
    if (Action.MaxUsesPerTurn >= 0 && Uses >= Action.MaxUsesPerTurn) return false;

    if (Action.MinHealthPercent > Action.MaxHealthPercent) return false;

    if (Action.MinHealthPercent > 0.0f || Action.MaxHealthPercent < 1.0f)
    {
        const AActor* Owner = GetOwner();
        const UARDungeonParticipantComponent* Participant = Owner
            ? Owner->FindComponentByClass<UARDungeonParticipantComponent>()
            : nullptr;
        if (!Participant) return false;
        const float MaxHealth = FMath::Max(1.0f, Participant->GetMaxHealth());
        const float HealthPercent = FMath::Clamp(Participant->GetHealth() / MaxHealth, 0.0f, 1.0f);
        if (HealthPercent < Action.MinHealthPercent || HealthPercent > Action.MaxHealthPercent) return false;
    }

    if (!Action.AvailabilityQuery.IsEmpty())
    {
        const AActor* Owner = GetOwner();
        const IAbilitySystemInterface* ASI = Owner ? Cast<IAbilitySystemInterface>(Owner) : nullptr;
        const UAbilitySystemComponent* ASC = ASI ? ASI->GetAbilitySystemComponent() : nullptr;
        if (!ASC) return false;
        FGameplayTagContainer OwnedTags;
        ASC->GetOwnedGameplayTags(OwnedTags);
        if (!Action.AvailabilityQuery.Matches(OwnedTags)) return false;
    }
    return Action.AbilityClass != nullptr;
}

float UARDungeonEnemyAIComponent::GetDynamicWeight(const FARDungeonEnemyActionDefinition& Action) const
{
    if (Action.WeightByUseCount.Num() == 0) return 1.0f;
    const int32 Uses = UsageCounts.FindRef(Action.ActionId);
    const FARDungeonWeightByUse* BestStep = nullptr;
    for (const FARDungeonWeightByUse& Step : Action.WeightByUseCount)
    {
        if (Step.UseCount <= Uses && (!BestStep || Step.UseCount > BestStep->UseCount)) BestStep = &Step;
    }
    if (!BestStep)
    {
        for (const FARDungeonWeightByUse& Step : Action.WeightByUseCount)
        {
            if (!BestStep || Step.UseCount < BestStep->UseCount) BestStep = &Step;
        }
    }
    return BestStep ? FMath::Max(0.0f, BestStep->Weight) : 0.0f;
}

int32 UARDungeonEnemyAIComponent::SelectWeightedIndex(const TArray<float>& Weights) const
{
    float TotalWeight = 0.0f;
    for (const float Weight : Weights) TotalWeight += FMath::Max(0.0f, Weight);
    if (TotalWeight <= KINDA_SMALL_NUMBER) return INDEX_NONE;

    float Pick = FMath::FRand() * TotalWeight;
    for (int32 Index = 0; Index < Weights.Num(); ++Index)
    {
        Pick -= FMath::Max(0.0f, Weights[Index]);
        if (Pick < 0.0f) return Index;
    }
    return Weights.Num() - 1;
}

FARDungeonActionSelection UARDungeonEnemyAIComponent::BuildSelection(
    const FARDungeonEnemyActionDefinition& Action,
    const bool bFallback)
{
    FARDungeonActionSelection Result;
    Result.bIsValid = Action.AbilityClass != nullptr;
    Result.bUsedFallback = bFallback;
    Result.ActionId = Action.ActionId;
    Result.Category = Action.Category;
    Result.AbilityClass = Action.AbilityClass;
    Result.HitSequence = Action.HitSequence;
    if (Result.bIsValid) UsageCounts.FindOrAdd(Action.ActionId)++;
    return Result;
}

FARDungeonActionSelection UARDungeonEnemyAIComponent::BuildFallbackSelection()
{
    if (!EnemyDefinition) return {};
    const TArray<FARDungeonEnemyActionDefinition> EffectiveActions = GetEffectiveActions();

    // Prefer the effective ATTACK entry so the regular action and fallback use the same ability definition.
    for (const FARDungeonEnemyActionDefinition& Action : EffectiveActions)
    {
        if (Action.Category == EARDungeonActionCategory::Attack &&
            Action.ActionId == EnemyDefinition->DefaultBasicAttackActionId &&
            Action.AbilityClass)
        {
            return BuildSelection(Action, true);
        }
    }

    // Data validation should flag this configuration: fallback is mandatory and should also be a regular ATTACK.
    if (!EnemyDefinition->DefaultBasicAttackAbility) return {};
    FARDungeonActionSelection Result;
    Result.bIsValid = true;
    Result.bUsedFallback = true;
    Result.ActionId = EnemyDefinition->DefaultBasicAttackActionId;
    Result.Category = EARDungeonActionCategory::Attack;
    Result.AbilityClass = EnemyDefinition->DefaultBasicAttackAbility;
    UsageCounts.FindOrAdd(Result.ActionId)++;
    return Result;
}

FARDungeonActionSelection UARDungeonEnemyAIComponent::SelectNextAction()
{
    if (!EnemyDefinition) return {};

    TMap<EARDungeonActionCategory, TArray<int32>> AvailableByCategory;
    const TArray<FARDungeonEnemyActionDefinition> EffectiveActions = GetEffectiveActions();

    // Stage 1: filter actions and categories, then normalize weights among what remains.
    for (int32 Index = 0; Index < EffectiveActions.Num(); ++Index)
    {
        const FARDungeonEnemyActionDefinition& Action = EffectiveActions[Index];
        if (!IsActionAvailable(Action)) continue;
        AvailableByCategory.FindOrAdd(Action.Category).Add(Index);
    }

    TArray<EARDungeonActionCategory> Categories;
    TArray<float> CategoryWeights;
    for (const TPair<EARDungeonActionCategory, TArray<int32>>& Pair : AvailableByCategory)
    {
        const float* ConfiguredWeight = EnemyDefinition->CategoryWeights.Find(Pair.Key);
        const float CategoryWeight = ConfiguredWeight ? FMath::Max(0.0f, *ConfiguredWeight) : 0.0f;
        if (CategoryWeight <= 0.0f) continue;

        float TotalActionWeight = 0.0f;
        for (const int32 ActionIndex : Pair.Value)
        {
            TotalActionWeight += GetDynamicWeight(EffectiveActions[ActionIndex]);
        }
        if (TotalActionWeight <= KINDA_SMALL_NUMBER) continue;

        Categories.Add(Pair.Key);
        CategoryWeights.Add(CategoryWeight);
    }

    const int32 CategoryIndex = SelectWeightedIndex(CategoryWeights);
    if (CategoryIndex == INDEX_NONE) return BuildFallbackSelection();

    const EARDungeonActionCategory SelectedCategory = Categories[CategoryIndex];
    const TArray<int32>& CandidateIndices = AvailableByCategory[SelectedCategory];
    TArray<float> ActionWeights;
    ActionWeights.Reserve(CandidateIndices.Num());
    for (const int32 ActionIndex : CandidateIndices)
    {
        ActionWeights.Add(GetDynamicWeight(EffectiveActions[ActionIndex]));
    }

    // Stage 2: choose one available action by its current usage-adjusted weight.
    const int32 ActionChoice = SelectWeightedIndex(ActionWeights);
    if (ActionChoice == INDEX_NONE) return BuildFallbackSelection();
    return BuildSelection(EffectiveActions[CandidateIndices[ActionChoice]], false);
}
