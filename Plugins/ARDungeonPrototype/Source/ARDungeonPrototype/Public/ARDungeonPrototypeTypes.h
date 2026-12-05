#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "GameplayTagContainer.h"
#include "AttributeSet.h"
#include "Abilities/GameplayAbility.h"
#include "ARDungeonPrototypeTypes.generated.h"

class AActor;

UENUM(BlueprintType)
enum class EARDungeonElement : uint8
{
    Fire,
    Water,
    Earth,
    Air
};

UENUM(BlueprintType)
enum class EARDungeonStatusType : uint8
{
    Burn,
    Poison,
    Bleed,
    Slow,
    Haste,
    Stun,
    Freeze,
    DamageBuff,
    DamageReduction,
    HealthRegeneration,
    ManaRegeneration
};

UENUM(BlueprintType)
enum class EARDungeonActionCategory : uint8
{
    Attack,
    Defense,
    Custom
};

UENUM(BlueprintType)
enum class EARDungeonTargetMode : uint8
{
    Self,
    EnemyBodyPart,
    AreaOfEffect,
    NoTarget
};

UENUM(BlueprintType)
enum class EARDungeonAttackDirection : uint8
{
    FromLeft,
    FromRight,
    Overhead
};

UENUM(BlueprintType)
enum class EARDungeonDodgeDirection : uint8
{
    Left,
    Right,
    Back
};

UENUM(BlueprintType)
enum class EARDungeonReactionResult : uint8
{
    Failed,
    Dodged,
    Parried
};

UENUM(BlueprintType)
enum class EARDungeonGridAction : uint8
{
    None,
    Forward,
    TurnLeft,
    TurnRight,
    TurnAround,
    Interact
};

USTRUCT(BlueprintType)
struct FARDungeonTimingWindow
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Timing", meta=(ClampMin="0.0", ClampMax="1.0"))
    float Start = 0.35f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Timing", meta=(ClampMin="0.0", ClampMax="1.0"))
    float End = 0.65f;

    bool Contains(const float NormalizedProgress) const
    {
        return NormalizedProgress >= Start && NormalizedProgress <= End;
    }
};

USTRUCT(BlueprintType)
struct FARDungeonAttackHitDefinition
{
    GENERATED_BODY()
    
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Attack")
    bool bRandomizeDirection = false;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Attack")
    EARDungeonAttackDirection Direction = EARDungeonAttackDirection::FromLeft;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Attack", meta=(ClampMin="0.0"))
    float Damage = 10.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Timing", meta=(ClampMin="0.01"))
    float TimingBarBaseDuration = 2.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Timing", meta=(ClampMin="0.01"))
    float SliderSpeed = 1.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Timing")
    FARDungeonTimingWindow DodgeWindow;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Timing")
    FARDungeonTimingWindow ParryWindow;

    FARDungeonAttackHitDefinition()
    {
        // Initial prototype defaults derived from the 2.0 s reference bar:
        // Dodge 0.75–1.50 s, Parry 0.90–1.20 s. All values remain editable per hit.
        DodgeWindow.Start = 0.375f;
        DodgeWindow.End = 0.75f;
        ParryWindow.Start = 0.45f;
        ParryWindow.End = 0.60f;
    }
};

USTRUCT(BlueprintType)
struct FARDungeonWeightByUse
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    int32 UseCount = 0;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, meta=(ClampMin="0.0"))
    float Weight = 1.0f;
};

USTRUCT(BlueprintType)
struct FARDungeonEnemyActionDefinition
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Action")
    FName ActionId = NAME_None;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Action")
    EARDungeonActionCategory Category = EARDungeonActionCategory::Attack;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Action")
    TSubclassOf<UGameplayAbility> AbilityClass;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Action")
    FGameplayTagQuery AvailabilityQuery;

    // Health gates complement GameplayTagQuery for common phase/low-health decisions.
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Conditions", meta=(ClampMin="0.0", ClampMax="1.0"))
    float MinHealthPercent = 0.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Conditions", meta=(ClampMin="0.0", ClampMax="1.0"))
    float MaxHealthPercent = 1.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Action", meta=(ClampMin="-1"))
    int32 MaxUsesPerTurn = -1;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Action")
    TArray<FARDungeonWeightByUse> WeightByUseCount;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Attack")
    TArray<FARDungeonAttackHitDefinition> HitSequence;
};


USTRUCT(BlueprintType)
struct FARDungeonEnemyActionOverride
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Encounter Override")
    FName ActionId = NAME_None;

    // Replaces the full hit sequence for this action on this encounter member only.
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Encounter Override")
    TArray<FARDungeonAttackHitDefinition> HitSequence;
};

USTRUCT(BlueprintType)
struct FARDungeonStatusInstance
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadOnly)
    EARDungeonStatusType Type = EARDungeonStatusType::Burn;

    // Strength of this individual application. Same-type applications are queued, never summed.
    UPROPERTY(BlueprintReadOnly)
    float Magnitude = 0.0f;

    // Used by regular status effects. Waiting instances do not lose duration.
    UPROPERTY(BlueprintReadOnly)
    int32 RemainingOwnerTurns = 0;

    // Stun is special: it consumes action slots rather than elapsed owner turns.
    UPROPERTY(BlueprintReadOnly)
    int32 RemainingStunActions = 0;

    UPROPERTY(BlueprintReadOnly)
    int64 ApplicationOrder = 0;
};


USTRUCT(BlueprintType)
struct FARDungeonWeakPointEntry
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    FGameplayTag BodyPartTag;

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    EARDungeonElement Element = EARDungeonElement::Fire;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, meta=(ClampMin="0.0"))
    float BonusPercent = 10.0f;
};

USTRUCT(BlueprintType)
struct FARDungeonEncounterMember
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    TObjectPtr<class UARDungeonEnemyDefinition> EnemyDefinition = nullptr;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, meta=(ClampMin="1", ClampMax="4"))
    int32 TargetOrder = 1;

    // Optional per-instance overrides. Matching ActionId entries replace that action's HitSequence only,
    // allowing the same enemy archetype to use different hit directions/damage/timing in each encounter.
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Encounter Overrides", meta=(ClampMin="-1"))
    int32 ActionsPerTurnOverride = -1;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Encounter Overrides")
    TArray<FARDungeonEnemyActionOverride> ActionOverrides;
};

USTRUCT(BlueprintType)
struct FARDungeonParryDamageEntry
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    EARDungeonElement Element = EARDungeonElement::Fire;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, meta=(ClampMin="0.0"))
    float BaseDamage = 10.0f;
};


USTRUCT(BlueprintType)
struct FARDungeonActionSelection
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadOnly)
    bool bIsValid = false;

    UPROPERTY(BlueprintReadOnly)
    bool bUsedFallback = false;

    UPROPERTY(BlueprintReadOnly)
    FName ActionId = NAME_None;

    UPROPERTY(BlueprintReadOnly)
    EARDungeonActionCategory Category = EARDungeonActionCategory::Attack;

    UPROPERTY(BlueprintReadOnly)
    TSubclassOf<UGameplayAbility> AbilityClass;

    UPROPERTY(BlueprintReadOnly)
    TArray<FARDungeonAttackHitDefinition> HitSequence;
};

UCLASS(BlueprintType)
class ARDUNGEONPROTOTYPE_API UARDungeonEnemyDefinition : public UPrimaryDataAsset
{
    GENERATED_BODY()
public:
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Enemy")
    FName EnemyId = NAME_None;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Enemy")
    TSubclassOf<AActor> EnemyActorClass;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Enemy", meta=(ClampMin="1"))
    int32 ActionsPerTurn = 1;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="AI")
    TMap<EARDungeonActionCategory, float> CategoryWeights;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="AI")
    TArray<FARDungeonEnemyActionDefinition> Actions;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="AI")
    FName DefaultBasicAttackActionId = TEXT("BasicAttack");

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="AI")
    TSubclassOf<UGameplayAbility> DefaultBasicAttackAbility;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Resistance")
    TMap<EARDungeonStatusType, float> StatusResistance;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Resistance")
    TMap<EARDungeonElement, float> ElementalResistance;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Weak Points")
    bool bEnableWeakPointSystem = true;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Weak Points")
    TArray<FARDungeonWeakPointEntry> WeakPoints;
};

UCLASS(BlueprintType)
class ARDUNGEONPROTOTYPE_API UARDungeonEncounterDefinition : public UPrimaryDataAsset
{
    GENERATED_BODY()
public:
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Encounter")
    FName EncounterId = NAME_None;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Encounter", meta=(TitleProperty="TargetOrder"))
    TArray<FARDungeonEncounterMember> Members;
};

UCLASS(BlueprintType)
class ARDUNGEONPROTOTYPE_API UARDungeonSpellDefinition : public UPrimaryDataAsset
{
    GENERATED_BODY()
public:
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Spell")
    FName SpellId = NAME_None;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Spell")
    FName PatternId = NAME_None;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Progression")
    FGameplayAttribute RequiredSchoolAttribute;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Progression", meta=(ClampMin="0.0"))
    float RequiredSchoolLevel = 0.0f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Progression", meta=(ClampMin="1"))
    int32 RuneUnlockCost = 1;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Spell")
    EARDungeonElement Element = EARDungeonElement::Fire;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Spell")
    EARDungeonTargetMode TargetMode = EARDungeonTargetMode::EnemyBodyPart;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Spell", meta=(ClampMin="0.0"))
    float ManaCost = 0.0f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Spell", meta=(ClampMin="0.0"))
    float BaseDamage = 0.0f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Targeting", meta=(ClampMin="1", ClampMax="4"))
    int32 MinTargets = 1;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Targeting", meta=(ClampMin="1", ClampMax="4"))
    int32 MaxTargets = 1;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Spell")
    TSubclassOf<UGameplayAbility> GameplayAbilityClass;
};

UCLASS(BlueprintType)
class ARDUNGEONPROTOTYPE_API UARDungeonParryDefinition : public UPrimaryDataAsset
{
    GENERATED_BODY()
public:
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Parry")
    FName PatternId = NAME_None;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Parry")
    EARDungeonElement Element = EARDungeonElement::Fire;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Parry", meta=(ClampMin="0.0"))
    float BaseDamage = 10.0f;
};
