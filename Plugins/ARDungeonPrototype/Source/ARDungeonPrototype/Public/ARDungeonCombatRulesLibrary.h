#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "ARDungeonPrototypeTypes.h"
#include "ARDungeonCombatRulesLibrary.generated.h"

UCLASS()
class ARDUNGEONPROTOTYPE_API UARDungeonCombatRulesLibrary : public UBlueprintFunctionLibrary
{
    GENERATED_BODY()
public:
    UFUNCTION(BlueprintPure, Category="ARDungeon|Defense")
    static EARDungeonDodgeDirection GetRequiredDodgeDirection(EARDungeonAttackDirection AttackDirection);

    UFUNCTION(BlueprintPure, Category="ARDungeon|Defense")
    static EARDungeonReactionResult ResolveDodge(const FARDungeonAttackHitDefinition& Hit, EARDungeonDodgeDirection InputDirection, float NormalizedProgress);

    UFUNCTION(BlueprintPure, Category="ARDungeon|Defense")
    static EARDungeonReactionResult ResolveParry(const FARDungeonAttackHitDefinition& Hit, float NormalizedProgress);

    UFUNCTION(BlueprintPure, Category="ARDungeon|Targeting")
    static TArray<int32> BuildAoETargetOrders(int32 HoveredTargetOrder, int32 ConfiguredSlotCount, int32 MaxTargets, int32 MinTargets, const TArray<int32>& LivingTargetOrders);

    UFUNCTION(BlueprintPure, Category="ARDungeon|Damage")
    static float CalculateElementalDamage(float BaseDamage, float ElementalResistancePercent, bool bApplyWeakPoint, float WeakPointBonusPercent);

    UFUNCTION(BlueprintPure, Category="ARDungeon|Damage")
    static float CalculateElementalDamageForActor(AActor* Target, EARDungeonElement Element, float BaseDamage, bool bApplyWeakPoint, float WeakPointBonusPercent);

    UFUNCTION(BlueprintPure, Category="ARDungeon|Defense")
    static bool RollPassiveMiss(float BlockChancePercent);

    UFUNCTION(BlueprintPure, Category="ARDungeon|Defense")
    static bool RollPassiveMissForActor(AActor* Target);

    UFUNCTION(BlueprintPure, Category="ARDungeon|Timing")
    static bool AreTimingWindowsValid(const FARDungeonAttackHitDefinition& Hit);

    UFUNCTION(BlueprintPure, Category="ARDungeon|Mana")
    static bool CanAffordSpell(AActor* Caster, const UARDungeonSpellDefinition* Spell);

    UFUNCTION(BlueprintCallable, Category="ARDungeon|Mana")
    static bool CommitSpellManaCost(AActor* Caster, const UARDungeonSpellDefinition* Spell, bool bFreeCounter = false);
};
