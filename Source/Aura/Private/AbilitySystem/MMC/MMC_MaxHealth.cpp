// Copyright Druid Mechanics

#include "AbilitySystem/MMC/MMC_MaxHealth.h"

#include "AbilitySystem/AuraAttributeSet.h"
#include "Interaction/CombatInterface.h"

UMMC_MaxHealth::UMMC_MaxHealth()
{
    AddAttributeCapture(VitalityDef, UAuraAttributeSet::GetVitalityAttribute());
    AddAttributeCapture(EarthDef, UAuraAttributeSet::GetEarthAttribute());
}

float UMMC_MaxHealth::CalculateBaseMagnitude_Implementation(const FGameplayEffectSpec& Spec) const
{
    const float Vitality = GetCapturedValue(VitalityDef, Spec);
    const float Geomancy = GetCapturedValue(EarthDef, Spec);

    int32 CharacterLevel = 0;
    if (ICombatInterface* CombatInterface = Cast<ICombatInterface>(Spec.GetContext().GetSourceObject()))
    {
        CharacterLevel = FMath::Max(CombatInterface->GetPlayerLevel(), 0);
    }

    return 430.f + (20.f * static_cast<float>(CharacterLevel)) + (5.f * Vitality) + (5.f * Geomancy);
}
