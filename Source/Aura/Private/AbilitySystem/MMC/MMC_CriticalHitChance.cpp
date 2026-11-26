// Copyright Druid Mechanics

#include "AbilitySystem/MMC/MMC_CriticalHitChance.h"

#include "AbilitySystem/AuraAttributeSet.h"

UMMC_CriticalHitChance::UMMC_CriticalHitChance()
{
    AddAttributeCapture(WaterDef, UAuraAttributeSet::GetWaterAttribute());
}

float UMMC_CriticalHitChance::CalculateBaseMagnitude_Implementation(const FGameplayEffectSpec& Spec) const
{
    const float Hydromancy = GetCapturedValue(WaterDef, Spec);

    // ExecCalc_Damage treats CriticalHitChance as a percentage in the 0-100 range.
    return FMath::Clamp(0.5f * Hydromancy, 0.f, 100.f);
}
