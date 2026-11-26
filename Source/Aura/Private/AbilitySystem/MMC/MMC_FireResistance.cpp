// Copyright Druid Mechanics

#include "AbilitySystem/MMC/MMC_FireResistance.h"
#include "AbilitySystem/AuraAttributeSet.h"

UMMC_FireResistance::UMMC_FireResistance()
{
    AddAttributeCapture(FireDef, UAuraAttributeSet::GetFireAttribute());
}

float UMMC_FireResistance::CalculateBaseMagnitude_Implementation(const FGameplayEffectSpec& Spec) const
{
    const float Fire = GetCapturedValue(FireDef, Spec);
    return FMath::Clamp(3.f + (0.5f * Fire), 0.f, 100.f);
}
