#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "ARDungeonPrototypeTypes.h"
#include "ARDungeonActiveDefenseComponent.generated.h"

class AActor;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_FourParams(FARDungeonParryCounterReadyEvent, AActor*, Target, EARDungeonElement, Element, FGameplayTag, BodyPartTag, float, BaseDamage);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FARDungeonTimingProgressEvent, float, NormalizedProgress);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FARDungeonDefenseResultEvent, EARDungeonReactionResult, Result, float, DamageToApply);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FARDungeonTimingStartedEvent,FARDungeonAttackHitDefinition,Hit);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FARDungeonParryCounterCompletedEvent);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FARDungeonParrySequenceCancelledEvent);

USTRUCT(BlueprintType)
struct FARDungeonPendingCounter
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadWrite)
    TObjectPtr<AActor> Target = nullptr;

    UPROPERTY(BlueprintReadWrite)
    EARDungeonElement Element = EARDungeonElement::Fire;

    UPROPERTY(BlueprintReadWrite)
    FGameplayTag BodyPartTag;

    UPROPERTY(BlueprintReadWrite)
    float BaseDamage = 0.0f;
};

UCLASS(ClassGroup=(ARDungeon), meta=(BlueprintSpawnableComponent))
class ARDUNGEONPROTOTYPE_API UARDungeonActiveDefenseComponent : public UActorComponent
{
    GENERATED_BODY()
public:
    UARDungeonActiveDefenseComponent();
    virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

    UPROPERTY(BlueprintAssignable, Category="Parry")
    FARDungeonParryCounterReadyEvent OnParryCounterReady;

    UPROPERTY(BlueprintAssignable, Category = "Parry")
    FARDungeonParryCounterCompletedEvent OnParryCounterCompleted;
    
    UPROPERTY(BlueprintAssignable, Category="Timing")
    FARDungeonTimingStartedEvent OnTimingStarted;
    
    UPROPERTY(BlueprintAssignable, Category="Timing")
    FARDungeonTimingProgressEvent OnTimingProgress;

    UPROPERTY(BlueprintAssignable, Category="Timing")
    FARDungeonDefenseResultEvent OnDefenseReactionResolved;

    UPROPERTY(BlueprintAssignable, Category = "Parry")
    FARDungeonParrySequenceCancelledEvent OnParrySequenceCancelled;

    UFUNCTION(BlueprintCallable, Category = "ARDungeon|Defense")
    void CancelParrySequence();
    
    UFUNCTION(BlueprintCallable, Category="ARDungeon|Defense")
    void BeginCompositeAttack();

    UFUNCTION(BlueprintCallable, Category="ARDungeon|Defense")
    void StartTimingForHit(const FARDungeonAttackHitDefinition& Hit);

    UFUNCTION(BlueprintCallable, Category="ARDungeon|Defense")
    EARDungeonReactionResult PressDodge(EARDungeonDodgeDirection Direction);

    UFUNCTION(BlueprintCallable, Category="ARDungeon|Defense")
    bool BeginDodgeSelection();

    UFUNCTION(BlueprintCallable, Category="ARDungeon|Defense")
    EARDungeonReactionResult ConfirmDodgeSelection(EARDungeonDodgeDirection Direction);

    UFUNCTION(BlueprintPure, Category="ARDungeon|Defense")
    bool IsDodgeSelectionActive() const { return bDodgeSelectionActive; }
    
    UFUNCTION(BlueprintCallable, Category="ARDungeon|Defense")
    EARDungeonReactionResult PressParry();

    UFUNCTION(BlueprintPure, Category="ARDungeon|Defense")
    float GetTimingProgress() const { return TimingProgress; }

    UFUNCTION(BlueprintCallable, Category = "ARDungeon|Defense")
    void CompleteParryCounter();

    UFUNCTION(BlueprintPure, Category = "ARDungeon|Defense")
    bool IsAwaitingParryCounter() const
    {
        return bAwaitingParryCounter;
    }
   
    
    UFUNCTION(BlueprintPure, Category="ARDungeon|Defense")
    bool IsTimingActive() const { return bTimingActive; }

    UFUNCTION(BlueprintCallable, Category="ARDungeon|Defense")
    void QueueSuccessfulParryCounter(AActor* Target, EARDungeonElement Element, FGameplayTag BodyPartTag, float BaseDamage);

    UFUNCTION(BlueprintCallable, Category="ARDungeon|Defense")
    void FinishCompositeAttackAndResolveCounters();

    UFUNCTION(BlueprintPure, Category="ARDungeon|Defense")
    int32 GetQueuedCounterCount() const { return PendingCounters.Num(); }

private:
    UPROPERTY()
    TArray<FARDungeonPendingCounter> PendingCounters;
    
    float DodgeSelectionProgress = 0.0f;
    bool bDodgeSelectionActive = false;

    FARDungeonAttackHitDefinition ActiveHit;
    float TimingElapsed = 0.0f;
    float TimingDuration = 2.0f;
    float TimingProgress = 0.0f;
    bool bTimingActive = false;

    EARDungeonReactionResult ResolveAndStop(EARDungeonReactionResult Result);

    bool bAwaitingParryCounter = false;
};
