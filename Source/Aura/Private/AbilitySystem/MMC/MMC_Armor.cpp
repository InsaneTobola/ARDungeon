// Copyright Druid Mechanics

#include "AbilitySystem/MMC/MMC_Armor.h"
#include "AbilitySystem/AuraAttributeSet.h"

UMMC_Armor::UMMC_Armor()
{
    AddAttributeCapture(EarthDef, UAuraAttributeSet::GetEarthAttribute());
}

float UMMC_Armor::CalculateBaseMagnitude_Implementation(const FGameplayEffectSpec& Spec) const
{
    const float Geomancy = GetCapturedValue(EarthDef, Spec);
    return 2.5f * Geomancy;
}
