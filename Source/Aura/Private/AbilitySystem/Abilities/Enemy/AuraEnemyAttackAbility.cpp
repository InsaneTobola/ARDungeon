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
    Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);

    ActiveHitSequence.Reset();

    BoundDefenseComponent = nullptr;
    bWaitingForDefenseResolution = false;
    bMontageFinished = false;
    bAttackWasCancelled = false;
    bWaitingForParryCounter = false;

    AActor* AvatarActor = ActorInfo
        ? ActorInfo->AvatarActor.Get()
        : nullptr;

    UARDungeonEnemyAIComponent* EnemyAI = AvatarActor
        ? AvatarActor->FindComponentByClass<UARDungeonEnemyAIComponent>()
        : nullptr;

    if (EnemyAI)
    {
        const FARDungeonActionSelection Selection =
            EnemyAI->GetCurrentActionSelection();

        if (Selection.bIsValid &&
            Selection.AbilityClass.Get() == GetClass())
        {
            ActiveHitSequence = Selection.HitSequence;

            UE_LOG(
                LogTemp,
                Log,
                TEXT("[Enemy Attack] Action: %s | Loaded HitSequence: %d hit(s)"),
                *Selection.ActionId.ToString(),
                ActiveHitSequence.Num()
            );
        }
    }

    // Verify the montage before starting the defense timing.
    if (!AttackMontage)
    {
        EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
        return;
    }

    UAbilityTask_PlayMontageAndWait* MontageTask =
        UAbilityTask_PlayMontageAndWait::CreatePlayMontageAndWaitProxy(
            this,
            NAME_None,
            AttackMontage,
            1.0f
        );

    if (!MontageTask)
    {
        EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
        return;
    }

    // Start the player's defense timing.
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
            FARDungeonAttackHitDefinition RuntimeHit =
    ActiveHitSequence[0];

            if (RuntimeHit.bRandomizeDirection)
            {
                const int32 RandomDirection = FMath::RandRange(0, 2);

                RuntimeHit.Direction =
                    static_cast<EARDungeonAttackDirection>(RandomDirection);
            }

            UE_LOG(
                LogTemp,
                Warning,
                TEXT("[Enemy Attack] Runtime direction: %d"),
                static_cast<int32>(RuntimeHit.Direction)
            );

            BoundDefenseComponent = DefenseComponent;
            bWaitingForDefenseResolution = true;

            DefenseComponent->OnDefenseReactionResolved.AddDynamic(
                this,
                &UAuraEnemyAttackAbility::HandleDefenseReactionResolved
            );
            
            DefenseComponent->OnParryCounterCompleted.AddDynamic(
                this,
                &UAuraEnemyAttackAbility::HandleParryCounterCompleted
            );

            DefenseComponent->OnParrySequenceCancelled.AddDynamic(
                this,
                &UAuraEnemyAttackAbility::HandleParrySequenceCancelled
            );
            
            DefenseComponent->BeginCompositeAttack();
            DefenseComponent->StartTimingForHit(RuntimeHit);

            UE_LOG(
                LogTemp,
                Log,
                TEXT("[Enemy Attack] Waiting for player defense resolution.")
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

    MontageTask->OnCompleted.AddDynamic(
        this,
        &UAuraEnemyAttackAbility::OnMontageCompleted
    );

    MontageTask->OnInterrupted.AddDynamic(
        this,
        &UAuraEnemyAttackAbility::OnMontageInterrupted
    );

    MontageTask->OnCancelled.AddDynamic(
        this,
        &UAuraEnemyAttackAbility::OnMontageInterrupted
    );

    MontageTask->ReadyForActivation();
}


void UAuraEnemyAttackAbility::OnMontageCompleted()
{
    bMontageFinished = true;

    UE_LOG(
        LogTemp,
        Log,
        TEXT("[Enemy Attack] Montage finished.")
    );

    TryEndAttack();
}


void UAuraEnemyAttackAbility::OnMontageInterrupted()
{
    bMontageFinished = true;
    bAttackWasCancelled = true;

    UE_LOG(
        LogTemp,
        Warning,
        TEXT("[Enemy Attack] Montage interrupted.")
    );

    TryEndAttack();
}

void UAuraEnemyAttackAbility::HandleDefenseReactionResolved(
    EARDungeonReactionResult Result,
    float DamageToApply)
{
    if (!bWaitingForDefenseResolution)
    {
        return;
    }

    UE_LOG(
        LogTemp,
        Warning,
        TEXT("[Enemy Attack] Defense resolved. Result: %d | Damage: %.2f"),
        static_cast<int32>(Result),
        DamageToApply
    );

    // A successful Parry is not the end of the defense sequence.
    // Keep the enemy ability alive until the elemental counter is completed.
    if (Result == EARDungeonReactionResult::Parried)
    {
        bWaitingForParryCounter = true;

        UE_LOG(
            LogTemp,
            Warning,
            TEXT("[Enemy Attack] Successful Parry. Waiting for elemental counter.")
        );

        return;
    }

    // Dodge or failed defense can resolve normally.
    bWaitingForDefenseResolution = false;

    TryEndAttack();
}

void UAuraEnemyAttackAbility::TryEndAttack()
{
    if (!IsActive())
    {
        return;
    }

    // Both conditions must be satisfied.
    if (!bMontageFinished || bWaitingForDefenseResolution)
    {
        return;
    }

    UE_LOG(
        LogTemp,
        Warning,
        TEXT("[Enemy Attack] Montage and defense completed. Ending ability.")
    );

    EndAbility(
        CurrentSpecHandle,
        CurrentActorInfo,
        CurrentActivationInfo,
        true,
        bAttackWasCancelled
    );
}

void UAuraEnemyAttackAbility::EndAbility(
    const FGameplayAbilitySpecHandle Handle,
    const FGameplayAbilityActorInfo* ActorInfo,
    const FGameplayAbilityActivationInfo ActivationInfo,
    bool bReplicateEndAbility,
    bool bWasCancelled)
{
    if (BoundDefenseComponent)
    {
        BoundDefenseComponent->OnDefenseReactionResolved.RemoveDynamic(
            this,
            &UAuraEnemyAttackAbility::HandleDefenseReactionResolved
        );

        BoundDefenseComponent->OnParryCounterCompleted.RemoveDynamic(
            this,
            &UAuraEnemyAttackAbility::HandleParryCounterCompleted
        );
        
        BoundDefenseComponent->OnParrySequenceCancelled.RemoveDynamic(
            this,
            &UAuraEnemyAttackAbility::HandleParrySequenceCancelled
        );
        
        BoundDefenseComponent = nullptr;
    }

    bWaitingForDefenseResolution = false;
    bMontageFinished = false;
    bAttackWasCancelled = false;
    bWaitingForParryCounter = false;
    
    Super::EndAbility(
        Handle,
        ActorInfo,
        ActivationInfo,
        bReplicateEndAbility,
        bWasCancelled
    );
}

void UAuraEnemyAttackAbility::HandleParryCounterCompleted()
{
    if (!bWaitingForParryCounter)
    {
        return;
    }

    UE_LOG(
        LogTemp,
        Warning,
        TEXT("[Enemy Attack] Parry counter completed. Defense sequence finished.")
    );

    bWaitingForParryCounter = false;
    bWaitingForDefenseResolution = false;

    TryEndAttack();
}

void UAuraEnemyAttackAbility::HandleParrySequenceCancelled()
{
    if (!bWaitingForParryCounter)
    {
        return;
    }

    UE_LOG(
        LogTemp,
        Warning,
        TEXT("[Enemy Attack] Parry sequence cancelled. Releasing enemy action.")
    );

    bWaitingForParryCounter = false;
    bWaitingForDefenseResolution = false;

    TryEndAttack();
}