// Copyright Druid Mechanics

#include "AbilitySystem/MMC/MMC_MaxMana.h"

#include "AbilitySystem/AuraAttributeSet.h"
#include "Interaction/CombatInterface.h"

UMMC_MaxMana::UMMC_MaxMana()
{
    AddAttributeCapture(MindDef, UAuraAttributeSet::GetMindAttribute());
    AddAttributeCapture(WaterDef, UAuraAttributeSet::GetWaterAttribute());
}

float UMMC_MaxMana::CalculateBaseMagnitude_Implementation(const FGameplayEffectSpec& Spec) const
{
    const float Mind = GetCapturedValue(MindDef, Spec);
    const float Hydromancy = GetCapturedValue(WaterDef, Spec);

    int32 CharacterLevel = 0;
    if (ICombatInterface* CombatInterface = Cast<ICombatInterface>(Spec.GetContext().GetSourceObject()))
    {
        CharacterLevel = FMath::Max(CombatInterface->GetPlayerLevel(), 0);
    }

    return 120.f + (40.f * static_cast<float>(CharacterLevel)) + (4.f * Mind) + (4.f * Hydromancy);
}
