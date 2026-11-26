// Copyright Druid Mechanics

#include "Data/AttributeInfo.h"

namespace
{
	void ApplyARDungeonAttributePresentation(FAuraAttributeInfo& Info)
	{
		const FString Tag = Info.AttributeTag.ToString();

		// Primary Attributes (Fire/Water/Earth/Air tags remain stable for GAS).
		if (Tag == TEXT("Attributes.Primary.Vitality"))
		{
			Info.AttributeName = FText::FromString(TEXT("Vitality"));
			Info.AttributeDescription = FText::FromString(TEXT("Increases Max HP, reduces all incoming damage and contributes to every elemental resistance."));
		}
		else if (Tag == TEXT("Attributes.Primary.Mind"))
		{
			Info.AttributeName = FText::FromString(TEXT("Mind"));
			Info.AttributeDescription = FText::FromString(TEXT("Increases Max Mana and all outgoing damage."));
		}
		else if (Tag == TEXT("Attributes.Primary.Fire"))
		{
			Info.AttributeName = FText::FromString(TEXT("Pyromancy"));
			Info.AttributeDescription = FText::FromString(TEXT("Increases Fire damage, Pyro Resistance and Critical Damage."));
		}
		else if (Tag == TEXT("Attributes.Primary.Water"))
		{
			Info.AttributeName = FText::FromString(TEXT("Hydromancy"));
			Info.AttributeDescription = FText::FromString(TEXT("Increases Water damage, Hydro Resistance, Critical Chance and Max Mana."));
		}
		else if (Tag == TEXT("Attributes.Primary.Earth"))
		{
			Info.AttributeName = FText::FromString(TEXT("Geomancy"));
			Info.AttributeDescription = FText::FromString(TEXT("Increases Earth damage, Geo Resistance, Armor, Armor Penetration and Max HP."));
		}
		else if (Tag == TEXT("Attributes.Primary.Air"))
		{
			Info.AttributeName = FText::FromString(TEXT("Aeromancy"));
			Info.AttributeDescription = FText::FromString(TEXT("Increases Air damage, Aero Resistance, Initiative Speed and Block Chance."));
		}

		// The exact twelve visible Secondary Attributes.
		else if (Tag == TEXT("Attributes.Secondary.MaxHealth"))
		{
			Info.AttributeName = FText::FromString(TEXT("Max HP"));
			Info.AttributeDescription = FText::FromString(TEXT("Increased by Vitality and Geomancy."));
		}
		else if (Tag == TEXT("Attributes.Secondary.MaxMana"))
		{
			Info.AttributeName = FText::FromString(TEXT("Max Mana"));
			Info.AttributeDescription = FText::FromString(TEXT("Increased by Mind and Hydromancy."));
		}
		else if (Tag == TEXT("Attributes.Secondary.ArmorPenetration"))
		{
			Info.AttributeName = FText::FromString(TEXT("Armor Penetration"));
			Info.AttributeDescription = FText::FromString(TEXT("Increased by Geomancy."));
		}
		else if (Tag == TEXT("Attributes.Secondary.CriticalHitChance"))
		{
			Info.AttributeName = FText::FromString(TEXT("Critical Chance"));
			Info.AttributeDescription = FText::FromString(TEXT("Increased by Hydromancy."));
		}
		else if (Tag == TEXT("Attributes.Secondary.CriticalHitDamage"))
		{
			Info.AttributeName = FText::FromString(TEXT("Critical Damage"));
			Info.AttributeDescription = FText::FromString(TEXT("Increased by Pyromancy."));
		}
		else if (Tag == TEXT("Attributes.Secondary.Armor"))
		{
			Info.AttributeName = FText::FromString(TEXT("Armor"));
			Info.AttributeDescription = FText::FromString(TEXT("Increased by Geomancy."));
		}
		else if (Tag == TEXT("Attributes.Secondary.Speed"))
		{
			Info.AttributeName = FText::FromString(TEXT("Speed"));
			Info.AttributeDescription = FText::FromString(TEXT("Initiative Speed; increased by Aeromancy. Does not change exploration movement speed."));
		}
		else if (Tag == TEXT("Attributes.Secondary.BlockChance"))
		{
			Info.AttributeName = FText::FromString(TEXT("Block Chance"));
			Info.AttributeDescription = FText::FromString(TEXT("Increased by Aeromancy."));
		}
		else if (Tag == TEXT("Resistance.Fire"))
		{
			Info.AttributeName = FText::FromString(TEXT("Pyro Resistance"));
			Info.AttributeDescription = FText::FromString(TEXT("Reduces incoming Fire damage; increased by Vitality and Pyromancy."));
		}
		else if (Tag == TEXT("Resistance.Water"))
		{
			Info.AttributeName = FText::FromString(TEXT("Hydro Resistance"));
			Info.AttributeDescription = FText::FromString(TEXT("Reduces incoming Water damage; increased by Vitality and Hydromancy."));
		}
		else if (Tag == TEXT("Resistance.Earth"))
		{
			Info.AttributeName = FText::FromString(TEXT("Geo Resistance"));
			Info.AttributeDescription = FText::FromString(TEXT("Reduces incoming Earth damage; increased by Vitality and Geomancy."));
		}
		else if (Tag == TEXT("Resistance.Air"))
		{
			Info.AttributeName = FText::FromString(TEXT("Aero Resistance"));
			Info.AttributeDescription = FText::FromString(TEXT("Reduces incoming Air damage; increased by Vitality and Aeromancy."));
		}
	}
}

FAuraAttributeInfo UAttributeInfo::FindAttributeInfoForTag(const FGameplayTag& AttributeTag, bool bLogNotFound) const
{
	for (FAuraAttributeInfo Info : AttributeInformation)
	{
		if (Info.AttributeTag.MatchesTagExact(AttributeTag))
		{
			ApplyARDungeonAttributePresentation(Info);
			return Info;
		}
	}

	if (bLogNotFound)
	{
		UE_LOG(LogTemp, Error, TEXT("Cant find Info for Attribute Tag [%s] on AttributeInfo[%s]."), *AttributeTag.ToString(), *GetNameSafe(this));
	}

	// Provide a canonical fallback so newly added native tags are still
	// renderable before the Data Asset array is cleaned up in the UE asset pass.
	FAuraAttributeInfo FallbackInfo;
	FallbackInfo.AttributeTag = AttributeTag;
	ApplyARDungeonAttributePresentation(FallbackInfo);
	return FallbackInfo;
}
