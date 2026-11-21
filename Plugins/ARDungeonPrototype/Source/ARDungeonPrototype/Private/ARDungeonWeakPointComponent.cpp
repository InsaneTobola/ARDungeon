#include "ARDungeonWeakPointComponent.h"

UARDungeonWeakPointComponent::UARDungeonWeakPointComponent()
{
    PrimaryComponentTick.bCanEverTick = false;
}

void UARDungeonWeakPointComponent::ConfigureFromDefinition(const UARDungeonEnemyDefinition* Definition)
{
    bEnabled = Definition && Definition->bEnableWeakPointSystem;
    WeakPoints = Definition ? Definition->WeakPoints : TArray<FARDungeonWeakPointEntry>();
}

float UARDungeonWeakPointComponent::GetBonusPercent(const FGameplayTag BodyPartTag, const EARDungeonElement Element) const
{
    if (!bEnabled || !BodyPartTag.IsValid()) return 0.0f;
    for (const FARDungeonWeakPointEntry& Entry : WeakPoints)
    {
        if (Entry.BodyPartTag == BodyPartTag && Entry.Element == Element)
        {
            return FMath::Max(0.0f, Entry.BonusPercent);
        }
    }
    return 0.0f;
}
