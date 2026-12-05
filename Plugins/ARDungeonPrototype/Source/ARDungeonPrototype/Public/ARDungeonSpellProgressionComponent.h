#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "ARDungeonPrototypeTypes.h"
#include "ARDungeonSpellProgressionComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FARDungeonProgressionChangedEvent);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FARDungeonSpellUnlockedEvent, FName, SpellId);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FARDungeonSpellUnlockAttemptCompletedEvent, FName, SpellId, bool, bSucceeded);

/**
 * Stores a player's spell unlocks and universal rune balance.
 * Attach this component to PlayerState so progression is independent of the current Pawn.
 * The school-level requirement is checked only when the player unlocks a spell.
 */
UCLASS(ClassGroup=(ARDungeon), meta=(BlueprintSpawnableComponent))
class ARDUNGEONPROTOTYPE_API UARDungeonSpellProgressionComponent : public UActorComponent
{
    GENERATED_BODY()

public:
    UARDungeonSpellProgressionComponent();

    virtual void BeginPlay() override;
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

    /** Catalogue of regular player spells available to this progression component. */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="ARDungeon|Spells", meta=(TitleProperty="SpellId"))
    TArray<TObjectPtr<UARDungeonSpellDefinition>> SpellDefinitions;

    /** Test-only: grants every valid entry in SpellDefinitions on the server at BeginPlay. */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="ARDungeon|Testing")
    bool bGrantAllConfiguredSpellsForTesting = false;

    UPROPERTY(BlueprintAssignable, Category="ARDungeon|Progression")
    FARDungeonProgressionChangedEvent OnProgressionChanged;

    /** Broadcast on the server when a spell becomes unlocked. */
    UPROPERTY(BlueprintAssignable, Category="ARDungeon|Progression")
    FARDungeonSpellUnlockedEvent OnSpellUnlocked;

    /** Reports the result of a client-requested unlock after the server validates it. */
    UPROPERTY(BlueprintAssignable, Category="ARDungeon|Progression")
    FARDungeonSpellUnlockAttemptCompletedEvent OnSpellUnlockAttemptCompleted;

    UFUNCTION(BlueprintPure, Category="ARDungeon|Progression")
    int32 GetAvailableRunes() const { return AvailableRunes; }

    UFUNCTION(BlueprintPure, Category="ARDungeon|Progression")
    bool IsSpellUnlocked(FName SpellId) const;

    UFUNCTION(BlueprintPure, Category="ARDungeon|Progression")
    bool IsSpellUnlockedByPatternId(FName PatternId) const;

    /** Returns only pattern IDs belonging to currently unlocked spells. */
    UFUNCTION(BlueprintPure, Category="ARDungeon|Progression")
    TArray<FName> GetUnlockedPatternIds() const;

    /** Returns the matching definition only if PatternId is unique in the catalogue. */
    UFUNCTION(BlueprintPure, Category="ARDungeon|Progression")
    UARDungeonSpellDefinition* FindSpellDefinitionByPatternId(FName PatternId) const;

    /** Read-only client/server availability check. No rune is consumed. */
    UFUNCTION(BlueprintPure, Category="ARDungeon|Progression")
    bool CanUnlockSpell(const UARDungeonSpellDefinition* Spell) const;

    /**
     * Requests a permanent unlock. On the server this returns the final result immediately.
     * On the owning client the request is asynchronous; use OnSpellUnlockAttemptCompleted.
     */
    UFUNCTION(BlueprintCallable, Category="ARDungeon|Progression")
    bool TryUnlockSpell(UARDungeonSpellDefinition* Spell);

    /** Server-only: called by chest/reward/inventory logic when a universal rune is granted. */
    UFUNCTION(BlueprintCallable, Category="ARDungeon|Progression")
    void AddRunes(int32 Amount);

    /** Test-only direct grant. Works only when the test switch is enabled and on authority. */
    UFUNCTION(BlueprintCallable, Category="ARDungeon|Testing")
    bool GrantSpellForTesting(UARDungeonSpellDefinition* Spell);

private:
    UPROPERTY(SaveGame, ReplicatedUsing=OnRep_ProgressionChanged, BlueprintReadOnly, Category="ARDungeon|Progression", meta=(AllowPrivateAccess="true", ClampMin="0"))
    int32 AvailableRunes = 0;

    UPROPERTY(SaveGame, ReplicatedUsing=OnRep_ProgressionChanged, BlueprintReadOnly, Category="ARDungeon|Progression", meta=(AllowPrivateAccess="true"))
    TArray<FName> UnlockedSpellIds;

    UFUNCTION()
    void OnRep_ProgressionChanged();

    UFUNCTION(Server, Reliable)
    void ServerTryUnlockSpell(FName SpellId);

    UFUNCTION(Client, Reliable)
    void ClientNotifyUnlockAttemptResult(FName SpellId, bool bSucceeded);

    bool TryUnlockSpell_Authority(UARDungeonSpellDefinition* Spell);
    bool HasRequiredSchoolLevel(const UARDungeonSpellDefinition* Spell) const;
    bool IsDefinitionInCatalogue(const UARDungeonSpellDefinition* Spell) const;
    UARDungeonSpellDefinition* FindSpellDefinitionById(FName SpellId) const;
    void NotifyProgressionChanged(FName UnlockedSpellId = NAME_None);
};
