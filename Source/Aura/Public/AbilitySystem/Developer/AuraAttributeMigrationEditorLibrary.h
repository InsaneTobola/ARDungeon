// Copyright Druid Mechanics

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "AuraAttributeMigrationEditorLibrary.generated.h"

/**
 * Small, one-off editor helper for applying the Phase 2A native MMC classes
 * to the two existing secondary-attribute Gameplay Effects.
 *
 * The implementation is intentionally in C++ because UE 5.7's Python wrapper
 * does not allow safe editing of the nested EditDefaultsOnly fields inside
 * FCustomCalculationBasedFloat when they are retrieved as detached structs.
 */
UCLASS()
class AURA_API UAuraAttributeMigrationEditorLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/**
	 * Applies the approved Phase 2A MMC mapping to both player and enemy
	 * secondary-attribute Gameplay Effects. Validates every asset, attribute,
	 * and native class before changing either asset.
	 *
	 * Returns true only when both Gameplay Effect class default objects have
	 * been updated in memory. The caller must save the Blueprint assets.
	 */
	UFUNCTION(BlueprintCallable, Category = "Aura|Developer|Attribute Migration")
	static bool ApplyMigration();
};
