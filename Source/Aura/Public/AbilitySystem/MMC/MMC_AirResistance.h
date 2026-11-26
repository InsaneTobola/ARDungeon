// Copyright Druid Mechanics

#pragma once

#include "CoreMinimal.h"
#include "AbilitySystem/MMC/MMC_BaseClass.h"
#include "MMC_AirResistance.generated.h"

UCLASS()
class AURA_API UMMC_AirResistance : public UMMC_Base
{
    GENERATED_BODY()

public:
    UMMC_AirResistance();
    virtual float CalculateBaseMagnitude_Implementation(const FGameplayEffectSpec& Spec) const override;

private:
    FGameplayEffectAttributeCaptureDefinition AirDef;
};
