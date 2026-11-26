// Copyright Druid Mechanics

#include "AbilitySystem/MMC/MMC_WaterResistance.h"
#include "AbilitySystem/AuraAttributeSet.h"

UMMC_WaterResistance::UMMC_WaterResistance()
{
    AddAttributeCapture(WaterDef, UAuraAttributeSet::GetWaterAttribute());
}

float UMMC_WaterResistance::CalculateBaseMagnitude_Implementation(const FGameplayEffectSpec& Spec) const
{
    const float Water = GetCapturedValue(WaterDef, Spec);
    return FMath::Clamp(3.f + (0.5f * Water), 0.f, 100.f);
}
