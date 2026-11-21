#include "ARDungeonTargetingComponent.h"

#include "ARDungeonCombatRulesLibrary.h"

UARDungeonTargetingComponent::UARDungeonTargetingComponent()
{
    PrimaryComponentTick.bCanEverTick = false;
}

void UARDungeonTargetingComponent::BeginTargeting(
    UARDungeonSpellDefinition* Spell,
    const int32 InConfiguredSlotCount,
    const TArray<int32>& LivingTargetOrders)
{
    ActiveSpell = Spell;
    CurrentMode = Spell ? Spell->TargetMode : EARDungeonTargetMode::NoTarget;
    ConfiguredSlotCount = FMath::Clamp(InConfiguredSlotCount, 0, 4);
    LivingSlots = LivingTargetOrders;
    HoveredTargetOrder = 1;
    bTargetingActive = Spell != nullptr;

    if (!bTargetingActive) return;

    if (CurrentMode == EARDungeonTargetMode::Self || CurrentMode == EARDungeonTargetMode::NoTarget)
    {
        ConfirmAutomaticTarget();
    }
}

void UARDungeonTargetingComponent::SetHoveredTargetOrder(const int32 TargetOrder)
{
    HoveredTargetOrder = FMath::Clamp(TargetOrder, 1, FMath::Max(1, ConfiguredSlotCount));
}

TArray<int32> UARDungeonTargetingComponent::GetPreviewTargetOrders() const
{
    if (!ActiveSpell || CurrentMode != EARDungeonTargetMode::AreaOfEffect) return {};
    return UARDungeonCombatRulesLibrary::BuildAoETargetOrders(
        HoveredTargetOrder,
        ConfiguredSlotCount,
        ActiveSpell->MaxTargets,
        ActiveSpell->MinTargets,
        LivingSlots);
}

bool UARDungeonTargetingComponent::ConfirmHoveredAOE()
{
    if (!bTargetingActive || CurrentMode != EARDungeonTargetMode::AreaOfEffect) return false;
    const TArray<int32> TargetOrders = GetPreviewTargetOrders();
    if (TargetOrders.Num() < ActiveSpell->MinTargets) return false;
    OnSpellTargetConfirmed.Broadcast(CurrentMode, nullptr, TargetOrders, FGameplayTag());
    bTargetingActive = false;
    return true;
}

bool UARDungeonTargetingComponent::ConfirmBodyPartTarget(AActor* Enemy, const FGameplayTag BodyPartTag)
{
    if (!bTargetingActive || CurrentMode != EARDungeonTargetMode::EnemyBodyPart || !IsValid(Enemy) || !BodyPartTag.IsValid()) return false;
    OnSpellTargetConfirmed.Broadcast(CurrentMode, Enemy, {}, BodyPartTag);
    bTargetingActive = false;
    return true;
}

bool UARDungeonTargetingComponent::ConfirmAutomaticTarget()
{
    if (!bTargetingActive) return false;
    if (CurrentMode != EARDungeonTargetMode::Self && CurrentMode != EARDungeonTargetMode::NoTarget) return false;
    OnSpellTargetConfirmed.Broadcast(CurrentMode, CurrentMode == EARDungeonTargetMode::Self ? GetOwner() : nullptr, {}, FGameplayTag());
    bTargetingActive = false;
    return true;
}

void UARDungeonTargetingComponent::CancelTargeting()
{
    ActiveSpell = nullptr;
    LivingSlots.Reset();
    ConfiguredSlotCount = 0;
    bTargetingActive = false;
}
