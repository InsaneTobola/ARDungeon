#include "ARDungeonActiveDefenseComponent.h"

#include "ARDungeonCombatRulesLibrary.h"

namespace
{
    const TCHAR* GetAttackDirectionName(
        EARDungeonAttackDirection Direction)
    {
        switch (Direction)
        {
        case EARDungeonAttackDirection::FromLeft:
            return TEXT("FromLeft");

        case EARDungeonAttackDirection::FromRight:
            return TEXT("FromRight");

        case EARDungeonAttackDirection::Overhead:
            return TEXT("Overhead");

        default:
            return TEXT("Unknown");
        }
    }

    const TCHAR* GetDodgeDirectionName(
        EARDungeonDodgeDirection Direction)
    {
        switch (Direction)
        {
        case EARDungeonDodgeDirection::Left:
            return TEXT("Left");

        case EARDungeonDodgeDirection::Right:
            return TEXT("Right");

        case EARDungeonDodgeDirection::Back:
            return TEXT("Back");

        default:
            return TEXT("Unknown");
        }
    }
}

UARDungeonActiveDefenseComponent::UARDungeonActiveDefenseComponent()
{
    PrimaryComponentTick.bCanEverTick = true;
    SetComponentTickEnabled(false);
}

void UARDungeonActiveDefenseComponent::BeginCompositeAttack()
{
    PendingCounters.Reset();
    bAwaitingParryCounter = false;
}

void UARDungeonActiveDefenseComponent::StartTimingForHit(const FARDungeonAttackHitDefinition& Hit)
{
    ActiveHit = Hit;
    TimingElapsed = 0.0f;
    TimingProgress = 0.0f;
    TimingDuration = FMath::Max(0.01f, Hit.TimingBarBaseDuration) / FMath::Max(0.01f, Hit.SliderSpeed);
    
    const EARDungeonDodgeDirection RequiredDirection =
    UARDungeonCombatRulesLibrary::GetRequiredDodgeDirection(
        Hit.Direction
    );

    UE_LOG(
        LogTemp,
        Warning,
        TEXT("[Defense] Incoming attack | AttackDirection=%s | RequiredDodge=%s | DodgeWindow=%.2f-%.2f"),
        GetAttackDirectionName(Hit.Direction),
        GetDodgeDirectionName(RequiredDirection),
        Hit.DodgeWindow.Start,
        Hit.DodgeWindow.End
    );
    
    DodgeSelectionProgress = 0.0f;
    bDodgeSelectionActive = false;
    bTimingActive = true;
    SetComponentTickEnabled(true);

    OnTimingStarted.Broadcast(ActiveHit);
    OnTimingProgress.Broadcast(TimingProgress);
}

void UARDungeonActiveDefenseComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
    Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
    if (!bTimingActive || bDodgeSelectionActive) return;

    TimingElapsed += DeltaTime;
    TimingProgress = FMath::Clamp(TimingElapsed / TimingDuration, 0.0f, 1.0f);
    OnTimingProgress.Broadcast(TimingProgress);
    if (TimingProgress >= 1.0f)
    {
        ResolveAndStop(EARDungeonReactionResult::Failed);
    }
}

EARDungeonReactionResult UARDungeonActiveDefenseComponent::ResolveAndStop(
    const EARDungeonReactionResult Result)
{
    if (!bTimingActive)
    {
        return EARDungeonReactionResult::Failed;
    }

    bTimingActive = false;
    bDodgeSelectionActive = false;
    DodgeSelectionProgress = 0.0f;

    // A successful Parry must remain pending until its counter is completed.
    bAwaitingParryCounter =
        Result == EARDungeonReactionResult::Parried;

    SetComponentTickEnabled(false);

    const float Damage =
        Result == EARDungeonReactionResult::Failed
            ? ActiveHit.Damage
            : 0.0f;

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
    if (!bTimingActive || bDodgeSelectionActive)
    {
        return EARDungeonReactionResult::Failed;
    }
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

bool UARDungeonActiveDefenseComponent::BeginDodgeSelection()
{
    if (!bTimingActive || bDodgeSelectionActive)
    {
        return false;
    }
    
    // Dodge can only start inside its configured timing window.
    if (!ActiveHit.DodgeWindow.Contains(TimingProgress))
    {
        UE_LOG(
            LogTemp,
            Warning,
            TEXT(
                "[Defense] Dodge rejected. Timing %.3f outside window %.2f-%.2f. Taking damage."
            ),
            TimingProgress,
            ActiveHit.DodgeWindow.Start,
            ActiveHit.DodgeWindow.End
        );

        ResolveAndStop(EARDungeonReactionResult::Failed);
        return false;
    }

    
    DodgeSelectionProgress = TimingProgress;
    bDodgeSelectionActive = true;

    UE_LOG(LogTemp, Log,
        TEXT("[Defense] Dodge selection started. Timing: %.3f"),
        DodgeSelectionProgress);

    return true;
}

EARDungeonReactionResult UARDungeonActiveDefenseComponent::ConfirmDodgeSelection(
    EARDungeonDodgeDirection Direction)
{
    if (!bTimingActive || !bDodgeSelectionActive)
    {
        return EARDungeonReactionResult::Failed;
    }

    const EARDungeonReactionResult Result =
        UARDungeonCombatRulesLibrary::ResolveDodge(
            ActiveHit,
            Direction,
            DodgeSelectionProgress
        );

    const EARDungeonDodgeDirection RequiredDirection =
    UARDungeonCombatRulesLibrary::GetRequiredDodgeDirection(
        ActiveHit.Direction
    );

    const bool bCorrectDirection =
        Direction == RequiredDirection;

    UE_LOG(
        LogTemp,
        Warning,
        TEXT("[Defense] Dodge evaluation | Attack=%s | Required=%s | PlayerSelected=%s | DirectionCorrect=%s | Timing=%.3f | Result=%d"),
        GetAttackDirectionName(ActiveHit.Direction),
        GetDodgeDirectionName(RequiredDirection),
        GetDodgeDirectionName(Direction),
        bCorrectDirection ? TEXT("TRUE") : TEXT("FALSE"),
        DodgeSelectionProgress,
        static_cast<int32>(Result)
    );
    
    return ResolveAndStop(Result);
}

void UARDungeonActiveDefenseComponent::CompleteParryCounter()
{
    if (!bAwaitingParryCounter)
    {
        UE_LOG(
            LogTemp,
            Warning,
            TEXT("[Defense] CompleteParryCounter called without pending Parry.")
        );

        return;
    }

    bAwaitingParryCounter = false;

    UE_LOG(
        LogTemp,
        Warning,
        TEXT("[Defense] Parry counter completed.")
    );

    OnParryCounterCompleted.Broadcast();
}

void UARDungeonActiveDefenseComponent::CancelParrySequence()
{
    if (!bAwaitingParryCounter)
    {
        UE_LOG(
            LogTemp,
            Warning,
            TEXT("[Defense] CancelParrySequence called without pending Parry.")
        );

        return;
    }

    bAwaitingParryCounter = false;

    UE_LOG(
        LogTemp,
        Warning,
        TEXT("[Defense] Parry sequence cancelled.")
    );

    OnParrySequenceCancelled.Broadcast();
}
