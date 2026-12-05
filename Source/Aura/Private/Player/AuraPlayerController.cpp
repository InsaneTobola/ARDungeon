// Copyright Druid Mechanics


#include "Player/AuraPlayerController.h"

#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystem/AuraAbilitySystemComponent.h"
#include "AuraGameplayTags.h"
#include "Kismet/GameplayStatics.h"
#include "Character/AuraCharacter.h"
#include "Components/SplineComponent.h"

#include "ARDungeonGridMovementComponent.h"
#include "ARDungeonActiveDefenseComponent.h"
#include "ARDungeonCombatManagerComponent.h"
#include "ARDungeonParticipantComponent.h"

#include "EnhancedInputSubsystems.h"

#include "GameFramework/Character.h"
#include "GameFramework/GameStateBase.h"

#include "Input/AuraInputComponent.h"
#include "Interaction/EnemyInterface.h"

#include "Magic/UAuraMagicComponent.h"
#include "Magic/MagicPointCloudRecognizer.h"
#include "Magic/MagicPatternDefinition.h"
#include "Player/AuraPlayerState.h"
#include "ARDungeonSpellProgressionComponent.h"

#include "UI/Widget/DamageTextComponent.h"
#include "UI/Widget/SUAuraMagicDrawingWidget.h"


AAuraPlayerController::AAuraPlayerController()
{
	bReplicates = true;
	Spline = CreateDefaultSubobject<USplineComponent>("Spline");
}

void AAuraPlayerController::PlayerTick(float DeltaTime)
{
	Super::PlayerTick(DeltaTime);
	if (bMagicDrawingMode)
	{
		return;
	}

	CursorTrace();
	AutoRun();
	
	UpdateDefenseMouseInput();
}

void AAuraPlayerController::StartMagicDrawingMode()
{
    if (bMagicDrawingMode)
    {
        return;
    }

    UARDungeonActiveDefenseComponent* Defense =
        GetActiveDefenseComponent();

    // Drawing is forbidden during Dodge selection.
    if ((Defense && Defense->IsDodgeSelectionActive()) ||
        bDodgeSelectionActive)
    {
        return;
    }

    const bool bHasPendingParryCounter =
        Defense && Defense->IsAwaitingParryCounter();

    // During combat, drawing is available only after a successful Parry.
	const bool bCanUseRegularMagic =
	!IsARDungeonCombatActive() ||
	IsPlayersTurnInARDungeonCombat();

	if (!bCanUseRegularMagic && !bHasPendingParryCounter)
    {
        UE_LOG(
            LogTemp,
            Warning,
            TEXT("[Magic Drawing] Blocked. Successful Parry required during combat.")
        );

        return;
    }

    bDrawingForParryCounter = bHasPendingParryCounter;

    UAuraMagicComponent* MagicComponent = GetMagicComponent();

    if (!MagicComponent || !MagicComponent->IsDrawing())
    {
        UE_LOG(
            LogTemp,
            Warning,
            TEXT("[Magic Drawing] MagicComponent is not ready.")
        );

        return;
    }

    // Verify that a widget class has been assigned in the PlayerController Blueprint.
    if (!MagicDrawingWidgetClass)
    {
        UE_LOG(
            LogTemp,
            Error,
            TEXT("[Magic Drawing] MagicDrawingWidgetClass is not assigned.")
        );

        if (bDrawingForParryCounter)
        {
            CancelParryDrawingMode();
        }

        return;
    }

    // Create the widget only when it does not already exist.
    if (!IsValid(MagicDrawingWidget))
    {
        MagicDrawingWidget = CreateWidget<UAuraMagicDrawingWidget>(
            this,
            MagicDrawingWidgetClass
        );
    }

    if (!IsValid(MagicDrawingWidget))
    {
        UE_LOG(
            LogTemp,
            Error,
            TEXT("[Magic Drawing] CreateWidget failed. Class: %s"),
            *GetNameSafe(MagicDrawingWidgetClass.Get())
        );

        if (bDrawingForParryCounter)
        {
            CancelParryDrawingMode();
        }

        return;
    }

    MagicDrawingWidget->InitializeDrawing(MagicComponent);

    if (!MagicDrawingWidget->IsInViewport())
    {
        MagicDrawingWidget->AddToViewport(100);
    }

    MagicDrawingWidget->SetVisibility(ESlateVisibility::Visible);

    bMagicDrawingMode = true;
    bShowMouseCursor = true;

    FInputModeUIOnly InputModeData;

    InputModeData.SetWidgetToFocus(
        MagicDrawingWidget->TakeWidget()
    );

    SetInputMode(InputModeData);

    UE_LOG(
        LogTemp,
        Warning,
        TEXT("[Magic Drawing] Mode started. ParryCounter: %s"),
        bDrawingForParryCounter ? TEXT("TRUE") : TEXT("FALSE")
    );
}


void AAuraPlayerController::StopMagicDrawingMode()
{
	bMagicDrawingMode = false;

	if (MagicDrawingWidget)
	{
		MagicDrawingWidget->RemoveFromParent();
		MagicDrawingWidget = nullptr;
	}

	FInputModeGameAndUI InputModeData;

	InputModeData.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);

	InputModeData.SetHideCursorDuringCapture(false);

	SetInputMode(InputModeData);

	bShowMouseCursor = true;
}

void AAuraPlayerController::ConfirmMagicDrawingMode()
{
    UAuraMagicComponent* MagicComponent = GetMagicComponent();

    if (!MagicComponent || !MagicComponent->IsDrawing())
    {
        return;
    }

    UARDungeonActiveDefenseComponent* Defense =
        GetActiveDefenseComponent();

    const FMagicGesture& Gesture =
        MagicComponent->GetCurrentGesture();

    UE_LOG(
        LogTemp,
        Warning,
        TEXT(
            "[Magic Drawing] Validation | Strokes: %d | Points: %d"
        ),
        Gesture.GetStrokeCount(),
        Gesture.GetTotalPointCount()
    );

    // Validate the drawn gesture.
    const FMagicValidationResult Validation =
        MagicComponent->ConfirmGesture();

    if (!Validation.bIsValid)
    {
        UE_LOG(
            LogTemp,
            Warning,
            TEXT("[Magic Drawing] Gesture rejected. Reason: %d. Reset or draw again."),
            static_cast<int32>(Validation.FailureReason)
        );
    	
    	if (IsValid(MagicDrawingWidget))
    	{
    		MagicDrawingWidget->ResetMagicDrawing();
    	}
        // Keep the widget open for another attempt.
        return;
    }

    // Determine the Parry context before selecting the recognition path.
    const bool bWasParryCounter =
    	bDrawingForParryCounter ||
    	(Defense && Defense->IsAwaitingParryCounter());

    // Parry patterns are independent from the regular spell unlock system.
    UARDungeonSpellProgressionComponent* SpellProgression = nullptr;
    TArray<FName> AllowedPatternIds;

    if (!bWasParryCounter)
    {
        AAuraPlayerState* AuraPlayerState = Cast<AAuraPlayerState>(PlayerState);
        SpellProgression = AuraPlayerState
            ? AuraPlayerState->FindComponentByClass<UARDungeonSpellProgressionComponent>()
            : nullptr;

        if (!SpellProgression)
        {
            UE_LOG(LogTemp, Error, TEXT("[Magic Drawing] Spell progression component not found. Ordinary spell recognition blocked."));
            if (IsValid(MagicDrawingWidget))
            {
                MagicDrawingWidget->ResetMagicDrawing();
            }
            return;
        }

        AllowedPatternIds = SpellProgression->GetUnlockedPatternIds();
        if (AllowedPatternIds.Num() == 0)
        {
            UE_LOG(LogTemp, Warning, TEXT("[Magic Drawing] No unlocked spell patterns are available."));
            if (IsValid(MagicDrawingWidget))
            {
                MagicDrawingWidget->ResetMagicDrawing();
            }
            return;
        }
    }

    // Regular spell recognition is filtered; Parry keeps its unrestricted path.
    const FMagicRecognitionResult Recognition = bWasParryCounter
        ? MagicComponent->RecognizeCurrentGesture()
        : MagicComponent->RecognizeCurrentGesture(&AllowedPatternIds);

    if (!Recognition.bMatchFound)
    {
        UE_LOG(
            LogTemp,
            Warning,
            TEXT("[Magic Drawing] Pattern not recognized. Reset or draw again.")
        );

    	if (IsValid(MagicDrawingWidget))
    	{
    		MagicDrawingWidget->ResetMagicDrawing();
    	}
    	
        return;
    }

    // Find the recognized pattern definition.
    const UMagicPatternDefinition* MatchedPattern = nullptr;

    for (const UMagicPatternDefinition* Pattern :
         MagicComponent->PatternDefinitions)
    {
        if (IsValid(Pattern) &&
            Pattern->PatternId == Recognition.PatternId)
        {
            MatchedPattern = Pattern;
            break;
        }
    }

    if (!bWasParryCounter)
    {
        UARDungeonSpellDefinition* SpellDefinition =
            SpellProgression->FindSpellDefinitionByPatternId(Recognition.PatternId);
        if (!SpellDefinition || !SpellProgression->IsSpellUnlocked(SpellDefinition->SpellId))
        {
            UE_LOG(LogTemp, Warning, TEXT("[Magic Drawing] Pattern '%s' has no unlocked spell definition."), *Recognition.PatternId.ToString());
            if (IsValid(MagicDrawingWidget))
            {
                MagicDrawingWidget->ResetMagicDrawing();
            }
            return;
        }
    }

    // Verify that the recognized pattern belongs to the selected element.
    const bool bCorrectElement =
        MatchedPattern &&
        MatchedPattern->Element == MagicComponent->GetSelectedElement();

    if (!bCorrectElement)
    {
        UE_LOG(
            LogTemp,
            Warning,
            TEXT(
                "[Magic Drawing] Wrong element. Pattern: %s | Selected Element: %d"
            ),
            *Recognition.PatternId.ToString(),
            static_cast<int32>(MagicComponent->GetSelectedElement())
        );
    	
    	if (IsValid(MagicDrawingWidget))
    	{
    		MagicDrawingWidget->ResetMagicDrawing();
    	}

        return;
    }

    UE_LOG(
        LogTemp,
        Warning,
        TEXT(
            "[Magic Drawing] Pattern recognized. Pattern: %s | Template: %s | Similarity: %.3f"
        ),
        *Recognition.PatternId.ToString(),
        *Recognition.TemplateId.ToString(),
        Recognition.SimilarityScore
    );


    // Stop collecting the gesture.
    MagicComponent->StopDrawing();

    // Close the drawing widget.
    StopMagicDrawingMode();

    bDrawingForParryCounter = false;

    if (bWasParryCounter)
    {
        UE_LOG(
            LogTemp,
            Warning,
            TEXT("[Parry] Elemental counter accepted. No damage applied yet.")
        );

        // Restore normal game speed.
        if (bParrySlowMotionActive)
        {
            RestoreDefenseTimeDilation();
        }

        // Release the enemy ability waiting for the counter.
        if (Defense && Defense->IsAwaitingParryCounter())
        {
            Defense->CompleteParryCounter();
        }
    }
    else
    {
        UE_LOG(
            LogTemp,
            Warning,
            TEXT("[Magic Drawing] Free drawing completed successfully.")
        );
    }
}

UAuraMagicComponent* AAuraPlayerController::GetMagicComponent() const
{
	const AAuraCharacter* AuraCharacter = Cast<AAuraCharacter>(GetPawn());

	if (!AuraCharacter)
	{
		return nullptr;
	}

	return AuraCharacter->MagicComponent;
}

void AAuraPlayerController::MagicInputPressed(FGameplayTag InputTag)
{
    if (bMagicDrawingMode)
    {
        return;
    }

    UARDungeonActiveDefenseComponent* Defense =
        GetActiveDefenseComponent();

    // Never allow drawing during Dodge selection.
    if ((Defense && Defense->IsDodgeSelectionActive()) ||
        bDodgeSelectionActive)
    {
        UE_LOG(
            LogTemp,
            Warning,
            TEXT("[Magic Input] Blocked during Dodge selection.")
        );

        return;
    }

    UAuraMagicComponent* MagicComponent = GetMagicComponent();

    if (!MagicComponent)
    {
        UE_LOG(
            LogTemp,
            Warning,
            TEXT("[Magic Input] MagicComponent not found.")
        );

        return;
    }

    const FAuraGameplayTags& GameplayTags = FAuraGameplayTags::Get();

    EMagicElement SelectedElement = EMagicElement::Fire;
    bool bValidInput = true;

    if (InputTag.MatchesTagExact(GameplayTags.InputTag_1))
    {
        SelectedElement = EMagicElement::Fire;
    }
    else if (InputTag.MatchesTagExact(GameplayTags.InputTag_2))
    {
        SelectedElement = EMagicElement::Water;
    }
    else if (InputTag.MatchesTagExact(GameplayTags.InputTag_3))
    {
        SelectedElement = EMagicElement::Earth;
    }
    else if (InputTag.MatchesTagExact(GameplayTags.InputTag_4))
    {
        SelectedElement = EMagicElement::Air;
    }
    else
    {
        bValidInput = false;
    }

    if (!bValidInput)
    {
        return;
    }

    const bool bHasPendingParryCounter =
        Defense && Defense->IsAwaitingParryCounter();

    // Free drawing is allowed during exploration.
    // During combat, a successful Parry is required.
	const bool bCanUseRegularMagic =
	!IsARDungeonCombatActive() ||
	IsPlayersTurnInARDungeonCombat();

	if (!bCanUseRegularMagic && !bHasPendingParryCounter)
    {
        UE_LOG(
            LogTemp,
            Warning,
            TEXT("[Magic Input] Blocked. Successful Parry required during combat.")
        );

        return;
    }

    bDrawingForParryCounter = bHasPendingParryCounter;

    MagicComponent->SelectElement(SelectedElement);

    UE_LOG(
        LogTemp,
        Warning,
        TEXT("[Magic Input] Element selected: %d | ParryCounter: %s"),
        static_cast<int32>(SelectedElement),
        bDrawingForParryCounter ? TEXT("TRUE") : TEXT("FALSE")
    );

    StartMagicDrawingMode();
}

void AAuraPlayerController::HandleMagicInput(const FGameplayTag& InputTag)
{
	
}

void AAuraPlayerController::ShowDamageNumber_Implementation(float DamageAmount, ACharacter* TargetCharacter, bool bBlockedHit, bool bCriticalHit)
{
	if (IsValid(TargetCharacter) && DamageTextComponentClass)
	{
		UDamageTextComponent* DamageText = NewObject<UDamageTextComponent>(TargetCharacter, DamageTextComponentClass);
		DamageText->RegisterComponent();
		DamageText->AttachToComponent(TargetCharacter->GetRootComponent(), FAttachmentTransformRules::KeepRelativeTransform);
		DamageText->DetachFromComponent(FDetachmentTransformRules::KeepWorldTransform);
		DamageText->SetDamageText(DamageAmount, bBlockedHit, bCriticalHit);
	}
}

void AAuraPlayerController::AutoRun()
{
	if (!bAutoRunning) return;
	if (APawn* ControlledPawn = GetPawn())
	{
		const FVector LocationOnSpline = Spline->FindLocationClosestToWorldLocation(ControlledPawn->GetActorLocation(), ESplineCoordinateSpace::World);
		const FVector Direction = Spline->FindDirectionClosestToWorldLocation(LocationOnSpline, ESplineCoordinateSpace::World);
		ControlledPawn->AddMovementInput(Direction);
		
		const float DistanceToDestination = (LocationOnSpline - CachedDestination).Length();
		if (DistanceToDestination <= AutoRunAcceptanceRadius)
		{
			bAutoRunning = false;
		}
	}
}

void AAuraPlayerController::CursorTrace()
{
	GetHitResultUnderCursor(ECC_Visibility, false, CursorHit);
	if (!CursorHit.bBlockingHit) return;

	LastActor = ThisActor;
	ThisActor = Cast<IEnemyInterface>(CursorHit.GetActor());

	if (LastActor != ThisActor)
	{
		if (LastActor)LastActor->UnHighlightActor();
		if (ThisActor)ThisActor->HighlightActor();
	}
}

void AAuraPlayerController::AbilityInputTagPressed(FGameplayTag InputTag)
{
	const FAuraGameplayTags& GameplayTags = FAuraGameplayTags::Get();

	if (InputTag.MatchesTagExact(GameplayTags.InputTag_1) ||
		InputTag.MatchesTagExact(GameplayTags.InputTag_2) ||
		InputTag.MatchesTagExact(GameplayTags.InputTag_3) ||
		InputTag.MatchesTagExact(GameplayTags.InputTag_4))
	{
		HandleMagicInput(InputTag);
		return;
	}
	
	if (bMagicDrawingMode)
	{
		return;
	}
	
	if (InputTag.MatchesTagExact(FAuraGameplayTags::Get().InputTag_RMB))
	{
		bTargeting = ThisActor ? true : false;
		bAutoRunning = false;
	}
}

void AAuraPlayerController::AbilityInputTagReleased(FGameplayTag InputTag)
{
	if (!InputTag.MatchesTagExact(FAuraGameplayTags::Get().InputTag_RMB))
	{
		if (GetASC())
		{
			GetASC()->AbilityInputTagReleased(InputTag);
		}
		return;
	}

	if (bTargeting)
	{
		if (GetASC())
		{
			GetASC()->AbilityInputTagReleased(InputTag);
		}
	}
		FollowTime = 0.f;
		bTargeting = false;
}

void AAuraPlayerController::AbilityInputTagHeld(FGameplayTag InputTag)
{
	if (GetASC() == nullptr)
	{
		return;
	}

	if (!InputTag.MatchesTagExact(FAuraGameplayTags::Get().InputTag_RMB))
	{
		GetASC()->AbilityInputTagHeld(InputTag);
		return;
	}

	if (bTargeting)
	{
		GetASC()->AbilityInputTagHeld(InputTag);
	}
}

UAuraAbilitySystemComponent* AAuraPlayerController::GetASC()
{
	if (AuraAbilitySystemComponent == nullptr)
	{
		AuraAbilitySystemComponent = Cast<UAuraAbilitySystemComponent>(UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(GetPawn<APawn>()));
	}
	return AuraAbilitySystemComponent;
}

void AAuraPlayerController::BeginPlay()
{
	Super::BeginPlay();
	check(AuraContext);
	UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer());
	if (Subsystem)
	{
		Subsystem->AddMappingContext(AuraContext, 0);
	}
	bShowMouseCursor = true;
	DefaultMouseCursor = EMouseCursor::Default;
	FInputModeGameAndUI InputModeData;
	InputModeData.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
	InputModeData.SetHideCursorDuringCapture(false);
	SetInputMode(InputModeData);
}

void AAuraPlayerController::SetupInputComponent()
{
    Super::SetupInputComponent();

    UAuraInputComponent* AuraInputComponent = CastChecked<UAuraInputComponent>(InputComponent);

	// ==========================================
	// ARDungeon Combat Defense Input
	// ==========================================

	if (DodgeAction)
	{
		AuraInputComponent->BindAction(
			DodgeAction,
			ETriggerEvent::Started,
			this,
			&ThisClass::DefenseDodgePressed
		);
	}
	
	if (CombatDefenseAction)
	{
		AuraInputComponent->BindAction(
			CombatDefenseAction,
			ETriggerEvent::Started,
			this,
			&ThisClass::DefenseSpacePressed
		);
	}

	if (CombatDefenseConfirmAction)
	{
		AuraInputComponent->BindAction(
			CombatDefenseConfirmAction,
			ETriggerEvent::Started,
			this,
			&ThisClass::DefenseConfirmPressed
		);
	}
	
    // ==========================================
    // ARDungeon Grid Movement
    // ==========================================

    if (GridForwardAction)
    {
        AuraInputComponent->BindAction(
            GridForwardAction,
            ETriggerEvent::Started,
            this,
            &ThisClass::GridForwardPressed
        );
    }

    if (GridTurnLeftAction)
    {
        AuraInputComponent->BindAction(
            GridTurnLeftAction,
            ETriggerEvent::Started,
            this,
            &ThisClass::GridTurnLeftPressed
        );
    }

    if (GridTurnRightAction)
    {
        AuraInputComponent->BindAction(
            GridTurnRightAction,
            ETriggerEvent::Started,
            this,
            &ThisClass::GridTurnRightPressed
        );
    }

    if (GridTurnAroundAction)
    {
        AuraInputComponent->BindAction(
            GridTurnAroundAction,
            ETriggerEvent::Started,
            this,
            &ThisClass::GridTurnAroundPressed
        );
    }

    if (GridInteractAction)
    {
        AuraInputComponent->BindAction(
            GridInteractAction,
            ETriggerEvent::Started,
            this,
            &ThisClass::GridInteractPressed
        );
    }

    // ==========================================
    // Existing GAS Input
    // ==========================================

    AuraInputComponent->BindAbilityActions(
        InputConfig,
        this,
        &ThisClass::AbilityInputTagPressed,
        &ThisClass::AbilityInputTagReleased,
        &ThisClass::AbilityInputTagHeld
    );

    // ==========================================
    // Existing Magic Input
    // ==========================================

    AuraInputComponent->BindMagicActions(
        InputConfig,
        this,
        &ThisClass::MagicInputPressed
    );
}

// ==========================================
// ARDungeon Grid Movement
// ==========================================

void AAuraPlayerController::SubmitGridAction(
	EARDungeonGridAction Action)
{
	if (bMagicDrawingMode)
	{
		return;
	}

	APawn* ControlledPawn = GetPawn();

	if (!ControlledPawn)
	{
		return;
	}

	UARDungeonGridMovementComponent* GridMovement =
		ControlledPawn->FindComponentByClass<
			UARDungeonGridMovementComponent>();

	if (!GridMovement)
	{
		UE_LOG(
			LogTemp,
			Warning,
			TEXT("ARDungeonGridMovementComponent not found on Player.")
		);

		return;
	}

	GridMovement->SubmitAction(Action);
}

void AAuraPlayerController::GridForwardPressed()
{
	SubmitGridAction(EARDungeonGridAction::Forward);
}

void AAuraPlayerController::GridTurnLeftPressed()
{
	SubmitGridAction(EARDungeonGridAction::TurnLeft);
}

void AAuraPlayerController::GridTurnRightPressed()
{
	SubmitGridAction(EARDungeonGridAction::TurnRight);
}

void AAuraPlayerController::GridTurnAroundPressed()
{
	SubmitGridAction(EARDungeonGridAction::TurnAround);
}

void AAuraPlayerController::GridInteractPressed()
{
	SubmitGridAction(EARDungeonGridAction::Interact);
}

UARDungeonActiveDefenseComponent*
AAuraPlayerController::GetActiveDefenseComponent() const
{
    APawn* ControlledPawn = GetPawn();

    return ControlledPawn
        ? ControlledPawn->FindComponentByClass<UARDungeonActiveDefenseComponent>()
        : nullptr;
}

bool AAuraPlayerController::IsARDungeonCombatActive() const
{
	UWorld* World = GetWorld();

	if (!World)
	{
		UE_LOG(LogTemp, Error, TEXT("[Magic Gate] World is null."));
		return false;
	}

	AGameStateBase* GameState = World->GetGameState();

	if (!GameState)
	{
		UE_LOG(LogTemp, Error, TEXT("[Magic Gate] GameState is null."));
		return false;
	}

	UARDungeonCombatManagerComponent* CombatManager =
		GameState->FindComponentByClass<UARDungeonCombatManagerComponent>();

	if (!CombatManager)
	{
		UE_LOG(LogTemp, Error, TEXT("[Magic Gate] CombatManager not found on GameState."));
		return false;
	}

	const bool bActive = CombatManager->IsCombatActive();

	UE_LOG(
		LogTemp,
		Warning,
		TEXT("[Magic Gate] CombatManager found. CombatActive: %s"),
		bActive ? TEXT("TRUE") : TEXT("FALSE")
	);

	return bActive;
}

bool AAuraPlayerController::IsPlayersTurnInARDungeonCombat() const
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return false;
	}

	AGameStateBase* GameState = World->GetGameState();
	if (!GameState)
	{
		return false;
	}

	UARDungeonCombatManagerComponent* CombatManager =
		GameState->FindComponentByClass<UARDungeonCombatManagerComponent>();

	if (!CombatManager || !CombatManager->IsCombatActive())
	{
		return false;
	}

	AActor* CurrentParticipant = CombatManager->GetCurrentParticipant();

	if (!IsValid(CurrentParticipant))
	{
		return false;
	}

	const UARDungeonParticipantComponent* Participant =
		CurrentParticipant->FindComponentByClass<UARDungeonParticipantComponent>();

	return Participant && Participant->bIsPlayer;
}

void AAuraPlayerController::DefenseDodgePressed()
{
	if (bMagicDrawingMode || bDodgeSelectionActive)
	{
		return;
	}

	UARDungeonActiveDefenseComponent* Defense =
		GetActiveDefenseComponent();

	if (!Defense || !Defense->IsTimingActive())
	{
		return;
	}

	float MouseX = 0.0f;
	float MouseY = 0.0f;

	if (!GetMousePosition(MouseX, MouseY))
	{
		return;
	}

	if (!Defense->BeginDodgeSelection())
	{
		return;
	}

	DefenseMouseStartPosition = FVector2D(MouseX, MouseY);
	DefenseMouseDelta = FVector2D::ZeroVector;

	bHasSelectedDodgeDirection = false;
	bDodgeSelectionActive = true;

	PreviousGlobalTimeDilation =
		UGameplayStatics::GetGlobalTimeDilation(this);

	UGameplayStatics::SetGlobalTimeDilation(
		this,
		DodgeSlowMotionDilation
	);

	UE_LOG(
		LogTemp,
		Warning,
		TEXT("[Defense Input] Dodge selection started. Slow motion activated.")
	);
}

void AAuraPlayerController::UpdateDefenseMouseInput()
{
	if (!bDodgeSelectionActive)
	{
		return;
	}

	UARDungeonActiveDefenseComponent* Defense =
		GetActiveDefenseComponent();

	if (!Defense || !Defense->IsDodgeSelectionActive())
	{
		bDodgeSelectionActive = false;
		bHasSelectedDodgeDirection = false;
		RestoreDefenseTimeDilation();
		return;
	}

	float MouseX = 0.0f;
	float MouseY = 0.0f;

	if (!GetMousePosition(MouseX, MouseY))
	{
		return;
	}

	const FVector2D CurrentMousePosition(MouseX, MouseY);

	DefenseMouseDelta =
		CurrentMousePosition - DefenseMouseStartPosition;

	bHasSelectedDodgeDirection =
		DefenseMouseDelta.Size() >= DodgeMouseThreshold;
}

void AAuraPlayerController::DefenseConfirmPressed()
{
    if (bMagicDrawingMode)
    {
        return;
    }

    UARDungeonActiveDefenseComponent* Defense =
        GetActiveDefenseComponent();

    // ==========================================
    // DODGE CONFIRMATION
    // ==========================================

    if (bDodgeSelectionActive)
    {
        if (!Defense || !Defense->IsDodgeSelectionActive())
        {
            bDodgeSelectionActive = false;
            bHasSelectedDodgeDirection = false;
            RestoreDefenseTimeDilation();
            return;
        }

        if (!bHasSelectedDodgeDirection)
        {
            UE_LOG(
                LogTemp,
                Warning,
                TEXT("[Defense Input] Move mouse to select Dodge direction.")
            );

            return;
        }

        EARDungeonDodgeDirection DodgeDirection;

        if (FMath::Abs(DefenseMouseDelta.X) >=
            FMath::Abs(DefenseMouseDelta.Y))
        {
            DodgeDirection = DefenseMouseDelta.X < 0.0f
                ? EARDungeonDodgeDirection::Left
                : EARDungeonDodgeDirection::Right;
        }
        else
        {
            DodgeDirection = EARDungeonDodgeDirection::Back;
        }

        const EARDungeonReactionResult Result =
            Defense->ConfirmDodgeSelection(DodgeDirection);

        bDodgeSelectionActive = false;
        bHasSelectedDodgeDirection = false;

        RestoreDefenseTimeDilation();

        UE_LOG(
            LogTemp,
            Warning,
            TEXT("[Defense Input] Dodge confirmed | Direction: %d | Result: %d"),
            static_cast<int32>(DodgeDirection),
            static_cast<int32>(Result)
        );
    }
}

void AAuraPlayerController::RestoreDefenseTimeDilation()
{
	const float RestoreValue =
		PreviousGlobalTimeDilation > 0.0f
			? PreviousGlobalTimeDilation
			: 1.0f;

	UGameplayStatics::SetGlobalTimeDilation(
		this,
		RestoreValue
	);

	PreviousGlobalTimeDilation = 1.0f;
	bParrySlowMotionActive = false;
}

void AAuraPlayerController::DefenseSpacePressed()
{
	if (bMagicDrawingMode || bDodgeSelectionActive)
	{
		return;
	}

	UARDungeonActiveDefenseComponent* Defense =
		GetActiveDefenseComponent();

	if (!Defense || !Defense->IsTimingActive())
	{
		return;
	}

	const EARDungeonReactionResult Result =
		Defense->PressParry();

	if (Result == EARDungeonReactionResult::Parried)
	{
		ActivateParrySlowMotion();
		UE_LOG(
			LogTemp,
			Warning,
			TEXT("[Defense Input] Parry successful. Elemental rune drawing enabled.")
		);
	}
	
	UE_LOG(
		LogTemp,
		Warning,
		TEXT("[Defense Input] Space Parry | Result: %d"),
		static_cast<int32>(Result)
	);
}

void AAuraPlayerController::ActivateParrySlowMotion()
{
	if (bParrySlowMotionActive)
	{
		return;
	}

	PreviousGlobalTimeDilation =
		UGameplayStatics::GetGlobalTimeDilation(this);

	UGameplayStatics::SetGlobalTimeDilation(
		this,
		ParrySlowMotionDilation
	);

	bParrySlowMotionActive = true;

	UE_LOG(
		LogTemp,
		Warning,
		TEXT("[Defense Input] Parry slow motion activated. Dilation: %.2f"),
		ParrySlowMotionDilation
	);
}

void AAuraPlayerController::CancelParryDrawingMode()
{
	UARDungeonActiveDefenseComponent* Defense =
		GetActiveDefenseComponent();

	const bool bWasParryCounter =
		bDrawingForParryCounter ||
		(Defense && Defense->IsAwaitingParryCounter());

	if (UAuraMagicComponent* MagicComponent = GetMagicComponent())
	{
		MagicComponent->CancelMagic();
	}

	StopMagicDrawingMode();

	bDrawingForParryCounter = false;

	if (bWasParryCounter)
	{
		if (Defense && Defense->IsAwaitingParryCounter())
		{
			Defense->CancelParrySequence();
		}

		if (bParrySlowMotionActive)
		{
			RestoreDefenseTimeDilation();
		}

		UE_LOG(
			LogTemp,
			Warning,
			TEXT("[Parry] Counter drawing cancelled.")
		);
	}
	else
	{
		UE_LOG(
			LogTemp,
			Warning,
			TEXT("[Magic Drawing] Free drawing cancelled.")
		);
	}
}