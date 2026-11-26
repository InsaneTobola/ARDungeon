// Copyright Druid Mechanics

#pragma once

#include "CoreMinimal.h"
#include "AbilitySystem/MMC/MMC_BaseClass.h"
#include "MMC_WaterResistance.generated.h"

UCLASS()
class AURA_API UMMC_WaterResistance : public UMMC_Base
{
    GENERATED_BODY()

public:
    UMMC_WaterResistance();
    virtual float CalculateBaseMagnitude_Implementation(const FGameplayEffectSpec& Spec) const override;

private:
    FGameplayEffectAttributeCaptureDefinition WaterDef;
};
