#include "ARDungeonActiveDefenseComponent.h"

#include "ARDungeonCombatRulesLibrary.h"

UARDungeonActiveDefenseComponent::UARDungeonActiveDefenseComponent()
{
    PrimaryComponentTick.bCanEverTick = true;
    SetComponentTickEnabled(false);
}

void UARDungeonActiveDefenseComponent::BeginCompositeAttack()
{
    PendingCounters.Reset();
}

void UARDungeonActiveDefenseComponent::StartTimingForHit(const FARDungeonAttackHitDefinition& Hit)
{
    ActiveHit = Hit;
    TimingElapsed = 0.0f;
    TimingProgress = 0.0f;
    TimingDuration = FMath::Max(0.01f, Hit.TimingBarBaseDuration) / FMath::Max(0.01f, Hit.SliderSpeed);
    bTimingActive = true;
    SetComponentTickEnabled(true);

    OnTimingStarted.Broadcast(ActiveHit);
    OnTimingProgress.Broadcast(TimingProgress);
}

void UARDungeonActiveDefenseComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
    Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
    if (!bTimingActive) return;

    TimingElapsed += DeltaTime;
    TimingProgress = FMath::Clamp(TimingElapsed / TimingDuration, 0.0f, 1.0f);
    OnTimingProgress.Broadcast(TimingProgress);
    if (TimingProgress >= 1.0f)
    {
        ResolveAndStop(EARDungeonReactionResult::Failed);
    }
}

EARDungeonReactionResult UARDungeonActiveDefenseComponent::ResolveAndStop(const EARDungeonReactionResult Result)
{
    if (!bTimingActive) return EARDungeonReactionResult::Failed;
    bTimingActive = false;
    SetComponentTickEnabled(false);
    const float Damage = Result == EARDungeonReactionResult::Failed ? ActiveHit.Damage : 0.0f;
    OnDefenseReactionResolved.Broadcast(Result, Damage);
    return Result;
}

EARDungeonReactionResult UARDungeonActiveDefenseComponent::PressDodge(const EARDungeonDodgeDirection Direction)
{
    if (!bTimingActive) return EARDungeonReactionResult::Failed;
    const EARDungeonReactionResult Result = UARDungeonCombatRulesLibrary::ResolveDodge(ActiveHit, Direction, TimingProgress);
    return ResolveAndStop(Result);
}

EARDungeonReactionResult UARDungeonActiveDefenseComponent::PressParry()
{
    if (!bTimingActive) return EARDungeonReactionResult::Failed;
    const EARDungeonReactionResult Result = UARDungeonCombatRulesLibrary::ResolveParry(ActiveHit, TimingProgress);
    return ResolveAndStop(Result);
}

void UARDungeonActiveDefenseComponent::QueueSuccessfulParryCounter(
    AActor* Target,
    const EARDungeonElement Element,
    const FGameplayTag BodyPartTag,
    const float BaseDamage)
{
    if (!IsValid(Target)) return;
    FARDungeonPendingCounter& Counter = PendingCounters.AddDefaulted_GetRef();
    Counter.Target = Target;
    Counter.Element = Element;
    Counter.BodyPartTag = BodyPartTag;
    Counter.BaseDamage = FMath::Max(0.0f, BaseDamage);
}

void UARDungeonActiveDefenseComponent::FinishCompositeAttackAndResolveCounters()
{
    // Counters are emitted only after the full multi-hit sequence has finished.
    for (const FARDungeonPendingCounter& Counter : PendingCounters)
    {
        if (IsValid(Counter.Target))
        {
            OnParryCounterReady.Broadcast(Counter.Target, Counter.Element, Counter.BodyPartTag, Counter.BaseDamage);
        }
    }
    PendingCounters.Reset();
}
