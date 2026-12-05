// Copyright Druid Mechanics

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "GameplayTagContainer.h"
#include "AuraPlayerController.generated.h"

class UARDungeonActiveDefenseComponent;
class UARDungeonCombatManagerComponent;
class UAuraMagicDrawingWidget;
class UInputMappingContext;
class UInputAction;
class UDamageTextComponent;
class IEnemyInterface;
class UAuraInputConfig;
class UAuraAbilitySystemComponent;
class USplineComponent;
class UAuraMagicComponent;
class SUAuraMagicDrawingWidget;


enum class EARDungeonGridAction : uint8;

struct FInputActionValue;
/**
 * 
 */
UCLASS()
class AURA_API AAuraPlayerController : public APlayerController
{
	GENERATED_BODY()
public:
	AAuraPlayerController();
	virtual void PlayerTick(float DeltaTime) override;

	UAuraMagicComponent* GetMagicComponent() const;
	void MagicInputPressed(FGameplayTag InputTag);
	void HandleMagicInput(const FGameplayTag& InputTag);
	
	UFUNCTION(Client, Reliable)
	void ShowDamageNumber(float DamageAmount, ACharacter* TargetCharacter, bool bBlockedHit, bool bCriticalHit);
	void StartMagicDrawingMode();
	void StopMagicDrawingMode();
	void ConfirmMagicDrawingMode();
	void CancelParryDrawingMode();
	
protected:
	virtual void BeginPlay() override;
	virtual void SetupInputComponent() override;

private:
	UPROPERTY(EditAnywhere, Category="Input")
	TObjectPtr<UInputMappingContext> AuraContext;

	// ARDungeon Grid Input
	UPROPERTY(EditDefaultsOnly, Category = "Input|Grid")
	TObjectPtr<UInputAction> GridForwardAction;

	UPROPERTY(EditDefaultsOnly, Category = "Input|Grid")
	TObjectPtr<UInputAction> GridTurnLeftAction;

	UPROPERTY(EditDefaultsOnly, Category = "Input|Grid")
	TObjectPtr<UInputAction> GridTurnRightAction;

	UPROPERTY(EditDefaultsOnly, Category = "Input|Grid")
	TObjectPtr<UInputAction> GridTurnAroundAction;

	UPROPERTY(EditDefaultsOnly, Category = "Input|Grid")
	TObjectPtr<UInputAction> GridInteractAction;

	// ARDungeon Grid Input Functions
	void SubmitGridAction(EARDungeonGridAction Action);

	void GridForwardPressed();
	void GridTurnLeftPressed();
	void GridTurnRightPressed();
	void GridTurnAroundPressed();
	void GridInteractPressed();
	
	void CursorTrace();
	IEnemyInterface* LastActor;
	IEnemyInterface* ThisActor;
	FHitResult CursorHit;

	void AbilityInputTagPressed(FGameplayTag InputTag);
	void AbilityInputTagReleased(FGameplayTag InputTag);
	void AbilityInputTagHeld(FGameplayTag InputTag);

	UPROPERTY(EditDefaultsOnly, Category="Input")
	TObjectPtr<UAuraInputConfig> InputConfig;

	UPROPERTY()
	TObjectPtr<UAuraAbilitySystemComponent> AuraAbilitySystemComponent;

	UAuraAbilitySystemComponent* GetASC();

	
	FVector CachedDestination = FVector::ZeroVector;
	float FollowTime = 0.f;
	float ShortPressThreshold = 0.5f;
	bool bAutoRunning = false;
	bool bTargeting = false;

	UPROPERTY(EditDefaultsOnly)
	float AutoRunAcceptanceRadius = 50.f;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<USplineComponent> Spline;
	
	void AutoRun();
	
	UPROPERTY(EditDefaultsOnly)
	TSubclassOf<UDamageTextComponent> DamageTextComponentClass;
	
	// Combat Defense Input
	UPROPERTY(EditDefaultsOnly, Category="Input|Combat Defense")
	TObjectPtr<UInputAction> CombatDefenseAction = nullptr;

	UPROPERTY(EditDefaultsOnly, Category="Input|Combat")
	TObjectPtr<UInputAction> DodgeAction;
	
	UPROPERTY(EditDefaultsOnly, Category="Input|Combat")
	TObjectPtr<UInputAction> CombatDefenseConfirmAction;
	
	UPROPERTY(EditDefaultsOnly, Category="Input|Combat Defense", meta=(ClampMin="1.0"))
	float DodgeMouseThreshold = 35.0f;

	FVector2D DefenseMouseStartPosition = FVector2D::ZeroVector;
	
	void DefenseSpacePressed();
	void DefenseDodgePressed();
	void DefenseConfirmPressed();
	void UpdateDefenseMouseInput();
	void RestoreDefenseTimeDilation();

	bool bDodgeSelectionActive = false;
	bool bHasSelectedDodgeDirection = false;

	FVector2D DefenseMouseDelta = FVector2D::ZeroVector;

	float PreviousGlobalTimeDilation = 1.0f;

	UPROPERTY(EditDefaultsOnly, Category="ARDungeon|Defense",meta=(ClampMin="0.05", ClampMax="1.0"))
	float DodgeSlowMotionDilation = 0.15f;
	UARDungeonActiveDefenseComponent* GetActiveDefenseComponent() const;
	bool IsARDungeonCombatActive() const;
	bool IsPlayersTurnInARDungeonCombat() const;
	void ActivateParrySlowMotion();

	bool bParrySlowMotionActive = false;

	UPROPERTY(EditDefaultsOnly, Category = "ARDungeon|Defense",
		meta = (ClampMin = "0.05", ClampMax = "1.0"))
	float ParrySlowMotionDilation = 0.15f;
	
	// Magic
	UPROPERTY(EditDefaultsOnly, Category = "Magic")
	TSubclassOf<UAuraMagicDrawingWidget> MagicDrawingWidgetClass;

	UPROPERTY()
	TObjectPtr<UAuraMagicDrawingWidget> MagicDrawingWidget;
	
	bool bMagicDrawingMode = false;

	bool bDrawingForParryCounter = false;	

	
};