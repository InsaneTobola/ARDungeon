// Copyright Druid Mechanics

#include "AbilitySystem/MMC/MMC_EarthResistance.h"
#include "AbilitySystem/AuraAttributeSet.h"

UMMC_EarthResistance::UMMC_EarthResistance()
{
    AddAttributeCapture(EarthDef, UAuraAttributeSet::GetEarthAttribute());
}

float UMMC_EarthResistance::CalculateBaseMagnitude_Implementation(const FGameplayEffectSpec& Spec) const
{
    const float Earth = GetCapturedValue(EarthDef, Spec);
    return FMath::Clamp(3.f + (0.5f * Earth), 0.f, 100.f);
}
