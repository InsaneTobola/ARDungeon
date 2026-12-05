// Copyright Druid Mechanics


#include "Player/AuraPlayerState.h"
#include "AbilitySystem/AuraAbilitySystemComponent.h"
#include "AbilitySystem/AuraAttributeSet.h"
#include "ARDungeonSpellProgressionComponent.h"
#include "Data/LevelUpInfo.h"
#include "Net/UnrealNetwork.h"

AAuraPlayerState::AAuraPlayerState()
{
	AbilitySystemComponent = CreateDefaultSubobject<UAuraAbilitySystemComponent>("AbilitySystemComponent");
	AbilitySystemComponent->SetIsReplicated(true);
	AbilitySystemComponent->SetReplicationMode(EGameplayEffectReplicationMode::Mixed);
	
	AttributeSet = CreateDefaultSubobject<UAuraAttributeSet>("AttributeSet");
	SpellProgressionComponent = CreateDefaultSubobject<UARDungeonSpellProgressionComponent>("SpellProgressionComponent");
	
	NetUpdateFrequency = 100.f;
}

void AAuraPlayerState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	
	DOREPLIFETIME(AAuraPlayerState, XP);
	DOREPLIFETIME(AAuraPlayerState, Level);
	DOREPLIFETIME(AAuraPlayerState, AttributePoints);
	DOREPLIFETIME(AAuraPlayerState, SpellPoints);
}

UAbilitySystemComponent* AAuraPlayerState::GetAbilitySystemComponent() const
{
	return AbilitySystemComponent;
}

// ==========================================
// PROGRESSION - MUTATORS
// ==========================================

void AAuraPlayerState::AddToXP(int32 InXP)
{
	if (!HasAuthority() || InXP <= 0)
	{
		return;
	}

	XP += InXP;
	OnXPChangedDelegate.Broadcast(XP);
}

void AAuraPlayerState::AddToLevel(int32 InLevels)
{
	if (!HasAuthority() || InLevels <= 0)
	{
		return;
	}

	Level += InLevels;
	OnLevelChangedDelegate.Broadcast(Level);
}

void AAuraPlayerState::AddToAttributePoints(int32 InAttributePoints)
{
	if (!HasAuthority() || InAttributePoints == 0)
	{
		return;
	}

	const int32 NewAttributePoints = AttributePoints + InAttributePoints;

	if (NewAttributePoints < 0)
	{
		return;
	}

	AttributePoints = NewAttributePoints;

	OnAttributePointsChangedDelegate.Broadcast(AttributePoints);
}

void AAuraPlayerState::AddToSpellPoints(int32 InSpellPoints)
{
	if (!HasAuthority() || InSpellPoints == 0)
	{
		return;
	}

	const int32 NewSpellPoints = SpellPoints + InSpellPoints;

	if (NewSpellPoints < 0)
	{
		return;
	}

	SpellPoints = NewSpellPoints;

	OnSpellPointsChangedDelegate.Broadcast(SpellPoints);
}

// ==========================================
// PROGRESSION - REPLICATION CALLBACKS
// ==========================================

void AAuraPlayerState::OnRep_XP(int32 OldXP)
{
	OnXPChangedDelegate.Broadcast(XP);
}

void AAuraPlayerState::OnRep_Level(int32 OldLevel)
{
	OnLevelChangedDelegate.Broadcast(Level);
}

void AAuraPlayerState::OnRep_AttributePoints(int32 OldAttributePoints)
{
	OnAttributePointsChangedDelegate.Broadcast(AttributePoints);
}

void AAuraPlayerState::OnRep_SpellPoints(int32 OldSpellPoints)
{
	OnSpellPointsChangedDelegate.Broadcast(SpellPoints);
}
