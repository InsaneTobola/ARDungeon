#include "ARDungeonCombatManagerComponent.h"

#include "ARDungeonParticipantComponent.h"
#include "ARDungeonStatusComponent.h"

UARDungeonCombatManagerComponent::UARDungeonCombatManagerComponent()
{
    PrimaryComponentTick.bCanEverTick = false;
}

bool UARDungeonCombatManagerComponent::StartCombat(const TArray<AActor*>& Combatants, AActor* PlayerActor)
{
    RegisteredCombatants.Reset();
    InitiativeOrder.Reset();
    Player = PlayerActor;
    CurrentParticipant.Reset();
    CurrentIndex = INDEX_NONE;
    RoundNumber = 1;
    bCombatActive = false;

    if (!IsValid(PlayerActor) || !PlayerActor->FindComponentByClass<UARDungeonParticipantComponent>()) return false;

    for (AActor* Actor : Combatants)
    {
        if (!IsValid(Actor)) continue;
        if (UARDungeonParticipantComponent* Participant = Actor->FindComponentByClass<UARDungeonParticipantComponent>())
        {
            Participant->bIsPlayer = (Actor == PlayerActor);
            RegisteredCombatants.AddUnique(Actor);
        }
    }
    if (UARDungeonParticipantComponent* PlayerStats = PlayerActor->FindComponentByClass<UARDungeonParticipantComponent>())
    {
        PlayerStats->bIsPlayer = true;
        RegisteredCombatants.AddUnique(PlayerActor);
    }

    if (RegisteredCombatants.Num() < 2) return false;
    bCombatActive = true;
    BuildInitiativeOrder();
    StartNextTurn();
    return bCombatActive;
}

bool UARDungeonCombatManagerComponent::IsActorAlive(AActor* Actor) const
{
    if (!IsValid(Actor)) return false;
    const UARDungeonParticipantComponent* Participant = Actor->FindComponentByClass<UARDungeonParticipantComponent>();
    return Participant && Participant->bIsAlive && Participant->GetHealth() > 0.0f;
}

bool UARDungeonCombatManagerComponent::HasLivingOpponents() const
{
    for (AActor* Actor : RegisteredCombatants)
    {
        if (Actor != Player && IsActorAlive(Actor)) return true;
    }
    return false;
}

void UARDungeonCombatManagerComponent::BuildInitiativeOrder()
{
    InitiativeOrder.Reset();
    for (AActor* Actor : RegisteredCombatants)
    {
        if (!IsActorAlive(Actor)) continue;
        const UARDungeonParticipantComponent* Participant = Actor->FindComponentByClass<UARDungeonParticipantComponent>();
        FARDungeonTurnEntry Entry;
        Entry.Actor = Actor;
        Entry.InitiativeScore = FMath::Max(0.0f, Participant->GetSpeed()) + FMath::RandRange(0, 10);
        Entry.TieBreak = FMath::RandRange(0, MAX_int32);
        InitiativeOrder.Add(Entry);
    }

    // The queue is immutable until the end of the round. Ties are randomly resolved once here.
    for (int32 Index = InitiativeOrder.Num() - 1; Index > 0; --Index)
    {
        const int32 SwapIndex = FMath::RandRange(0, Index);
        InitiativeOrder.Swap(Index, SwapIndex);
    }
    InitiativeOrder.Sort([](const FARDungeonTurnEntry& A, const FARDungeonTurnEntry& B)
    {
        if (!FMath::IsNearlyEqual(A.InitiativeScore, B.InitiativeScore)) return A.InitiativeScore > B.InitiativeScore;
        return A.TieBreak < B.TieBreak;
    });
}

void UARDungeonCombatManagerComponent::StartNextTurn()
{
    if (!bCombatActive) return;

    if (!IsActorAlive(Player))
    {
        FinishCombat(false);
        return;
    }
    if (!HasLivingOpponents())
    {
        FinishCombat(true);
        return;
    }

    while (true)
    {
        ++CurrentIndex;
        if (CurrentIndex >= InitiativeOrder.Num())
        {
            ++RoundNumber;
            BuildInitiativeOrder();
            CurrentIndex = 0;
            OnRoundStarted.Broadcast(RoundNumber);
        }

        if (InitiativeOrder.Num() == 0)
        {
            FinishCombat(HasLivingOpponents() == false);
            return;
        }

        AActor* NextActor = InitiativeOrder[CurrentIndex].Actor.Get();
        if (!IsActorAlive(NextActor)) continue;

        CurrentParticipant = NextActor;
        UARDungeonParticipantComponent* Participant = NextActor->FindComponentByClass<UARDungeonParticipantComponent>();
        if (Participant && Participant->bIsPlayer)
        {
            Participant->AddMana(50.0f);
        }
        if (UARDungeonStatusComponent* Status = NextActor->FindComponentByClass<UARDungeonStatusComponent>())
        {
            Status->ProcessOwnerTurnStart();
        }

        OnTurnStarted.Broadcast(NextActor, RoundNumber, Participant && Participant->bIsPlayer);
        return;
    }
}

void UARDungeonCombatManagerComponent::EndCurrentTurn()
{
    if (!bCombatActive) return;

    if (AActor* Actor = CurrentParticipant.Get())
    {
        if (UARDungeonStatusComponent* Status = Actor->FindComponentByClass<UARDungeonStatusComponent>())
        {
            Status->ProcessOwnerTurnEnd();
        }
    }
    CurrentParticipant.Reset();
    StartNextTurn();
}

void UARDungeonCombatManagerComponent::NotifyPlayerUsedPotion()
{
    if (!bCombatActive || CurrentParticipant.Get() != Player) return;
    // The inventory decrement is performed by the caller. Potion use consumes the player's full turn.
    EndCurrentTurn();
}

void UARDungeonCombatManagerComponent::FinishCombat(const bool bPlayerWon)
{
    if (!bCombatActive) return;
    bCombatActive = false;
    CurrentParticipant.Reset();
    InitiativeOrder.Reset();

    if (bPlayerWon)
    {
        if (UARDungeonParticipantComponent* PlayerStats = IsValid(Player) ? Player->FindComponentByClass<UARDungeonParticipantComponent>() : nullptr)
        {
            PlayerStats->RestoreManaToMaximum();
        }
    }
    OnCombatEnded.Broadcast(bPlayerWon);
}
