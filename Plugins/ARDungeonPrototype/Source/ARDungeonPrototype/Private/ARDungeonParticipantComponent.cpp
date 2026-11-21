#include "ARDungeonParticipantComponent.h"

#include "GameFramework/Actor.h"

#include "AbilitySystemInterface.h"
#include "AbilitySystemComponent.h"

UARDungeonParticipantComponent::UARDungeonParticipantComponent()
{
    PrimaryComponentTick.bCanEverTick = false;
}

UAbilitySystemComponent* UARDungeonParticipantComponent::ResolveASC() const
{
    const AActor* Owner = GetOwner();
    if (!Owner) return nullptr;
    const IAbilitySystemInterface* ASI = Cast<IAbilitySystemInterface>(Owner);
    return ASI ? ASI->GetAbilitySystemComponent() : nullptr;
}

float UARDungeonParticipantComponent::ReadAttribute(const FGameplayAttribute& Attribute, const float Fallback) const
{
    if (UAbilitySystemComponent* ASC = ResolveASC(); ASC && Attribute.IsValid())
    {
        return ASC->GetNumericAttribute(Attribute);
    }
    return Fallback;
}

void UARDungeonParticipantComponent::ModifyAttributeBase(const FGameplayAttribute& Attribute, const float NewValue, float& FallbackValue)
{
    if (UAbilitySystemComponent* ASC = ResolveASC(); ASC && Attribute.IsValid())
    {
        ASC->SetNumericAttributeBase(Attribute, NewValue);
    }
    else
    {
        FallbackValue = NewValue;
    }
}

float UARDungeonParticipantComponent::GetSpeed() const { return ReadAttribute(SpeedAttribute, FallbackSpeed); }
float UARDungeonParticipantComponent::GetHealth() const { return ReadAttribute(HealthAttribute, FallbackHealth); }
float UARDungeonParticipantComponent::GetMaxHealth() const { return ReadAttribute(MaxHealthAttribute, FallbackMaxHealth); }
float UARDungeonParticipantComponent::GetMana() const { return ReadAttribute(ManaAttribute, FallbackMana); }
float UARDungeonParticipantComponent::GetMaxMana() const { return ReadAttribute(MaxManaAttribute, FallbackMaxMana); }

bool UARDungeonParticipantComponent::SpendMana(const float Amount)
{
    if (Amount < 0.0f || GetMana() + KINDA_SMALL_NUMBER < Amount) return false;
    const float NewMana = FMath::Clamp(GetMana() - Amount, 0.0f, GetMaxMana());
    ModifyAttributeBase(ManaAttribute, NewMana, FallbackMana);
    return true;
}

void UARDungeonParticipantComponent::AddMana(const float Amount)
{
    const float NewMana = FMath::Clamp(GetMana() + Amount, 0.0f, GetMaxMana());
    ModifyAttributeBase(ManaAttribute, NewMana, FallbackMana);
}

void UARDungeonParticipantComponent::RestoreManaToMaximum()
{
    ModifyAttributeBase(ManaAttribute, GetMaxMana(), FallbackMana);
}

void UARDungeonParticipantComponent::SetHealthValue(const float NewValue)
{
    const float Clamped = FMath::Clamp(NewValue, 0.0f, GetMaxHealth());
    ModifyAttributeBase(HealthAttribute, Clamped, FallbackHealth);
    bIsAlive = Clamped > 0.0f;
}

void UARDungeonParticipantComponent::SetManaValue(const float NewValue)
{
    const float Clamped = FMath::Clamp(NewValue, 0.0f, GetMaxMana());
    ModifyAttributeBase(ManaAttribute, Clamped, FallbackMana);
}

float UARDungeonParticipantComponent::GetElementalResistance(const EARDungeonElement Element) const
{
    const FGameplayAttribute* Attribute = nullptr;
    switch (Element)
    {
    case EARDungeonElement::Fire: Attribute = &FireResistanceAttribute; break;
    case EARDungeonElement::Water: Attribute = &WaterResistanceAttribute; break;
    case EARDungeonElement::Earth: Attribute = &EarthResistanceAttribute; break;
    case EARDungeonElement::Air: Attribute = &AirResistanceAttribute; break;
    default: break;
    }
    if (Attribute && Attribute->IsValid())
    {
        if (UAbilitySystemComponent* ASC = ResolveASC())
        {
            return FMath::Clamp(ASC->GetNumericAttribute(*Attribute), 0.0f, 100.0f);
        }
    }
    return FMath::Clamp(FallbackElementalResistance.FindRef(Element), 0.0f, 100.0f);
}

void UARDungeonParticipantComponent::SetElementalResistance(const EARDungeonElement Element, const float ResistancePercent)
{
    const float Clamped = FMath::Clamp(ResistancePercent, 0.0f, 100.0f);
    FGameplayAttribute Attribute;
    switch (Element)
    {
    case EARDungeonElement::Fire: Attribute = FireResistanceAttribute; break;
    case EARDungeonElement::Water: Attribute = WaterResistanceAttribute; break;
    case EARDungeonElement::Earth: Attribute = EarthResistanceAttribute; break;
    case EARDungeonElement::Air: Attribute = AirResistanceAttribute; break;
    default: break;
    }
    if (Attribute.IsValid() && ResolveASC())
    {
        float IgnoredFallback = 0.0f;
        ModifyAttributeBase(Attribute, Clamped, IgnoredFallback);
    }
    else
    {
        FallbackElementalResistance.Add(Element, Clamped);
    }
}

float UARDungeonParticipantComponent::GetPassiveMissChance() const
{
    return FMath::Clamp(ReadAttribute(BlockChanceAttribute, FallbackBlockChance), 0.0f, 100.0f);
}
