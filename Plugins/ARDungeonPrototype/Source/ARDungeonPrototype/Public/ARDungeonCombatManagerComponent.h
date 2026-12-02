#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"

class AActor;
#include "ARDungeonCombatManagerComponent.generated.h"

class UARDungeonParticipantComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FARDungeonTurnStartedEvent, AActor*, Participant, int32, RoundNumber, bool, bIsPlayerTurn);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FARDungeonCombatEndedEvent, bool, bPlayerWon);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FARDungeonRoundStartedEvent, int32, RoundNumber);

USTRUCT()
struct FARDungeonTurnEntry
{
    GENERATED_BODY()
    TWeakObjectPtr<AActor> Actor;
    float InitiativeScore = 0.0f;
    int32 TieBreak = 0;
};

UCLASS(ClassGroup=(ARDungeon), meta=(BlueprintSpawnableComponent))
class ARDUNGEONPROTOTYPE_API UARDungeonCombatManagerComponent : public UActorComponent
{
    GENERATED_BODY()
public:
    UARDungeonCombatManagerComponent();

    UPROPERTY(BlueprintAssignable, Category="Combat Events")
    FARDungeonTurnStartedEvent OnTurnStarted;

    UPROPERTY(BlueprintAssignable, Category="Combat Events")
    FARDungeonCombatEndedEvent OnCombatEnded;

    UPROPERTY(BlueprintAssignable, Category="Combat Events")
    FARDungeonRoundStartedEvent OnRoundStarted;

    UFUNCTION(BlueprintCallable, Category="ARDungeon|Combat")
    bool StartCombat(const TArray<AActor*>& Combatants, AActor* PlayerActor);

    UFUNCTION(BlueprintCallable, Category="ARDungeon|Combat")
    void EndCurrentTurn();

    UFUNCTION(BlueprintCallable, Category="ARDungeon|Combat")
    void NotifyPlayerUsedPotion();

    UFUNCTION(BlueprintPure, Category="ARDungeon|Combat")
    AActor* GetCurrentParticipant() const { return CurrentParticipant.Get(); }

    UFUNCTION(BlueprintPure, Category="ARDungeon|Combat")
    int32 GetCurrentRound() const { return RoundNumber; }

    UFUNCTION(BlueprintPure, Category="ARDungeon|Combat")
    TArray<AActor*> GetUpcomingTurnOrder(int32 MaxEntries = 4) const;
    
    UFUNCTION(BlueprintPure, Category="ARDungeon|Combat")
    bool IsCombatActive() const { return bCombatActive; }

private:
    UPROPERTY()
    TArray<TObjectPtr<AActor>> RegisteredCombatants;

    UPROPERTY()
    TObjectPtr<AActor> Player = nullptr;

    TArray<FARDungeonTurnEntry> InitiativeOrder;
    TArray<FARDungeonTurnEntry> NextInitiativeOrder;
    
    int32 CurrentIndex = INDEX_NONE;
    int32 RoundNumber = 0;
    bool bCombatActive = false;
    TWeakObjectPtr<AActor> CurrentParticipant;

    void BuildInitiativeOrder(TArray<FARDungeonTurnEntry>& OutOrder);
    void StartNextTurn();
    void FinishCombat(const bool bPlayerWon);
    bool IsActorAlive(AActor* Actor) const;
    bool HasLivingOpponents() const;
};
