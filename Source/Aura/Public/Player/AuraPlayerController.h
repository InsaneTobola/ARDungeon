// Copyright Druid Mechanics

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "GameplayTagContainer.h"
#include "AuraPlayerController.generated.h"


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
	
	// Magic
	UPROPERTY(EditDefaultsOnly, Category = "Magic")
	TSubclassOf<UAuraMagicDrawingWidget> MagicDrawingWidgetClass;

	UPROPERTY()
	TObjectPtr<UAuraMagicDrawingWidget> MagicDrawingWidget;
	
	bool bMagicDrawingMode = false;

	

	
};