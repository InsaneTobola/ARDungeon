#include "ARDungeonEnemyAIComponent.h"

#include "GameFramework/Actor.h"
#include "ARDungeonCombatManagerComponent.h"
#include "ARDungeonStatusComponent.h"
#include "Engine/World.h"
#include "TimerManager.h"
#include "AbilitySystemInterface.h"
#include "AbilitySystemComponent.h"
#include "ARDungeonParticipantComponent.h"
#include "Components/WidgetComponent.h"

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

void UARDungeonEnemyAIComponent::BeginTurn(
    UARDungeonCombatManagerComponent* InCombatManager)
{
    if (!IsValid(InCombatManager) || bIsExecutingTurn)
    {
        return;
    }

    AActor* Owner = GetOwner();
    if (!IsValid(Owner))
    {
        return;
    }

    ActiveCombatManager = InCombatManager;

    RemainingActionSlots = GetActionsPerTurn();
    bIsExecutingTurn = true;
    bWaitingForAbility = false;
    
    SetEnemyTurnWidgetVisible(true);

    CurrentActionSelection = FARDungeonActionSelection{};
    CurrentAbilitySpecHandle = FGameplayAbilitySpecHandle();

    ResetUsageCountsForNewTurn();

    // Get the owner's Ability System Component.
    const IAbilitySystemInterface* ASI =
        Cast<IAbilitySystemInterface>(Owner);

    UAbilitySystemComponent* ASC =
        ASI ? ASI->GetAbilitySystemComponent() : nullptr;

    if (!ASC)
    {
        UE_LOG(
            LogTemp,
            Error,
            TEXT("[Enemy AI] Missing AbilitySystemComponent on %s"),
            *GetNameSafe(Owner)
        );

        FinishTurn();
        return;
    }

    // Remove any previous binding before registering a new one.
    if (BoundAbilitySystem.IsValid() &&
        AbilityEndedDelegateHandle.IsValid())
    {
        BoundAbilitySystem->OnAbilityEnded.Remove(
            AbilityEndedDelegateHandle
        );
    }

    BoundAbilitySystem = ASC;

    AbilityEndedDelegateHandle =
        ASC->OnAbilityEnded.AddUObject(
            this,
            &UARDungeonEnemyAIComponent::HandleAbilityEnded
        );

    UE_LOG(
        LogTemp,
        Warning,
        TEXT("[Enemy AI] %s turn started. Action slots: %d"),
        *GetNameSafe(Owner),
        RemainingActionSlots
    );

    ExecuteNextAction();
}


void UARDungeonEnemyAIComponent::ExecuteNextAction()
{
    if (!bIsExecutingTurn || bWaitingForAbility)
    {
        return;
    }

    AActor* Owner = GetOwner();

    if (!IsValid(Owner))
    {
        FinishTurn();
        return;
    }

    UAbilitySystemComponent* ASC = BoundAbilitySystem.Get();

    if (!ASC)
    {
        FinishTurn();
        return;
    }

    // Execute all remaining action slots.
    while (RemainingActionSlots > 0)
    {
        // Stun consumes an action slot without executing an ability.
        if (UARDungeonStatusComponent* Status =
            Owner->FindComponentByClass<UARDungeonStatusComponent>())
        {
            if (Status->ConsumeStunAction())
            {
                --RemainingActionSlots;

                UE_LOG(
                    LogTemp,
                    Warning,
                    TEXT("[Enemy AI] %s lost an action due to Stun. Remaining: %d"),
                    *GetNameSafe(Owner),
                    RemainingActionSlots
                );

                continue;
            }
        }

        // Every selected action consumes one slot.
        --RemainingActionSlots;

        CurrentActionSelection = SelectNextAction();

        if (!CurrentActionSelection.bIsValid ||
            !CurrentActionSelection.AbilityClass)
        {
            UE_LOG(
                LogTemp,
                Error,
                TEXT("[Enemy AI] No valid action available for %s"),
                *GetNameSafe(Owner)
            );

            continue;
        }

        // Find the ability already granted to this enemy's ASC.
        FGameplayAbilitySpec* AbilitySpec =
            ASC->FindAbilitySpecFromClass(
                CurrentActionSelection.AbilityClass.Get()
            );

        if (!AbilitySpec)
        {
            UE_LOG(
                LogTemp,
                Error,
                TEXT("[Enemy AI] Ability %s is not granted to %s"),
                *GetNameSafe(CurrentActionSelection.AbilityClass),
                *GetNameSafe(Owner)
            );

            continue;
        }

        CurrentAbilitySpecHandle = AbilitySpec->Handle;
        bWaitingForAbility = true;

        UE_LOG(
            LogTemp,
            Warning,
            TEXT("[Enemy AI] %s executing action: %s"),
            *GetNameSafe(Owner),
            *CurrentActionSelection.ActionId.ToString()
        );

        const bool bActivated =
            ASC->TryActivateAbility(CurrentAbilitySpecHandle);

        if (!bActivated)
        {
            bWaitingForAbility = false;
            CurrentAbilitySpecHandle = FGameplayAbilitySpecHandle();

            UE_LOG(
                LogTemp,
                Error,
                TEXT("[Enemy AI] Failed to activate ability for action: %s"),
                *CurrentActionSelection.ActionId.ToString()
            );

            continue;
        }

        // Wait until the ability ends before selecting another action.
        return;
    }

    FinishTurn();
}


void UARDungeonEnemyAIComponent::HandleAbilityEnded(
    const FAbilityEndedData& AbilityEndedData)
{
    if (!bIsExecutingTurn || !bWaitingForAbility)
    {
        return;
    }

    // Ignore abilities unrelated to the currently executed action.
    if (AbilityEndedData.AbilitySpecHandle != CurrentAbilitySpecHandle)
    {
        return;
    }

    UE_LOG(
        LogTemp,
        Warning,
        TEXT("[Enemy AI] Action %s ended. Cancelled: %s"),
        *CurrentActionSelection.ActionId.ToString(),
        AbilityEndedData.bWasCancelled ? TEXT("TRUE") : TEXT("FALSE")
    );

    bWaitingForAbility = false;
    CurrentAbilitySpecHandle = FGameplayAbilitySpecHandle();

    // Defer the next action to avoid starting another ability
    // inside the previous ability's end callback.
    if (UWorld* World = GetWorld())
    {
        World->GetTimerManager().SetTimerForNextTick(
            FTimerDelegate::CreateUObject(
                this,
                &UARDungeonEnemyAIComponent::ExecuteNextAction
            )
        );
    }
    else
    {
        ExecuteNextAction();
    }
}


void UARDungeonEnemyAIComponent::FinishTurn()
{
    if (!bIsExecutingTurn)
    {
        return;
    }
    
    SetEnemyTurnWidgetVisible(false);

    UE_LOG(
        LogTemp,
        Warning,
        TEXT("[Enemy AI] %s finished its turn"),
        *GetNameSafe(GetOwner())
    );

    bIsExecutingTurn = false;
    bWaitingForAbility = false;

    RemainingActionSlots = 0;
    CurrentAbilitySpecHandle = FGameplayAbilitySpecHandle();

    // Unbind from the ASC.
    if (BoundAbilitySystem.IsValid() &&
        AbilityEndedDelegateHandle.IsValid())
    {
        BoundAbilitySystem->OnAbilityEnded.Remove(
            AbilityEndedDelegateHandle
        );
    }

    BoundAbilitySystem.Reset();
    AbilityEndedDelegateHandle.Reset();

    UARDungeonCombatManagerComponent* Manager =
        ActiveCombatManager.Get();

    ActiveCombatManager.Reset();

    // Advance only if this enemy is still the active participant.
    if (IsValid(Manager) &&
        Manager->GetCurrentParticipant() == GetOwner())
    {
        Manager->EndCurrentTurn();
    }
}

void UARDungeonEnemyAIComponent::SetEnemyTurnWidgetVisible(
    const bool bVisible)
{
    AActor* Owner = GetOwner();

    if (!IsValid(Owner))
    {
        return;
    }

    // Find the Widget Component by its Component Tag.
    if (!IsValid(EnemyTurnWidgetComponent))
    {
        TArray<UWidgetComponent*> WidgetComponents;
        Owner->GetComponents<UWidgetComponent>(WidgetComponents);

        for (UWidgetComponent* WidgetComponent : WidgetComponents)
        {
            if (IsValid(WidgetComponent) &&
                WidgetComponent->ComponentHasTag(
                    FName(TEXT("EnemyTurnWidget"))))
            {
                EnemyTurnWidgetComponent = WidgetComponent;
                break;
            }
        }
    }

    if (!IsValid(EnemyTurnWidgetComponent))
    {
        if (bVisible)
        {
            UE_LOG(
                LogTemp,
                Warning,
                TEXT("[Enemy AI] EnemyTurnWidget component not found on %s."),
                *GetNameSafe(Owner)
            );
        }

        return;
    }

    EnemyTurnWidgetComponent->SetHiddenInGame(!bVisible, true);
    EnemyTurnWidgetComponent->SetVisibility(bVisible, true);

    UE_LOG(
        LogTemp,
        Log,
        TEXT("[Enemy AI] EnemyTurnWidget %s on %s."),
        bVisible ? TEXT("shown") : TEXT("hidden"),
        *GetNameSafe(Owner)
    );
}