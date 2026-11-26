// Copyright Druid Mechanics

#include "AbilitySystem/MMC/MMC_ArmorPenetration.h"

#include "AbilitySystem/AuraAttributeSet.h"

UMMC_ArmorPenetration::UMMC_ArmorPenetration()
{
    AddAttributeCapture(EarthDef, UAuraAttributeSet::GetEarthAttribute());
}

float UMMC_ArmorPenetration::CalculateBaseMagnitude_Implementation(const FGameplayEffectSpec& Spec) const
{
    const float Geomancy = GetCapturedValue(EarthDef, Spec);
    return 15.f + (0.5f * Geomancy);
}
