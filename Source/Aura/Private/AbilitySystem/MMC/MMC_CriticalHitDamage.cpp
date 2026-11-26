// Copyright Druid Mechanics

#include "AbilitySystem/MMC/MMC_CriticalHitDamage.h"

#include "AbilitySystem/AuraAttributeSet.h"

UMMC_CriticalHitDamage::UMMC_CriticalHitDamage()
{
    AddAttributeCapture(FireDef, UAuraAttributeSet::GetFireAttribute());
}

float UMMC_CriticalHitDamage::CalculateBaseMagnitude_Implementation(const FGameplayEffectSpec& Spec) const
{
    const float Pyromancy = GetCapturedValue(FireDef, Spec);

    // This attribute is a damage multiplier because ExecCalc_Damage multiplies Damage by it.
    // 1.0 means normal damage; each Pyromancy point adds 2% critical damage.
    return 1.f + (0.02f * Pyromancy);
}
