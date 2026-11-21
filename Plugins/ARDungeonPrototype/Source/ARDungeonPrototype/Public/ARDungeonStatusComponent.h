#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "ARDungeonPrototypeTypes.h"
#include "ARDungeonStatusComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FARDungeonStatusEvent, EARDungeonStatusType, StatusType, const FARDungeonStatusInstance&, Instance);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FARDungeonStatusResistedEvent, EARDungeonStatusType, StatusType, float, ResistancePercent);

// Unreal Header Tool does not support TArray directly as a reflected TMap value.
// Wrap each status queue in a reflected struct instead.
USTRUCT(BlueprintType)
struct FARDungeonStatusQueue
{
    GENERATED_BODY()

    UPROPERTY()
    TArray<FARDungeonStatusInstance> Instances;
};

UCLASS(ClassGroup=(ARDungeon), meta=(BlueprintSpawnableComponent))
class ARDUNGEONPROTOTYPE_API UARDungeonStatusComponent : public UActorComponent
{
    GENERATED_BODY()
public:
    UARDungeonStatusComponent();

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Status Resistance")
    TMap<EARDungeonStatusType, float> StatusResistance;

    UPROPERTY(BlueprintAssignable, Category="Status Events")
    FARDungeonStatusEvent OnStatusApplied;

    UPROPERTY(BlueprintAssignable, Category="Status Events")
    FARDungeonStatusEvent OnStatusBecameActive;

    UPROPERTY(BlueprintAssignable, Category="Status Events")
    FARDungeonStatusEvent OnStatusSuspended;

    UPROPERTY(BlueprintAssignable, Category="Status Events")
    FARDungeonStatusEvent OnStatusTick;

    UPROPERTY(BlueprintAssignable, Category="Status Events")
    FARDungeonStatusEvent OnStatusExpired;

    UPROPERTY(BlueprintAssignable, Category="Status Events")
    FARDungeonStatusResistedEvent OnStatusResisted;

    UFUNCTION(BlueprintCallable, Category="ARDungeon|Status")
    bool TryApplyStatus(EARDungeonStatusType Type, float Magnitude, int32 DurationInOwnerTurns, int32 StunActionCount = 0);

    UFUNCTION(BlueprintCallable, Category="ARDungeon|Status")
    void ProcessOwnerTurnStart();

    UFUNCTION(BlueprintCallable, Category="ARDungeon|Status")
    void ProcessOwnerTurnEnd();

    UFUNCTION(BlueprintCallable, Category="ARDungeon|Status")
    bool ConsumeStunAction();

    UFUNCTION(BlueprintPure, Category="ARDungeon|Status")
    float GetResistance(EARDungeonStatusType Type) const;

    UFUNCTION(BlueprintPure, Category="ARDungeon|Status")
    TArray<FARDungeonStatusInstance> GetStatusQueue(EARDungeonStatusType Type) const;

    UFUNCTION(BlueprintCallable, Category="ARDungeon|Status")
    void ClearAllStatuses();

private:
    UPROPERTY()
    TMap<EARDungeonStatusType, FARDungeonStatusQueue> StatusQueues;

    int64 NextApplicationOrder = 1;
    static float GetStrengthKey(const FARDungeonStatusInstance& Instance);
    void SortQueue(TArray<FARDungeonStatusInstance>& Queue);
};
