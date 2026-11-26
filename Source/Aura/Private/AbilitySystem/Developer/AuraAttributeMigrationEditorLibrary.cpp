// Copyright Druid Mechanics

#include "AbilitySystem/Developer/AuraAttributeMigrationEditorLibrary.h"

#include "Engine/Blueprint.h"
#include "GameplayEffect.h"
#include "GameplayModMagnitudeCalculation.h"
#include "UObject/Package.h"

namespace
{
	struct FPhase2AMMCMapping
	{
		const TCHAR* AttributeName;
		const TCHAR* CalculationClassName;
	};

	static const FPhase2AMMCMapping Phase2AMappings[] =
	{
		{ TEXT("MaxHealth"),          TEXT("MMC_MaxHealth") },
		{ TEXT("MaxMana"),            TEXT("MMC_MaxMana") },
		{ TEXT("Armor"),              TEXT("MMC_Armor") },
		{ TEXT("ArmorPenetration"),   TEXT("MMC_ArmorPenetration") },
		{ TEXT("CriticalHitChance"),  TEXT("MMC_CriticalHitChance") },
		{ TEXT("CriticalHitDamage"),  TEXT("MMC_CriticalHitDamage") },
		{ TEXT("Speed"),              TEXT("MMC_Speed") },
		{ TEXT("BlockChance"),        TEXT("MMC_BlockChance") },
		{ TEXT("FireResistance"),    TEXT("MMC_FireResistance") },
		{ TEXT("WaterResistance"),   TEXT("MMC_WaterResistance") },
		{ TEXT("EarthResistance"),   TEXT("MMC_EarthResistance") },
		{ TEXT("AirResistance"),     TEXT("MMC_AirResistance") },
	};

	static const TCHAR* GameplayEffectObjectPaths[] =
	{
		TEXT("/Game/Blueprints/AbilitySystem/GameplayEffects/DefaultAttributes/Aura/GE_AuraSecondaryAttributes.GE_AuraSecondaryAttributes"),
		TEXT("/Game/Blueprints/AbilitySystem/GameplayEffects/DefaultAttributes/GE_EnemySecondaryAttributes.GE_EnemySecondaryAttributes"),
	};

	struct FGameplayEffectMigrationPlan
	{
		UBlueprint* Blueprint = nullptr;
		UGameplayEffect* GameplayEffectCDO = nullptr;
		TArray<FGameplayModifierInfo> UpdatedModifiers;
	};

	static UClass* LoadAndValidateCalculationClass(const TCHAR* ClassName)
	{
		const FString ClassPath = FString::Printf(TEXT("/Script/Aura.%s"), ClassName);
		UClass* CalculationClass = StaticLoadClass(
			UGameplayModMagnitudeCalculation::StaticClass(),
			nullptr,
			*ClassPath
		);

		if (!CalculationClass || !CalculationClass->IsChildOf(UGameplayModMagnitudeCalculation::StaticClass()))
		{
			UE_LOG(LogTemp, Error, TEXT("[ARDungeon Phase2A] Could not load valid MMC class: %s"), *ClassPath);
			return nullptr;
		}

		return CalculationClass;
	}

	static bool BuildPlanForAsset(const TCHAR* ObjectPath, FGameplayEffectMigrationPlan& OutPlan)
	{
		UBlueprint* Blueprint = LoadObject<UBlueprint>(nullptr, ObjectPath);
		if (!Blueprint)
		{
			UE_LOG(LogTemp, Error, TEXT("[ARDungeon Phase2A] Could not load Gameplay Effect Blueprint: %s"), ObjectPath);
			return false;
		}

		if (!Blueprint->GeneratedClass)
		{
			UE_LOG(LogTemp, Error, TEXT("[ARDungeon Phase2A] Blueprint has no GeneratedClass: %s"), ObjectPath);
			return false;
		}

		UGameplayEffect* GameplayEffectCDO = Cast<UGameplayEffect>(Blueprint->GeneratedClass->GetDefaultObject());
		if (!GameplayEffectCDO)
		{
			UE_LOG(LogTemp, Error, TEXT("[ARDungeon Phase2A] Generated CDO is not a GameplayEffect: %s"), ObjectPath);
			return false;
		}

		TArray<FGameplayModifierInfo> UpdatedModifiers = GameplayEffectCDO->Modifiers;

		// Every requested target must exist exactly once. This is checked on
		// both assets before either Gameplay Effect is modified.
		for (const FPhase2AMMCMapping& Mapping : Phase2AMappings)
		{
			int32 MatchCount = 0;
			int32 MatchIndex = INDEX_NONE;

			for (int32 ModifierIndex = 0; ModifierIndex < UpdatedModifiers.Num(); ++ModifierIndex)
			{
				const FString AttributeName = UpdatedModifiers[ModifierIndex].Attribute.GetName();
				if (AttributeName.Equals(Mapping.AttributeName, ESearchCase::CaseSensitive))
				{
					++MatchCount;
					MatchIndex = ModifierIndex;
				}
			}

			if (MatchCount != 1 || MatchIndex == INDEX_NONE)
			{
				UE_LOG(
					LogTemp,
					Error,
					TEXT("[ARDungeon Phase2A] Expected exactly one %s modifier in %s; found %d."),
					Mapping.AttributeName,
					ObjectPath,
					MatchCount
				);
				return false;
			}

			UClass* CalculationClass = LoadAndValidateCalculationClass(Mapping.CalculationClassName);
			if (!CalculationClass)
			{
				return false;
			}

			FCustomCalculationBasedFloat CustomMagnitude;
			CustomMagnitude.CalculationClassMagnitude = CalculationClass;
			CustomMagnitude.Coefficient = FScalableFloat(1.0f);
			CustomMagnitude.PreMultiplyAdditiveValue = FScalableFloat(0.0f);
			CustomMagnitude.PostMultiplyAdditiveValue = FScalableFloat(0.0f);

			// Use the public C++ constructor to build the complete magnitude.
			// This bypasses UE Python's EditDefaultsOnly restriction on detached
			// nested struct wrappers without changing any other modifier fields.
			UpdatedModifiers[MatchIndex].ModifierMagnitude = FGameplayEffectModifierMagnitude(CustomMagnitude);
		}

		OutPlan.Blueprint = Blueprint;
		OutPlan.GameplayEffectCDO = GameplayEffectCDO;
		OutPlan.UpdatedModifiers = MoveTemp(UpdatedModifiers);
		return true;
	}
}

bool UAuraAttributeMigrationEditorLibrary::ApplyMigration()
{
#if WITH_EDITOR
	TArray<FGameplayEffectMigrationPlan> Plans;
	Plans.SetNum(UE_ARRAY_COUNT(GameplayEffectObjectPaths));

	// Build and validate every plan first. No source asset is changed here.
	for (int32 Index = 0; Index < UE_ARRAY_COUNT(GameplayEffectObjectPaths); ++Index)
	{
		if (!BuildPlanForAsset(GameplayEffectObjectPaths[Index], Plans[Index]))
		{
			UE_LOG(LogTemp, Error, TEXT("[ARDungeon Phase2A] Preflight failed; neither source Gameplay Effect was modified."));
			return false;
		}
	}

	// All 24 modifier entries and all 12 native MMC classes are now valid.
	// Apply the two prepared arrays in memory; Python will save the assets.
	for (FGameplayEffectMigrationPlan& Plan : Plans)
	{
		Plan.Blueprint->Modify();
		Plan.GameplayEffectCDO->Modify();
		Plan.GameplayEffectCDO->Modifiers = MoveTemp(Plan.UpdatedModifiers);
		Plan.GameplayEffectCDO->MarkPackageDirty();
		Plan.Blueprint->MarkPackageDirty();

		UE_LOG(
			LogTemp,
			Display,
			TEXT("[ARDungeon Phase2A] Prepared 12 MMC modifiers: %s"),
			*Plan.Blueprint->GetPathName()
		);
	}

	UE_LOG(LogTemp, Warning, TEXT("[ARDungeon Phase2A] C++ MMC configuration applied in memory to both Gameplay Effects. Save both assets from Python."));
	return true;
#else
	UE_LOG(LogTemp, Error, TEXT("[ARDungeon Phase2A] This editor migration helper can only run with WITH_EDITOR."));
	return false;
#endif
}
