// Copyright Druid Mechanics

#include "AbilitySystem/Abilities/Enemy/AuraEnemyAttackAbility.h"
#include "ARDungeonEnemyAIComponent.h"
#include "GameFramework/Actor.h"
#include "ARDungeonActiveDefenseComponent.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/Character.h"
#include "Abilities/Tasks/AbilityTask_PlayMontageAndWait.h"
#include "Animation/AnimMontage.h"

void UAuraEnemyAttackAbility::ActivateAbility(
	const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo,
	const FGameplayEventData* TriggerEventData)
{
	Super::ActivateAbility(Handle,ActorInfo,ActivationInfo,TriggerEventData);

	ActiveHitSequence.Reset();

	AActor* AvatarActor = ActorInfo ? ActorInfo->AvatarActor.Get() : nullptr;

	UARDungeonEnemyAIComponent* EnemyAI = AvatarActor
		? AvatarActor->FindComponentByClass<UARDungeonEnemyAIComponent>()
		: nullptr;

	if (EnemyAI)
	{
		const FARDungeonActionSelection Selection = EnemyAI->GetCurrentActionSelection();

		if (Selection.bIsValid && Selection.AbilityClass.Get() == GetClass())
		{
			ActiveHitSequence = Selection.HitSequence;

			UE_LOG(LogTemp, Log,
				TEXT("[Enemy Attack] Action: %s | Loaded HitSequence: %d hit(s)"),
				*Selection.ActionId.ToString(),
				ActiveHitSequence.Num());
		}
		else
		{
			UE_LOG(LogTemp, Warning,
				TEXT("[Enemy Attack] No valid action selection for ability: %s"),
				*GetName());
		}
	}
	else
	{
		UE_LOG(LogTemp, Warning,
			TEXT("[Enemy Attack] Enemy AI component not found."));
	}
	
	if (ActiveHitSequence.Num() > 0)
	{
		ACharacter* PlayerCharacter =
			UGameplayStatics::GetPlayerCharacter(AvatarActor, 0);

		UARDungeonActiveDefenseComponent* DefenseComponent =
			PlayerCharacter
			? PlayerCharacter->FindComponentByClass<UARDungeonActiveDefenseComponent>()
			: nullptr;

		if (DefenseComponent)
		{
			const FARDungeonAttackHitDefinition& FirstHit = ActiveHitSequence[0];

			DefenseComponent->BeginCompositeAttack();
			DefenseComponent->StartTimingForHit(FirstHit);

			UE_LOG(
				LogTemp,
				Log,
				TEXT("[Enemy Attack] Timing started | Damage: %.2f | Duration: %.2f | Slider Speed: %.2f"),
				FirstHit.Damage,
				FirstHit.TimingBarBaseDuration,
				FirstHit.SliderSpeed
			);
		}
		else
		{
			UE_LOG(
				LogTemp,
				Warning,
				TEXT("[Enemy Attack] Player DefenseComponent not found.")
			);
		}
	}
	
	if (!AttackMontage)
	{
		EndAbility(Handle,ActorInfo,ActivationInfo,true,true);
		return;
	}

	UAbilityTask_PlayMontageAndWait* MontageTask =UAbilityTask_PlayMontageAndWait::CreatePlayMontageAndWaitProxy(this,NAME_None,AttackMontage,1.0f);

	if (!MontageTask)
	{
		EndAbility(Handle,ActorInfo,ActivationInfo,true,true);
		return;
	}

	MontageTask->OnCompleted.AddDynamic(this,&UAuraEnemyAttackAbility::OnMontageCompleted);
	MontageTask->OnInterrupted.AddDynamic(this,&UAuraEnemyAttackAbility::OnMontageInterrupted);
	MontageTask->OnCancelled.AddDynamic(this,&UAuraEnemyAttackAbility::OnMontageInterrupted);
	MontageTask->ReadyForActivation();
}


void UAuraEnemyAttackAbility::OnMontageCompleted()
{
	EndAbility(CurrentSpecHandle,CurrentActorInfo,CurrentActivationInfo,true,false);
}

void UAuraEnemyAttackAbility::OnMontageInterrupted()
{
	EndAbility(CurrentSpecHandle,CurrentActorInfo,CurrentActivationInfo,true,true);
}