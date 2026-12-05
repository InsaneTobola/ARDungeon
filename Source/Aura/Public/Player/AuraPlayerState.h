// Copyright Druid Mechanics

#pragma once

#include "CoreMinimal.h"
#include "AbilitySystemInterface.h"
#include "GameFramework/PlayerState.h"
#include "AuraPlayerState.generated.h"


DECLARE_MULTICAST_DELEGATE_OneParam(FOnPlayerStateIntChanged, int32);

class UAbilitySystemComponent;
class UAttributeSet;
class ULevelUpInfo;
class UARDungeonSpellProgressionComponent;
/**
 * 
 */
UCLASS()
class AURA_API AAuraPlayerState : public APlayerState, public IAbilitySystemInterface
{
	GENERATED_BODY()
	
public: 
	AAuraPlayerState();
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual UAbilitySystemComponent* GetAbilitySystemComponent() const override;
	UAttributeSet* GetAttributeSet() const { return AttributeSet; }
	
	FORCEINLINE int32 GetPlayerLevel() const { return Level; }
	
	// Progression Data

	FOnPlayerStateIntChanged OnXPChangedDelegate;
	FOnPlayerStateIntChanged OnLevelChangedDelegate;
	FOnPlayerStateIntChanged OnAttributePointsChangedDelegate;
	FOnPlayerStateIntChanged OnSpellPointsChangedDelegate;

	// Getters

	int32 GetXP() const { return XP; }

	int32 GetAttributePoints() const { return AttributePoints; }

	int32 GetSpellPoints() const { return SpellPoints; }

	ULevelUpInfo* GetLevelUpInfo() const { return LevelUpInfo; }
	UARDungeonSpellProgressionComponent* GetSpellProgressionComponent() const { return SpellProgressionComponent; }

	// Mutators

	void AddToXP(int32 InXP);

	void AddToLevel(int32 InLevels);

	void AddToAttributePoints(int32 InAttributePoints);

	void AddToSpellPoints(int32 InSpellPoints);
	
	UPROPERTY(EditDefaultsOnly, Category = "Level Up")
	TObjectPtr<ULevelUpInfo> LevelUpInfo;


protected:
	
	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UAbilitySystemComponent> AbilitySystemComponent;

	UPROPERTY()
	TObjectPtr<UAttributeSet> AttributeSet;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Progression", meta=(AllowPrivateAccess="true"))
	TObjectPtr<UARDungeonSpellProgressionComponent> SpellProgressionComponent;
	
private:

	// Experience

	UPROPERTY(VisibleAnywhere, ReplicatedUsing = OnRep_XP, Category = "Progression")
	int32 XP = 1;

	UFUNCTION()
	void OnRep_XP(int32 OldXP);

	// Level

	UPROPERTY(VisibleAnywhere, ReplicatedUsing = OnRep_Level, Category = "Progression")
	int32 Level = 1;

	UFUNCTION()
	void OnRep_Level(int32 OldLevel);

	// Attribute Points

	UPROPERTY(VisibleAnywhere, ReplicatedUsing = OnRep_AttributePoints, Category = "Progression")
	int32 AttributePoints = 0;

	UFUNCTION()
	void OnRep_AttributePoints(int32 OldAttributePoints);

	// Spell Points

	UPROPERTY(VisibleAnywhere, ReplicatedUsing = OnRep_SpellPoints, Category = "Progression")
	int32 SpellPoints = 1;

	UFUNCTION()
	void OnRep_SpellPoints(int32 OldSpellPoints);
};
