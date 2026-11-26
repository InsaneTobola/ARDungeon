// Copyright Druid Mechanics

#include "UI/WidgetController/AttributeMenuWidgetController.h"
#include "AbilitySystem/AuraAttributeSet.h"
#include "AbilitySystem/AuraAbilitySystemComponent.h"
#include "Data/AttributeInfo.h"
#include "Player/AuraPlayerState.h"

void UAttributeMenuWidgetController::BindCallbacksToDependencies()
{
	UAuraAttributeSet* AS = CastChecked<UAuraAttributeSet>(AttributeSet);
	AAuraPlayerState* AuraPS = CastChecked<AAuraPlayerState>(PlayerState);
	AuraPS->OnAttributePointsChangedDelegate.AddUObject(this, &UAttributeMenuWidgetController::OnAttributePointsChanged);
	for (auto& Pair : AS->TagsToAttributes)
	{
		AbilitySystemComponent->GetGameplayAttributeValueChangeDelegate(Pair.Value()).AddLambda(
		[this, Pair](const FOnAttributeChangeData& Data)
			{
			BroadcastAttributeInfo(Pair.Key, Pair.Value());	
			}
		);
	}
}
void UAttributeMenuWidgetController::BroadcastInitialValues()
{
	UAuraAttributeSet* AS = CastChecked<UAuraAttributeSet>(AttributeSet);
	check(AttributeInfo)
	const AAuraPlayerState* AuraPS = CastChecked<AAuraPlayerState>(PlayerState);
	AttributePointsChangedDelegate.Broadcast(AuraPS->GetAttributePoints());
	for (auto& Pair:AS->TagsToAttributes)
	{
		BroadcastAttributeInfo(Pair.Key, Pair.Value());	
	}
}
void UAttributeMenuWidgetController::BroadcastAttributeInfo(const FGameplayTag& AttributeTag, const FGameplayAttribute& Attribute) const
{
	FAuraAttributeInfo Info = AttributeInfo->FindAttributeInfoForTag(AttributeTag);
	Info.AttributeValue = Attribute.GetNumericValue(AttributeSet);
	AttributeInfoDelegate.Broadcast(Info);
}
void UAttributeMenuWidgetController::OnAttributePointsChanged(int32 NewValue)
{
	AttributePointsChangedDelegate.Broadcast(NewValue);
}

void UAttributeMenuWidgetController::UpgradeAttribute(
	const FGameplayTag& AttributeTag)
{
	UAuraAbilitySystemComponent* AuraASC =
		Cast<UAuraAbilitySystemComponent>(AbilitySystemComponent);

	if (!AuraASC)
	{
		return;
	}

	AuraASC->UpgradeAttribute(AttributeTag);
}