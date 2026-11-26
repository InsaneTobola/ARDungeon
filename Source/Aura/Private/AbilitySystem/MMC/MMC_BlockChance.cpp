// Copyright Druid Mechanics

#include "AbilitySystem/MMC/MMC_BlockChance.h"
#include "AbilitySystem/AuraAttributeSet.h"

UMMC_BlockChance::UMMC_BlockChance()
{
    AddAttributeCapture(AirDef, UAuraAttributeSet::GetAirAttribute());
}

float UMMC_BlockChance::CalculateBaseMagnitude_Implementation(const FGameplayEffectSpec& Spec) const
{
    const float Aeromancy = GetCapturedValue(AirDef, Spec);
    return FMath::Clamp(15.f + (0.5f * Aeromancy), 0.f, 100.f);
}
