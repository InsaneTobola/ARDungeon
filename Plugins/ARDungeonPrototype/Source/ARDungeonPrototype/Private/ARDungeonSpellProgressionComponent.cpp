#include "ARDungeonSpellProgressionComponent.h"

#include "AbilitySystemComponent.h"
#include "AbilitySystemInterface.h"
#include "GameFramework/Actor.h"
#include "Net/UnrealNetwork.h"

UARDungeonSpellProgressionComponent::UARDungeonSpellProgressionComponent()
{
    PrimaryComponentTick.bCanEverTick = false;
    SetIsReplicatedByDefault(true);
}

void UARDungeonSpellProgressionComponent::BeginPlay()
{
    Super::BeginPlay();

    // Development convenience only. Production/default builds must leave this disabled.
    if (!bGrantAllConfiguredSpellsForTesting || !GetOwner() || !GetOwner()->HasAuthority())
    {
        return;
    }

    for (const TObjectPtr<UARDungeonSpellDefinition>& Spell : SpellDefinitions)
    {
        if (IsValid(Spell) && !Spell->SpellId.IsNone() && !UnlockedSpellIds.Contains(Spell->SpellId))
        {
            UnlockedSpellIds.AddUnique(Spell->SpellId);
            NotifyProgressionChanged(Spell->SpellId);
        }
    }
}

void UARDungeonSpellProgressionComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(UARDungeonSpellProgressionComponent, AvailableRunes);
    DOREPLIFETIME(UARDungeonSpellProgressionComponent, UnlockedSpellIds);
}

bool UARDungeonSpellProgressionComponent::IsSpellUnlocked(const FName SpellId) const
{
    return !SpellId.IsNone() && UnlockedSpellIds.Contains(SpellId);
}

bool UARDungeonSpellProgressionComponent::IsSpellUnlockedByPatternId(const FName PatternId) const
{
    const UARDungeonSpellDefinition* Spell = FindSpellDefinitionByPatternId(PatternId);
    return Spell && IsSpellUnlocked(Spell->SpellId);
}

TArray<FName> UARDungeonSpellProgressionComponent::GetUnlockedPatternIds() const
{
    TArray<FName> Result;
    for (const TObjectPtr<UARDungeonSpellDefinition>& Spell : SpellDefinitions)
    {
        if (IsValid(Spell) && !Spell->PatternId.IsNone() && IsSpellUnlocked(Spell->SpellId))
        {
            Result.AddUnique(Spell->PatternId);
        }
    }
    return Result;
}


UARDungeonSpellDefinition* UARDungeonSpellProgressionComponent::FindSpellDefinitionByPatternId(const FName PatternId) const
{
    if (PatternId.IsNone())
    {
        return nullptr;
    }

    UARDungeonSpellDefinition* Match = nullptr;
    for (const TObjectPtr<UARDungeonSpellDefinition>& Spell : SpellDefinitions)
    {
        if (!IsValid(Spell) || Spell->PatternId != PatternId)
        {
            continue;
        }

        // Ambiguous PatternIds are configuration errors; fail closed instead of picking one arbitrarily.
        if (Match)
        {
            UE_LOG(LogTemp, Error, TEXT("[Spell Progression] Duplicate PatternId '%s' in spell catalogue."), *PatternId.ToString());
            return nullptr;
        }
        Match = Spell;
    }

    return Match;
}

UARDungeonSpellDefinition* UARDungeonSpellProgressionComponent::FindSpellDefinitionById(const FName SpellId) const
{
    if (SpellId.IsNone())
    {
        return nullptr;
    }

    UARDungeonSpellDefinition* Match = nullptr;
    for (const TObjectPtr<UARDungeonSpellDefinition>& Spell : SpellDefinitions)
    {
        if (!IsValid(Spell) || Spell->SpellId != SpellId)
        {
            continue;
        }

        // SpellIds must be unique in a PlayerState's catalogue.
        if (Match)
        {
            UE_LOG(LogTemp, Error, TEXT("[Spell Progression] Duplicate SpellId '%s' in spell catalogue."), *SpellId.ToString());
            return nullptr;
        }
        Match = Spell;
    }

    return Match;
}

bool UARDungeonSpellProgressionComponent::IsDefinitionInCatalogue(const UARDungeonSpellDefinition* Spell) const
{
    if (!IsValid(Spell) || Spell->SpellId.IsNone())
    {
        return false;
    }

    // Require the exact configured asset, not a client-supplied arbitrary Data Asset.
    return SpellDefinitions.ContainsByPredicate([Spell](const TObjectPtr<UARDungeonSpellDefinition>& Entry)
    {
        return Entry.Get() == Spell;
    });
}

bool UARDungeonSpellProgressionComponent::CanUnlockSpell(const UARDungeonSpellDefinition* Spell) const
{
    if (!IsDefinitionInCatalogue(Spell) || IsSpellUnlocked(Spell->SpellId))
    {
        return false;
    }

    if (Spell->RuneUnlockCost < 1 || AvailableRunes < Spell->RuneUnlockCost)
    {
        return false;
    }

    return HasRequiredSchoolLevel(Spell);
}

bool UARDungeonSpellProgressionComponent::HasRequiredSchoolLevel(const UARDungeonSpellDefinition* Spell) const
{
    if (!IsValid(Spell))
    {
        return false;
    }

    // A zero requirement means that the spell has no school-level gate.
    if (Spell->RequiredSchoolLevel <= 0.0f)
    {
        return true;
    }

    if (!Spell->RequiredSchoolAttribute.IsValid())
    {
        UE_LOG(LogTemp, Error, TEXT("[Spell Progression] Spell '%s' has a school-level requirement but no RequiredSchoolAttribute."), *Spell->SpellId.ToString());
        return false;
    }

    const IAbilitySystemInterface* ASI = Cast<IAbilitySystemInterface>(GetOwner());
    const UAbilitySystemComponent* ASC = ASI ? ASI->GetAbilitySystemComponent() : nullptr;
    if (!ASC)
    {
        UE_LOG(LogTemp, Warning, TEXT("[Spell Progression] Cannot validate school level for '%s': PlayerState ASC not found."), *Spell->SpellId.ToString());
        return false;
    }

    const float CurrentSchoolLevel = ASC->GetNumericAttribute(Spell->RequiredSchoolAttribute);
    return CurrentSchoolLevel + KINDA_SMALL_NUMBER >= Spell->RequiredSchoolLevel;
}

bool UARDungeonSpellProgressionComponent::TryUnlockSpell(UARDungeonSpellDefinition* Spell)
{
    AActor* Owner = GetOwner();
    if (!IsValid(Owner) || !IsDefinitionInCatalogue(Spell))
    {
        return false;
    }

    if (!Owner->HasAuthority())
    {
        // PlayerState is owned by its PlayerController. The server resolves SpellId against its own catalogue.
        ServerTryUnlockSpell(Spell->SpellId);
        return false; // The final result arrives through OnSpellUnlockAttemptCompleted.
    }

    const bool bSucceeded = TryUnlockSpell_Authority(Spell);
    OnSpellUnlockAttemptCompleted.Broadcast(Spell->SpellId, bSucceeded);
    return bSucceeded;
}

bool UARDungeonSpellProgressionComponent::TryUnlockSpell_Authority(UARDungeonSpellDefinition* Spell)
{
    if (!GetOwner() || !GetOwner()->HasAuthority() || !IsDefinitionInCatalogue(Spell))
    {
        return false;
    }

    if (IsSpellUnlocked(Spell->SpellId))
    {
        return true; // Idempotent: an already unlocked spell never consumes another rune.
    }

    if (!CanUnlockSpell(Spell))
    {
        return false;
    }

    // Validate everything first, then consume the rune and persist the unlock as one server-side operation.
    AvailableRunes -= Spell->RuneUnlockCost;
    UnlockedSpellIds.AddUnique(Spell->SpellId);
    NotifyProgressionChanged(Spell->SpellId);
    return true;
}

void UARDungeonSpellProgressionComponent::AddRunes(const int32 Amount)
{
    // Inventory/chest rewards must call this on the server. Never accept a client-supplied rune balance.
    if (Amount <= 0 || !GetOwner() || !GetOwner()->HasAuthority())
    {
        return;
    }

    const int64 NewBalance = static_cast<int64>(AvailableRunes) + static_cast<int64>(Amount);
    AvailableRunes = static_cast<int32>(FMath::Clamp<int64>(NewBalance, 0, MAX_int32));
    NotifyProgressionChanged();
}

bool UARDungeonSpellProgressionComponent::GrantSpellForTesting(UARDungeonSpellDefinition* Spell)
{
    if (!bGrantAllConfiguredSpellsForTesting || !GetOwner() || !GetOwner()->HasAuthority() || !IsDefinitionInCatalogue(Spell))
    {
        return false;
    }

    if (UnlockedSpellIds.Contains(Spell->SpellId))
    {
        return true;
    }

    UnlockedSpellIds.AddUnique(Spell->SpellId);
    NotifyProgressionChanged(Spell->SpellId);
    return true;
}

void UARDungeonSpellProgressionComponent::ServerTryUnlockSpell_Implementation(const FName SpellId)
{
    UARDungeonSpellDefinition* Spell = FindSpellDefinitionById(SpellId);
    const bool bSucceeded = Spell && TryUnlockSpell_Authority(Spell);
    ClientNotifyUnlockAttemptResult(SpellId, bSucceeded);
}

void UARDungeonSpellProgressionComponent::ClientNotifyUnlockAttemptResult_Implementation(const FName SpellId, const bool bSucceeded)
{
    OnSpellUnlockAttemptCompleted.Broadcast(SpellId, bSucceeded);
}

void UARDungeonSpellProgressionComponent::OnRep_ProgressionChanged()
{
    OnProgressionChanged.Broadcast();
}

void UARDungeonSpellProgressionComponent::NotifyProgressionChanged(const FName UnlockedSpellId)
{
    OnProgressionChanged.Broadcast();
    if (!UnlockedSpellId.IsNone())
    {
        OnSpellUnlocked.Broadcast(UnlockedSpellId);
    }
}
