// Copyright Druid Mechanics


#include "UI/WidgetController/OverlayWidgetController.h"

#include "Player/AuraPlayerState.h"
#include "Data/LevelUpInfo.h"

#include "AbilitySystem/AuraAbilitySystemComponent.h"
#include "AbilitySystem/AuraAttributeSet.h"

void UOverlayWidgetController::BroadcastInitialValues()
{
	const UAuraAttributeSet* AuraAttributeSet = CastChecked<UAuraAttributeSet>(AttributeSet);	
	const AAuraPlayerState* AuraPlayerState = CastChecked<AAuraPlayerState>(PlayerState);
	
	OnHealthChanged.Broadcast(AuraAttributeSet->GetHealth());
	OnMaxHealthChanged.Broadcast(AuraAttributeSet->GetMaxHealth());
	OnManaChanged.Broadcast(AuraAttributeSet->GetMana());
	OnMaxManaChanged.Broadcast(AuraAttributeSet->GetMaxMana());
	OnXPPercentChangedDelegate.Broadcast(GetXPPercent(AuraPlayerState->GetXP()));
	OnPlayerLevelChangedDelegate.Broadcast(AuraPlayerState->GetPlayerLevel());
	
}

void UOverlayWidgetController::BindCallbacksToDependencies()
{
	const UAuraAttributeSet* AuraAttributeSet = CastChecked<UAuraAttributeSet>(AttributeSet);
	AAuraPlayerState* AuraPlayerState = CastChecked<AAuraPlayerState>(PlayerState);
	
	AuraPlayerState->OnXPChangedDelegate.AddUObject(this,&UOverlayWidgetController::OnXPChanged);
	AuraPlayerState->OnLevelChangedDelegate.AddUObject(this,&UOverlayWidgetController::OnPlayerLevelChanged);
	
	AbilitySystemComponent->GetGameplayAttributeValueChangeDelegate(AuraAttributeSet->GetHealthAttribute()).AddLambda(
	[this](const FOnAttributeChangeData& Data)
		{
			OnHealthChanged.Broadcast(Data.NewValue);
		}	
	);
	
	AbilitySystemComponent->GetGameplayAttributeValueChangeDelegate(AuraAttributeSet->GetMaxHealthAttribute()).AddLambda(
	[this](const FOnAttributeChangeData& Data)
		{
			OnMaxHealthChanged.Broadcast(Data.NewValue);
		}	
	);
	
	
	AbilitySystemComponent->GetGameplayAttributeValueChangeDelegate(AuraAttributeSet->GetManaAttribute()).AddLambda(
	[this](const FOnAttributeChangeData& Data)
		{
			OnManaChanged.Broadcast(Data.NewValue);
		}	
	);
	
	AbilitySystemComponent->GetGameplayAttributeValueChangeDelegate(AuraAttributeSet->GetMaxManaAttribute()).AddLambda(
	[this](const FOnAttributeChangeData& Data)
		{
			OnMaxManaChanged.Broadcast(Data.NewValue);
		}	
	);
	
	
	Cast<UAuraAbilitySystemComponent>(AbilitySystemComponent)->EffectAssetTags.AddLambda(
	[this](const FGameplayTagContainer& AssetTags)
		{
		for (const  FGameplayTag& Tag: AssetTags)
			{
				// A.1 .MatchesTag("A") wil return True, "A".MatchesTag("A.1") will return False
				FGameplayTag MessageTag = FGameplayTag::RequestGameplayTag(FName("Message"));
				if (Tag.MatchesTag(MessageTag))
				{
					const FUIWidgetRow* Row = GetDataTableRowByTag<FUIWidgetRow>(MessageWidgetDataTable, Tag);
					MessageWidgetRowDelegate.Broadcast(*Row);
				}
			}
		}	
	);
}
float UOverlayWidgetController::GetXPPercent(int32 CurrentXP) const
{
	const AAuraPlayerState* AuraPlayerState =
		Cast<AAuraPlayerState>(PlayerState);

	if (!AuraPlayerState)
	{
		return 0.f;
	}

	const ULevelUpInfo* LevelUpInfo =
		AuraPlayerState->GetLevelUpInfo();

	if (!LevelUpInfo)
	{
		return 0.f;
	}

	const TArray<FAuraLevelUpInfo>& LevelInfo =
		LevelUpInfo->LevelUpInformation;

	if (LevelInfo.Num() < 2)
	{
		return 0.f;
	}

	const int32 CurrentLevel =
		AuraPlayerState->GetPlayerLevel();

	const int32 MaxLevel = LevelInfo.Num() - 1;

	if (CurrentLevel <= 0)
	{
		return 0.f;
	}

	if (CurrentLevel >= MaxLevel)
	{
		return 1.f;
	}

	const int32 PreviousLevelXP =
		LevelInfo[CurrentLevel - 1].LevelUpRequirement;

	const int32 NextLevelXP =
		LevelInfo[CurrentLevel].LevelUpRequirement;

	const int32 XPNeeded =
		NextLevelXP - PreviousLevelXP;

	if (XPNeeded <= 0)
	{
		return 0.f;
	}

	const int32 XPProgress =
		CurrentXP - PreviousLevelXP;

	return FMath::Clamp(
		static_cast<float>(XPProgress) / static_cast<float>(XPNeeded),
		0.f,
		1.f
	);
}

void UOverlayWidgetController::OnXPChanged(int32 NewXP)
{
	OnXPPercentChangedDelegate.Broadcast(
		GetXPPercent(NewXP)
	);
}

void UOverlayWidgetController::OnPlayerLevelChanged(int32 NewLevel)
{
	OnPlayerLevelChangedDelegate.Broadcast(NewLevel);
}



