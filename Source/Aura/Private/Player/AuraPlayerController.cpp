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
#include "EnhancedInputSubsystems.h"

#include "GameFramework/Character.h"

#include "Input/AuraInputComponent.h"
#include "Interaction/EnemyInterface.h"

#include "Magic/UAuraMagicComponent.h"
#include "Magic/MagicPointCloudRecognizer.h"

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
	UARDungeonActiveDefenseComponent* Defense =
	GetActiveDefenseComponent();

	if (Defense && Defense->IsDodgeSelectionActive())
	{
		return;
	}
	
	if (bDodgeSelectionActive)
	{
		return;
	}
	
	UAuraMagicComponent* MagicComponent = GetMagicComponent();

	if (!MagicComponent || !MagicComponent->IsDrawing())
	{
		return;
	}

	if (!MagicDrawingWidgetClass)
	{
		UE_LOG(
			LogTemp,
			Error,
			TEXT("MagicDrawingWidgetClass is not set.")
		);

		return;
	}

	if (!MagicDrawingWidget)
	{
		MagicDrawingWidget = CreateWidget<UAuraMagicDrawingWidget>(this,MagicDrawingWidgetClass);

		if (MagicDrawingWidget)
		{
			MagicDrawingWidget->AddToViewport();
			MagicDrawingWidget->InitializeDrawing(GetMagicComponent());
		}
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

	SetInputMode(InputModeData);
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
	if (!MagicComponent)
	{
		return;
	}
	const FMagicGesture& Gesture =
		MagicComponent->GetCurrentGesture();

	UE_LOG(
		LogTemp,
		Warning,
		TEXT(
			"MAGIC DEBUG BEFORE VALIDATION | Strokes=%d | TotalPoints=%d"
		),
		Gesture.GetStrokeCount(),
		Gesture.GetTotalPointCount()
	);

	for (int32 Index = 0; Index < Gesture.Strokes.Num(); ++Index)
	{
		UE_LOG(
			LogTemp,
			Warning,
			TEXT(
				"MAGIC DEBUG STROKE | Index=%d | Points=%d"
			),
			Index,
			Gesture.Strokes[Index].Points.Num()
		);
	}
	const FMagicValidationResult Result = MagicComponent->ConfirmGesture();
	if (!Result.bIsValid)
	{
		UE_LOG(
			LogTemp,
			Warning,
			TEXT("Magic Gesture rejected. Reason: %d"),
			static_cast<int32>(Result.FailureReason)
		);
		StopMagicDrawingMode();
		
		return;
	}

	UE_LOG(
		LogTemp,
		Log,
		TEXT(
			"Magic Gesture accepted. Strokes: %d | Points: %d | Path: %.3f | Aspect: %.3f"
		),
		Result.StrokeCount,
		Result.TotalPointCount,
		Result.TotalPathLength,
		Result.AspectRatio
	);
	
	const FMagicRecognitionResult Recognition = MagicComponent->RecognizeCurrentGesture();
	
	if (Recognition.bMatchFound)
	{
		UE_LOG(
			LogTemp,
			Warning,
			TEXT(
				"MAGIC RECOGNIZED | Pattern=%s | Template=%s | Similarity=%.3f | Distance=%.3f"
			),
			*Recognition.PatternId.ToString(),
			*Recognition.TemplateId.ToString(),
			Recognition.SimilarityScore,
			Recognition.CloudDistance
		);
	}
	else
	{
		UE_LOG(
			LogTemp,
			Warning,
			TEXT(
				"MAGIC NOT RECOGNIZED | No template passed similarity threshold."
			)
		);
	}
	StopMagicDrawingMode();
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
	UARDungeonActiveDefenseComponent* Defense =
	GetActiveDefenseComponent();

	if (Defense && Defense->IsDodgeSelectionActive())
	{
		UE_LOG(
			LogTemp,
			Warning,
			TEXT("[Magic Input] Blocked during Dodge direction selection.")
		);

		return;
	}
	
	if (bDodgeSelectionActive)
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
		return;
	}

	const FAuraGameplayTags& GameplayTags = FAuraGameplayTags::Get();

	if (InputTag.MatchesTagExact(GameplayTags.InputTag_1))
	{
		MagicComponent->SelectElement(EMagicElement::Fire);
	}
	else if (InputTag.MatchesTagExact(GameplayTags.InputTag_2))
	{
		MagicComponent->SelectElement(EMagicElement::Water);
	}
	else if (InputTag.MatchesTagExact(GameplayTags.InputTag_3))
	{
		MagicComponent->SelectElement(EMagicElement::Earth);
	}
	else if (InputTag.MatchesTagExact(GameplayTags.InputTag_4))
	{
		MagicComponent->SelectElement(EMagicElement::Air);
	}
	else
	{
		return;
	}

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