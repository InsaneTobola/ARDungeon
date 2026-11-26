// Copyright Druid Mechanics

#include "AbilitySystem/MMC/MMC_AirResistance.h"
#include "AbilitySystem/AuraAttributeSet.h"

UMMC_AirResistance::UMMC_AirResistance()
{
    AddAttributeCapture(AirDef, UAuraAttributeSet::GetAirAttribute());
}

float UMMC_AirResistance::CalculateBaseMagnitude_Implementation(const FGameplayEffectSpec& Spec) const
{
    const float Air = GetCapturedValue(AirDef, Spec);
    return FMath::Clamp(3.f + (0.5f * Air), 0.f, 100.f);
}
