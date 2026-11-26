// Copyright Druid Mechanics


#include "AbilitySystem/AuraAbilitySystemComponent.h"
#include "AbilitySystem/AuraAttributeSet.h"
#include "Interaction/PlayerInterface.h"
#include "AuraGameplayTags.h"
#include "AbilitySystem/Abilities/AuraGameplayAbility.h"

void UAuraAbilitySystemComponent::AbilityActorInfoSet()
{
	OnGameplayEffectAppliedDelegateToSelf.AddUObject(this, &UAuraAbilitySystemComponent::ClientEffectApplied);
}

void UAuraAbilitySystemComponent::AddCharacterAbilities(const TArray<TSubclassOf<UGameplayAbility>>& StartupAbilities)
{
	for (const TSubclassOf<UGameplayAbility> AbilityClass : StartupAbilities)
	{
		FGameplayAbilitySpec AbilitySpec = FGameplayAbilitySpec(AbilityClass, 1);
		if (const UAuraGameplayAbility* AuraAbility = Cast<UAuraGameplayAbility>(AbilitySpec.Ability))
		{
			AbilitySpec.DynamicAbilityTags.AddTag(AuraAbility->StartupInputTag);
			GiveAbility(AbilitySpec);
		}
	}
}

void UAuraAbilitySystemComponent::AbilityInputTagHeld(const FGameplayTag& InputTag)
{
	if (!InputTag.IsValid()) return;
	
	for (FGameplayAbilitySpec& AbilitySpec : GetActivatableAbilities())
	{
		if (AbilitySpec.DynamicAbilityTags.HasTagExact(InputTag))
		{
			AbilitySpecInputPressed(AbilitySpec);
			if (!AbilitySpec.IsActive())
			{
				TryActivateAbility(AbilitySpec.Handle);
			}
		}
	}
}

void UAuraAbilitySystemComponent::AbilityInputTagReleased(const FGameplayTag& InputTag)
{
	if (!InputTag.IsValid()) return;
	
	for (FGameplayAbilitySpec& AbilitySpec : GetActivatableAbilities())
	{
		if (AbilitySpec.DynamicAbilityTags.HasTagExact(InputTag))
		{
			AbilitySpecInputReleased(AbilitySpec);
		}
	}
}

void UAuraAbilitySystemComponent::UpgradeAttribute(
	const FGameplayTag& AttributeTag)
{
	AActor* UpgradeTargetActor = GetAvatarActor();

	if (!IsValid(UpgradeTargetActor) ||
		!UpgradeTargetActor->Implements<UPlayerInterface>())
	{
		return;
	}

	const int32 AvailablePoints =
		IPlayerInterface::Execute_GetAttributePoints(UpgradeTargetActor);

	if (AvailablePoints <= 0)
	{
		return;
	}

	ServerUpgradeAttribute(AttributeTag);
}

void UAuraAbilitySystemComponent::ServerUpgradeAttribute_Implementation(
	const FGameplayTag& AttributeTag)
{
	AActor* UpgradeTargetActor = GetAvatarActor();

	if (!GetOwner() || !GetOwner()->HasAuthority() ||
		!IsValid(UpgradeTargetActor) ||
		!UpgradeTargetActor->Implements<UPlayerInterface>())
	{
		return;
	}

	if (IPlayerInterface::Execute_GetAttributePoints(UpgradeTargetActor) <= 0)
	{
		return;
	}

	const FAuraGameplayTags& GameplayTags = FAuraGameplayTags::Get();

	FGameplayAttribute Attribute;

	if (AttributeTag.MatchesTagExact(GameplayTags.Attributes_Primary_Vitality))
	{
		Attribute = UAuraAttributeSet::GetVitalityAttribute();
	}
	else if (AttributeTag.MatchesTagExact(GameplayTags.Attributes_Primary_Mind))
	{
		Attribute = UAuraAttributeSet::GetMindAttribute();
	}
	else if (AttributeTag.MatchesTagExact(GameplayTags.Attributes_Primary_Fire))
	{
		Attribute = UAuraAttributeSet::GetFireAttribute();
	}
	else if (AttributeTag.MatchesTagExact(GameplayTags.Attributes_Primary_Water))
	{
		Attribute = UAuraAttributeSet::GetWaterAttribute();
	}
	else if (AttributeTag.MatchesTagExact(GameplayTags.Attributes_Primary_Earth))
	{
		Attribute = UAuraAttributeSet::GetEarthAttribute();
	}
	else if (AttributeTag.MatchesTagExact(GameplayTags.Attributes_Primary_Air))
	{
		Attribute = UAuraAttributeSet::GetAirAttribute();
	}
	else
	{
		UE_LOG(
			LogTemp,
			Warning,
			TEXT("UpgradeAttribute: Unsupported attribute tag: %s"),
			*AttributeTag.ToString()
		);

		return;
	}

	const float CurrentValue = GetNumericAttribute(Attribute);

	SetNumericAttributeBase(Attribute, CurrentValue + 1.f);

	IPlayerInterface::Execute_AddToAttributePoints(
		UpgradeTargetActor,
		-1
	);

	UE_LOG(
		LogTemp,
		Log,
		TEXT("Attribute upgraded: %s | New Value: %.0f"),
		*AttributeTag.ToString(),
		CurrentValue + 1.f
	);
}


void UAuraAbilitySystemComponent::ClientEffectApplied_Implementation(UAbilitySystemComponent* AbilitySystemComponent,
                                                                     const FGameplayEffectSpec& EffectSpec, FActiveGameplayEffectHandle ActiveEffectHandle)
{
	FGameplayTagContainer TagContainer;
	EffectSpec.GetAllAssetTags(TagContainer);
	
	EffectAssetTags.Broadcast(TagContainer);
}
