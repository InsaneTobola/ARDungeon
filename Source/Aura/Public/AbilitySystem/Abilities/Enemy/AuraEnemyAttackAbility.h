// Copyright Druid Mechanics

#pragma once

#include "CoreMinimal.h"
#include "ARDungeonPrototypeTypes.h"
#include "AbilitySystem/Abilities/AuraDamageGameplayAbility.h"
#include "AuraEnemyAttackAbility.generated.h"

class UARDungeonActiveDefenseComponent;
class UAnimMontage;
class UAbilityTask_PlayMontageAndWait;

UCLASS()
class AURA_API UAuraEnemyAttackAbility : public UAuraDamageGameplayAbility
{
	GENERATED_BODY()

public:

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Attack")
	TObjectPtr<UAnimMontage> AttackMontage;

	UPROPERTY(BlueprintReadOnly, Category = "Attack|Runtime")
	TArray<FARDungeonAttackHitDefinition> ActiveHitSequence;
	
protected:

	virtual void ActivateAbility(
		const FGameplayAbilitySpecHandle Handle,
		const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo,
		const FGameplayEventData* TriggerEventData
	) override;

	UFUNCTION()
	void OnMontageCompleted();

	UFUNCTION()
	void OnMontageInterrupted();
	
	UFUNCTION()
	void HandleParryCounterCompleted();
	
	bool bWaitingForParryCounter = false;
	virtual void EndAbility(
	const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo,
	bool bReplicateEndAbility,
	bool bWasCancelled
	) override;

	UFUNCTION()
	void HandleDefenseReactionResolved(
		EARDungeonReactionResult Result,
		float DamageToApply
	);
	
	UFUNCTION()
	void HandleParrySequenceCancelled();

	void TryEndAttack();

	UPROPERTY(Transient)
	TObjectPtr<UARDungeonActiveDefenseComponent> BoundDefenseComponent = nullptr;

	bool bWaitingForDefenseResolution = false;
	bool bMontageFinished = false;
	bool bAttackWasCancelled = false;
};