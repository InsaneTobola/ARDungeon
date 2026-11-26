// Copyright Druid Mechanics

#pragma once

#include "CoreMinimal.h"
#include "AbilitySystem/MMC/MMC_BaseClass.h"
#include "MMC_EarthResistance.generated.h"

UCLASS()
class AURA_API UMMC_EarthResistance : public UMMC_Base
{
    GENERATED_BODY()

public:
    UMMC_EarthResistance();
    virtual float CalculateBaseMagnitude_Implementation(const FGameplayEffectSpec& Spec) const override;

private:
    FGameplayEffectAttributeCaptureDefinition EarthDef;
};
