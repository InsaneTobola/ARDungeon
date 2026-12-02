#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "AttributeSet.h"
#include "ARDungeonPrototypeTypes.h"
#include "ARDungeonParticipantComponent.generated.h"

class UAbilitySystemComponent;
class UTexture2D;

UCLASS(ClassGroup=(ARDungeon), meta=(BlueprintSpawnableComponent))
class ARDUNGEONPROTOTYPE_API UARDungeonParticipantComponent : public UActorComponent
{
    GENERATED_BODY()
public:
    UARDungeonParticipantComponent();

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Participant")
    bool bIsPlayer = false;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat|Turn UI")
    TObjectPtr<UTexture2D> TurnPortrait = nullptr;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat|Turn UI")
    FText TurnDisplayName;
    
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Participant")
    bool bIsAlive = true;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Participant", meta=(ClampMin="1", ClampMax="4"))
    int32 TargetOrder = 1;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Prototype Fallback Stats")
    float FallbackSpeed = 10.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Prototype Fallback Stats")
    float FallbackHealth = 100.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Prototype Fallback Stats")
    float FallbackMaxHealth = 100.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Prototype Fallback Stats")
    float FallbackMana = 100.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Prototype Fallback Stats")
    float FallbackMaxMana = 100.0f;

    // Optional GAS attribute bindings. Set these to UAuraAttributeSet attributes in Blueprint.
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="GAS Adapter")
    FGameplayAttribute SpeedAttribute;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="GAS Adapter")
    FGameplayAttribute HealthAttribute;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="GAS Adapter")
    FGameplayAttribute MaxHealthAttribute;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="GAS Adapter")
    FGameplayAttribute ManaAttribute;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="GAS Adapter")
    FGameplayAttribute MaxManaAttribute;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="GAS Adapter")
    FGameplayAttribute FireResistanceAttribute;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="GAS Adapter")
    FGameplayAttribute WaterResistanceAttribute;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="GAS Adapter")
    FGameplayAttribute EarthResistanceAttribute;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="GAS Adapter")
    FGameplayAttribute AirResistanceAttribute;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="GAS Adapter")
    FGameplayAttribute BlockChanceAttribute;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Prototype Fallback Stats")
    float FallbackBlockChance = 0.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Prototype Fallback Stats")
    TMap<EARDungeonElement, float> FallbackElementalResistance;

    UFUNCTION(BlueprintPure, Category="ARDungeon|Participant")
    float GetSpeed() const;

    UFUNCTION(BlueprintPure, Category="ARDungeon|Participant")
    float GetHealth() const;

    UFUNCTION(BlueprintPure, Category="ARDungeon|Participant")
    float GetMaxHealth() const;

    UFUNCTION(BlueprintPure, Category="ARDungeon|Participant")
    float GetMana() const;

    UFUNCTION(BlueprintPure, Category="ARDungeon|Participant")
    float GetMaxMana() const;

    UFUNCTION(BlueprintCallable, Category="ARDungeon|Participant")
    bool SpendMana(float Amount);

    UFUNCTION(BlueprintCallable, Category="ARDungeon|Participant")
    void AddMana(float Amount);

    UFUNCTION(BlueprintCallable, Category="ARDungeon|Participant")
    void RestoreManaToMaximum();

    UFUNCTION(BlueprintCallable, Category="ARDungeon|Participant")
    void SetHealthValue(float NewValue);

    UFUNCTION(BlueprintCallable, Category="ARDungeon|Participant")
    void SetManaValue(float NewValue);

    UFUNCTION(BlueprintPure, Category="ARDungeon|Participant")
    float GetElementalResistance(EARDungeonElement Element) const;

    UFUNCTION(BlueprintCallable, Category="ARDungeon|Participant")
    void SetElementalResistance(EARDungeonElement Element, float ResistancePercent);

    UFUNCTION(BlueprintPure, Category="ARDungeon|Participant")
    float GetPassiveMissChance() const;

private:
    UAbilitySystemComponent* ResolveASC() const;
    float ReadAttribute(const FGameplayAttribute& Attribute, float Fallback) const;
    void ModifyAttributeBase(const FGameplayAttribute& Attribute, float NewValue, float& FallbackValue);
};
