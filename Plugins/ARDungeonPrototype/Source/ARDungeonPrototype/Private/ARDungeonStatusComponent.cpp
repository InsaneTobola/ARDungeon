#include "ARDungeonStatusComponent.h"

UARDungeonStatusComponent::UARDungeonStatusComponent()
{
    PrimaryComponentTick.bCanEverTick = false;
}

float UARDungeonStatusComponent::GetResistance(const EARDungeonStatusType Type) const
{
    if (const float* Value = StatusResistance.Find(Type))
    {
        return FMath::Clamp(*Value, 0.0f, 100.0f);
    }
    return 0.0f;
}

float UARDungeonStatusComponent::GetStrengthKey(const FARDungeonStatusInstance& Instance)
{
    return FMath::Abs(Instance.Magnitude);
}

void UARDungeonStatusComponent::SortQueue(TArray<FARDungeonStatusInstance>& Queue)
{
    Queue.Sort([](const FARDungeonStatusInstance& A, const FARDungeonStatusInstance& B)
    {
        const float StrengthA = UARDungeonStatusComponent::GetStrengthKey(A);
        const float StrengthB = UARDungeonStatusComponent::GetStrengthKey(B);
        if (!FMath::IsNearlyEqual(StrengthA, StrengthB)) return StrengthA > StrengthB;
        return A.ApplicationOrder < B.ApplicationOrder; // FIFO for equal strengths.
    });
}

bool UARDungeonStatusComponent::TryApplyStatus(
    const EARDungeonStatusType Type,
    const float Magnitude,
    const int32 DurationInOwnerTurns,
    const int32 StunActionCount)
{
    // All statuses share the same resistance rule: a successful roll prevents the entire application.
    // Resistance never reduces strength or duration. Each application rolls independently.
    const float Resistance = GetResistance(Type);
    const float Roll = FMath::FRandRange(0.0f, 100.0f);
    if (Roll < Resistance || Resistance >= 100.0f)
    {
        OnStatusResisted.Broadcast(Type, Resistance);
        return false;
    }

    FARDungeonStatusInstance Instance;
    Instance.Type = Type;
    Instance.Magnitude = Magnitude;
    Instance.ApplicationOrder = NextApplicationOrder++;

    if (Type == EARDungeonStatusType::Stun)
    {
        Instance.RemainingStunActions = FMath::Max(0, StunActionCount > 0 ? StunActionCount : FMath::RoundToInt(Magnitude));
        Instance.RemainingOwnerTurns = 0;
        if (Instance.RemainingStunActions <= 0) return false;
        Instance.Magnitude = static_cast<float>(Instance.RemainingStunActions);
    }
    else
    {
        Instance.RemainingOwnerTurns = FMath::Max(1, DurationInOwnerTurns);
        Instance.RemainingStunActions = 0;
    }

    TArray<FARDungeonStatusInstance>& Queue = StatusQueues.FindOrAdd(Type).Instances;
    const int64 PreviousActiveOrder = Queue.Num() > 0 ? Queue[0].ApplicationOrder : INDEX_NONE;
    Queue.Add(Instance);
    SortQueue(Queue);

    bool bActiveChanged = false;
    FARDungeonStatusInstance PreviousActiveCopy;
    FARDungeonStatusInstance NewActiveCopy;
    if (Queue.Num() > 0 && Queue[0].ApplicationOrder != PreviousActiveOrder)
    {
        bActiveChanged = true;
        if (PreviousActiveOrder != INDEX_NONE)
        {
            if (const FARDungeonStatusInstance* PreviousActive = Queue.FindByPredicate([PreviousActiveOrder](const FARDungeonStatusInstance& Item)
            {
                return Item.ApplicationOrder == PreviousActiveOrder;
            }))
            {
                PreviousActiveCopy = *PreviousActive;
            }
        }
        NewActiveCopy = Queue[0];
    }

    // Broadcast copies only after internal queue mutations are complete. Blueprint listeners may enqueue more effects.
    OnStatusApplied.Broadcast(Type, Instance);
    if (bActiveChanged)
    {
        if (PreviousActiveOrder != INDEX_NONE) OnStatusSuspended.Broadcast(Type, PreviousActiveCopy);
        OnStatusBecameActive.Broadcast(Type, NewActiveCopy);
    }
    return true;
}

void UARDungeonStatusComponent::ProcessOwnerTurnStart()
{
    // Snapshot first: listeners may add new statuses while processing a tick.
    TArray<TPair<EARDungeonStatusType, FARDungeonStatusInstance>> ActiveStatuses;
    for (const TPair<EARDungeonStatusType, FARDungeonStatusQueue>& Pair : StatusQueues)
    {
        const TArray<FARDungeonStatusInstance>& Queue = Pair.Value.Instances;
        if (Queue.Num() == 0 || Pair.Key == EARDungeonStatusType::Stun) continue;
        ActiveStatuses.Emplace(Pair.Key, Queue[0]);
    }
    for (const TPair<EARDungeonStatusType, FARDungeonStatusInstance>& Active : ActiveStatuses)
    {
        OnStatusTick.Broadcast(Active.Key, Active.Value);
    }
}

void UARDungeonStatusComponent::ProcessOwnerTurnEnd()
{
    TArray<TPair<EARDungeonStatusType, FARDungeonStatusInstance>> SuspendedStatuses;
    TArray<TPair<EARDungeonStatusType, FARDungeonStatusInstance>> ExpiredStatuses;
    TArray<TPair<EARDungeonStatusType, FARDungeonStatusInstance>> ActivatedStatuses;
    TArray<EARDungeonStatusType> EmptyTypes;

    // Mutate all queues first, then broadcast. This prevents delegate callbacks from invalidating TMap iteration.
    for (TPair<EARDungeonStatusType, FARDungeonStatusQueue>& Pair : StatusQueues)
    {
        TArray<FARDungeonStatusInstance>& Queue = Pair.Value.Instances;
        if (Queue.Num() == 0 || Pair.Key == EARDungeonStatusType::Stun) continue;

        --Queue[0].RemainingOwnerTurns;
        if (Queue[0].RemainingOwnerTurns <= 0)
        {
            const FARDungeonStatusInstance Expired = Queue[0];
            Queue.RemoveAt(0);
            SuspendedStatuses.Emplace(Pair.Key, Expired);
            ExpiredStatuses.Emplace(Pair.Key, Expired);
            if (Queue.Num() > 0) ActivatedStatuses.Emplace(Pair.Key, Queue[0]);
        }
        if (Queue.Num() == 0) EmptyTypes.Add(Pair.Key);
    }
    for (const EARDungeonStatusType Type : EmptyTypes) StatusQueues.Remove(Type);

    for (const auto& Entry : SuspendedStatuses) OnStatusSuspended.Broadcast(Entry.Key, Entry.Value);
    for (const auto& Entry : ExpiredStatuses) OnStatusExpired.Broadcast(Entry.Key, Entry.Value);
    for (const auto& Entry : ActivatedStatuses) OnStatusBecameActive.Broadcast(Entry.Key, Entry.Value);
}

bool UARDungeonStatusComponent::ConsumeStunAction()
{
    FARDungeonStatusQueue* QueueData = StatusQueues.Find(EARDungeonStatusType::Stun);
    if (!QueueData || QueueData->Instances.Num() == 0) return false;
    TArray<FARDungeonStatusInstance>& Queue = QueueData->Instances;

    // One call per action slot. A Stun applied mid-turn therefore blocks the next slot immediately.
    FARDungeonStatusInstance ExpiredOrActive = Queue[0];
    --Queue[0].RemainingStunActions;
    const bool bExpired = Queue[0].RemainingStunActions <= 0;
    if (bExpired)
    {
        ExpiredOrActive = Queue[0];
        Queue.RemoveAt(0);
    }
    const bool bHasNext = Queue.Num() > 0;
    FARDungeonStatusInstance NextActive;
    if (bHasNext) NextActive = Queue[0];
    if (Queue.Num() == 0) StatusQueues.Remove(EARDungeonStatusType::Stun);

    if (bExpired)
    {
        OnStatusSuspended.Broadcast(EARDungeonStatusType::Stun, ExpiredOrActive);
        OnStatusExpired.Broadcast(EARDungeonStatusType::Stun, ExpiredOrActive);
        if (bHasNext) OnStatusBecameActive.Broadcast(EARDungeonStatusType::Stun, NextActive);
    }
    return true;
}

TArray<FARDungeonStatusInstance> UARDungeonStatusComponent::GetStatusQueue(const EARDungeonStatusType Type) const
{
    if (const FARDungeonStatusQueue* Queue = StatusQueues.Find(Type)) return Queue->Instances;
    return {};
}

void UARDungeonStatusComponent::ClearAllStatuses()
{
    TArray<TPair<EARDungeonStatusType, FARDungeonStatusInstance>> ActiveStatuses;
    for (const TPair<EARDungeonStatusType, FARDungeonStatusQueue>& Pair : StatusQueues)
    {
        const TArray<FARDungeonStatusInstance>& Queue = Pair.Value.Instances;
        if (Queue.Num() > 0) ActiveStatuses.Emplace(Pair.Key, Queue[0]);
    }
    StatusQueues.Empty();
    for (const TPair<EARDungeonStatusType, FARDungeonStatusInstance>& Active : ActiveStatuses)
    {
        OnStatusSuspended.Broadcast(Active.Key, Active.Value);
    }
}
