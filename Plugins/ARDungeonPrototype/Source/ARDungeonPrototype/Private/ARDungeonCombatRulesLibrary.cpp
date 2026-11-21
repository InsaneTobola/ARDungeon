#include "ARDungeonCombatRulesLibrary.h"

#include "GameFramework/Actor.h"
#include "ARDungeonParticipantComponent.h"

EARDungeonDodgeDirection UARDungeonCombatRulesLibrary::GetRequiredDodgeDirection(const EARDungeonAttackDirection AttackDirection)
{
    switch (AttackDirection)
    {
    case EARDungeonAttackDirection::FromLeft:  return EARDungeonDodgeDirection::Right;
    case EARDungeonAttackDirection::FromRight: return EARDungeonDodgeDirection::Left;
    case EARDungeonAttackDirection::Overhead:  return EARDungeonDodgeDirection::Back;
    default:                                   return EARDungeonDodgeDirection::Back;
    }
}

EARDungeonReactionResult UARDungeonCombatRulesLibrary::ResolveDodge(
    const FARDungeonAttackHitDefinition& Hit,
    const EARDungeonDodgeDirection InputDirection,
    const float NormalizedProgress)
{
    const bool bCorrectDirection = InputDirection == GetRequiredDodgeDirection(Hit.Direction);
    return bCorrectDirection && Hit.DodgeWindow.Contains(NormalizedProgress)
        ? EARDungeonReactionResult::Dodged
        : EARDungeonReactionResult::Failed;
}

EARDungeonReactionResult UARDungeonCombatRulesLibrary::ResolveParry(
    const FARDungeonAttackHitDefinition& Hit,
    const float NormalizedProgress)
{
    return Hit.ParryWindow.Contains(NormalizedProgress)
        ? EARDungeonReactionResult::Parried
        : EARDungeonReactionResult::Failed;
}

TArray<int32> UARDungeonCombatRulesLibrary::BuildAoETargetOrders(
    const int32 HoveredTargetOrder,
    const int32 ConfiguredSlotCount,
    const int32 MaxTargets,
    const int32 MinTargets,
    const TArray<int32>& LivingTargetOrders)
{
    TArray<int32> CandidateOrders;
    if (ConfiguredSlotCount <= 0 || MaxTargets <= 0) return CandidateOrders;

    if (MaxTargets == 1 || ConfiguredSlotCount == 1)
    {
        CandidateOrders.Add(HoveredTargetOrder);
    }
    else if (ConfiguredSlotCount == 2)
    {
        CandidateOrders = {1, 2};
    }
    else if (ConfiguredSlotCount == 3)
    {
        CandidateOrders = HoveredTargetOrder <= 1 ? TArray<int32>{1, 2} : TArray<int32>{2, 3};
    }
    else
    {
        if (HoveredTargetOrder <= 1) CandidateOrders = {1, 2};
        else if (HoveredTargetOrder == 2) CandidateOrders = {2, 3};
        else CandidateOrders = {3, 4};
    }

    TArray<int32> Result;
    for (const int32 Order : CandidateOrders)
    {
        if (LivingTargetOrders.Contains(Order) && !Result.Contains(Order) && Result.Num() < MaxTargets)
        {
            Result.Add(Order);
        }
    }

    return Result.Num() >= MinTargets ? Result : TArray<int32>();
}

float UARDungeonCombatRulesLibrary::CalculateElementalDamage(
    const float BaseDamage,
    const float ElementalResistancePercent,
    const bool bApplyWeakPoint,
    const float WeakPointBonusPercent)
{
    const float Resistance = FMath::Clamp(ElementalResistancePercent, 0.0f, 100.0f);
    const float AfterResistance = FMath::Max(0.0f, BaseDamage) * (100.0f - Resistance) / 100.0f;
    // The confirmed ordering is elemental resistance first, then the optional weak-point bonus.
    return bApplyWeakPoint
        ? AfterResistance * (1.0f + FMath::Max(0.0f, WeakPointBonusPercent) / 100.0f)
        : AfterResistance;
}

float UARDungeonCombatRulesLibrary::CalculateElementalDamageForActor(
    AActor* Target,
    const EARDungeonElement Element,
    const float BaseDamage,
    const bool bApplyWeakPoint,
    const float WeakPointBonusPercent)
{
    float Resistance = 0.0f;
    if (IsValid(Target))
    {
        if (const UARDungeonParticipantComponent* Participant = Target->FindComponentByClass<UARDungeonParticipantComponent>())
        {
            Resistance = Participant->GetElementalResistance(Element);
        }
    }
    return CalculateElementalDamage(BaseDamage, Resistance, bApplyWeakPoint, WeakPointBonusPercent);
}

bool UARDungeonCombatRulesLibrary::RollPassiveMiss(const float BlockChancePercent)
{
    const float Chance = FMath::Clamp(BlockChancePercent, 0.0f, 100.0f);
    if (Chance <= 0.0f) return false;
    if (Chance >= 100.0f) return true;
    return FMath::FRandRange(0.0f, 100.0f) < Chance;
}


bool UARDungeonCombatRulesLibrary::RollPassiveMissForActor(AActor* Target)
{
    if (!IsValid(Target)) return false;
    if (const UARDungeonParticipantComponent* Participant = Target->FindComponentByClass<UARDungeonParticipantComponent>())
    {
        return RollPassiveMiss(Participant->GetPassiveMissChance());
    }
    return false;
}

bool UARDungeonCombatRulesLibrary::AreTimingWindowsValid(const FARDungeonAttackHitDefinition& Hit)
{
    const bool bDodgeValid = Hit.DodgeWindow.Start >= 0.0f && Hit.DodgeWindow.End <= 1.0f && Hit.DodgeWindow.Start < Hit.DodgeWindow.End;
    const bool bParryValid = Hit.ParryWindow.Start >= Hit.DodgeWindow.Start &&
        Hit.ParryWindow.End <= Hit.DodgeWindow.End &&
        Hit.ParryWindow.Start < Hit.ParryWindow.End;
    return bDodgeValid && bParryValid && Hit.SliderSpeed > 0.0f && Hit.TimingBarBaseDuration > 0.0f;
}


bool UARDungeonCombatRulesLibrary::CanAffordSpell(AActor* Caster, const UARDungeonSpellDefinition* Spell)
{
    if (!IsValid(Caster) || !Spell) return false;
    const UARDungeonParticipantComponent* Participant = Caster->FindComponentByClass<UARDungeonParticipantComponent>();
    return Participant && Participant->GetMana() + KINDA_SMALL_NUMBER >= FMath::Max(0.0f, Spell->ManaCost);
}

bool UARDungeonCombatRulesLibrary::CommitSpellManaCost(AActor* Caster, const UARDungeonSpellDefinition* Spell, const bool bFreeCounter)
{
    if (!IsValid(Caster)) return false;
    UARDungeonParticipantComponent* Participant = Caster->FindComponentByClass<UARDungeonParticipantComponent>();
    if (!Participant) return false;
    if (bFreeCounter) return true;
    if (!Spell) return false;
    return Participant->SpendMana(FMath::Max(0.0f, Spell->ManaCost));
}
