// Copyright Druid Mechanics


#include "Character/AuraCharacter.h"

#include "ARDungeonActiveDefenseComponent.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "AbilitySystemComponent.h"
#include "AbilitySystem/AuraAbilitySystemComponent.h"
#include "Data/LevelUpInfo.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Player/AuraPlayerController.h"
#include "Player/AuraPlayerState.h"
#include "UI/HUD/AuraHUD.h"
#include "Magic/UAuraMagicComponent.h"

AAuraCharacter::AAuraCharacter()
{
    // ==========================================
    // Character Rotation
    // ==========================================

    GetCharacterMovement()->bOrientRotationToMovement = false;
    GetCharacterMovement()->RotationRate = FRotator(0.f, 400.f, 0.f);

    GetCharacterMovement()->bConstrainToPlane = true;
    GetCharacterMovement()->bSnapToPlaneAtStart = true;

    bUseControllerRotationPitch = false;
    bUseControllerRotationRoll = false;
    bUseControllerRotationYaw = false;

    // ==========================================
    // Camera Boom
    // ==========================================

    CameraBoom = CreateDefaultSubobject<USpringArmComponent>(
        TEXT("CameraBoom")
    );

    CameraBoom->SetupAttachment(GetRootComponent());

    CameraBoom->TargetArmLength = 500.f;
    CameraBoom->TargetOffset = FVector(0.f, 0.f, 90.f);

    CameraBoom->SetRelativeRotation(
        FRotator(-15.f, 0.f, 0.f)
    );

    CameraBoom->bUsePawnControlRotation = false;

    // Camera follows character rotation, not mouse rotation
    CameraBoom->bInheritPitch = false;
    CameraBoom->bInheritYaw = true;
    CameraBoom->bInheritRoll = false;

    // Collision
    CameraBoom->bDoCollisionTest = true;

    // Smooth camera movement
    CameraBoom->bEnableCameraLag = true;
    CameraBoom->CameraLagSpeed = 10.f;

    CameraBoom->bEnableCameraRotationLag = true;
    CameraBoom->CameraRotationLagSpeed = 10.f;

    // ==========================================
    // Follow Camera
    // ==========================================

    FollowCamera = CreateDefaultSubobject<UCameraComponent>(
        TEXT("FollowCamera")
    );

    FollowCamera->SetupAttachment(
        CameraBoom,
        USpringArmComponent::SocketName
    );

    FollowCamera->bUsePawnControlRotation = false;

    // ==========================================
    // Magic Component
    // ==========================================

    MagicComponent = CreateDefaultSubobject<UAuraMagicComponent>(
        TEXT("MagicComponent")
    );
}

void AAuraCharacter::PossessedBy(AController* NewController)
{
	Super::PossessedBy(NewController);
	
	// Init ability actor info for the Server
	InitAbilityActorInfo();
	AddCharacterAbilities();
}

void AAuraCharacter::OnRep_PlayerState()
{
	Super::OnRep_PlayerState();

	// Init ability actor info for the Client
	InitAbilityActorInfo();
}

int32 AAuraCharacter::GetPlayerLevel()
{
	AAuraPlayerState* AuraPlayerState = GetPlayerState<AAuraPlayerState>();
	check(AuraPlayerState);
	return AuraPlayerState->GetPlayerLevel();
}


void AAuraCharacter::InitAbilityActorInfo()
{
	AAuraPlayerState* AuraPlayerState = GetPlayerState<AAuraPlayerState>();
	check(AuraPlayerState);
	AuraPlayerState->GetAbilitySystemComponent()->InitAbilityActorInfo(AuraPlayerState, this);
	Cast<UAuraAbilitySystemComponent>(AuraPlayerState->GetAbilitySystemComponent())->AbilityActorInfoSet();
	AbilitySystemComponent = AuraPlayerState->GetAbilitySystemComponent();
	AttributeSet = AuraPlayerState->GetAttributeSet();
	
	if (AAuraPlayerController* AuraPlayerController = Cast<AAuraPlayerController>(GetController()))
	{
		if (AAuraHUD* AuraHUD = Cast<AAuraHUD>(AuraPlayerController->GetHUD()))
		{
			AuraHUD->InitOverlay(AuraPlayerController, AuraPlayerState, AbilitySystemComponent, AttributeSet);
		}
	}
	InitializeDefaultAttributes();
}

void AAuraCharacter::BeginPlay()
{
    Super::BeginPlay();

    // Reuse the component if it already exists in the Blueprint.
    ActiveDefenseComponent = FindComponentByClass<UARDungeonActiveDefenseComponent>();

    // Create it only when it is missing.
    if (!ActiveDefenseComponent)
    {
        ActiveDefenseComponent = NewObject<UARDungeonActiveDefenseComponent>(
            this,
            TEXT("ActiveDefenseComponent")
        );

        if (ActiveDefenseComponent)
        {
            ActiveDefenseComponent->RegisterComponent();
        }
    }

    UE_LOG(
        LogTemp,
        Log,
        TEXT("[ARDungeon Defense] Player ActiveDefenseComponent: %s"),
        *GetNameSafe(ActiveDefenseComponent)
    );
}

// ==========================================
// PLAYER INTERFACE - EXPERIENCE
// ==========================================

int32 AAuraCharacter::FindLevelForXP_Implementation(int32 InXP) const
{
    const AAuraPlayerState* PS = GetPlayerState<AAuraPlayerState>();

    if (!PS || !PS->GetLevelUpInfo())
    {
        return 1;
    }

    return PS->GetLevelUpInfo()->FindLevelForXP(InXP);
}

int32 AAuraCharacter::GetXP_Implementation() const
{
    const AAuraPlayerState* PS = GetPlayerState<AAuraPlayerState>();

    return PS ? PS->GetXP() : 0;
}

int32 AAuraCharacter::GetAttributePointsReward_Implementation(int32 InLevel) const
{
    const AAuraPlayerState* PS = GetPlayerState<AAuraPlayerState>();

    if (!PS || !PS->GetLevelUpInfo())
    {
        return 0;
    }

    const ULevelUpInfo* Info = PS->GetLevelUpInfo();

    if (!Info->LevelUpInformation.IsValidIndex(InLevel))
    {
        return 0;
    }

    return Info->LevelUpInformation[InLevel].AttributePointAward;
}

int32 AAuraCharacter::GetSpellPointsReward_Implementation(int32 InLevel) const
{
    const AAuraPlayerState* PS = GetPlayerState<AAuraPlayerState>();

    if (!PS || !PS->GetLevelUpInfo())
    {
        return 0;
    }

    const ULevelUpInfo* Info = PS->GetLevelUpInfo();

    if (!Info->LevelUpInformation.IsValidIndex(InLevel))
    {
        return 0;
    }

    return Info->LevelUpInformation[InLevel].SpellPointAward;
}

void AAuraCharacter::AddToXP_Implementation(int32 InXP)
{
    if (AAuraPlayerState* PS = GetPlayerState<AAuraPlayerState>())
    {
        PS->AddToXP(InXP);
    }
}

void AAuraCharacter::AddToPlayerLevels_Implementation(int32 InPlayerLevels)
{
    if (AAuraPlayerState* PS = GetPlayerState<AAuraPlayerState>())
    {
        PS->AddToLevel(InPlayerLevels);
    }
}

void AAuraCharacter::AddToAttributePoints_Implementation(int32 InAttributePoints)
{
    if (AAuraPlayerState* PS = GetPlayerState<AAuraPlayerState>())
    {
        PS->AddToAttributePoints(InAttributePoints);
    }
}

int32 AAuraCharacter::GetAttributePoints_Implementation() const
{
    const AAuraPlayerState* PS = GetPlayerState<AAuraPlayerState>();

    return PS ? PS->GetAttributePoints() : 0;
}

void AAuraCharacter::AddToSpellPoints_Implementation(int32 InSpellPoints)
{
    if (AAuraPlayerState* PS = GetPlayerState<AAuraPlayerState>())
    {
        PS->AddToSpellPoints(InSpellPoints);
    }
}

int32 AAuraCharacter::GetSpellPoints_Implementation() const
{
    const AAuraPlayerState* PS = GetPlayerState<AAuraPlayerState>();

    return PS ? PS->GetSpellPoints() : 0;
}

void AAuraCharacter::LevelUp_Implementation()
{
    UE_LOG(LogTemp, Warning, TEXT("ARDungeon: Player Level Up!"));
}