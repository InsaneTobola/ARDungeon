#include "ARDungeonGridMovementComponent.h"

#include "ARDungeonEncounterGroupActor.h"
#include "ARDungeonGridInteractableInterface.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/Actor.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"

UARDungeonGridMovementComponent::UARDungeonGridMovementComponent()
{
    PrimaryComponentTick.bCanEverTick = true;
}


void UARDungeonGridMovementComponent::BeginPlay()
{
    Super::BeginPlay();

    if (AActor* Owner = GetOwner())
    {
        // 1. Read the actual PlayerStart spawn transform.
        const FVector SpawnLocation = Owner->GetActorLocation();
        const float SpawnYaw = FRotator::NormalizeAxis(
            Owner->GetActorRotation().Yaw
        );
          if (ACharacter* Character = Cast<ACharacter>(Owner))
                {
                    if (UCharacterMovementComponent* Movement =
                        Character->GetCharacterMovement())
                    {
                        Movement->DisableMovement();
        
                        UE_LOG(
                            LogTemp,
                            Warning,
                            TEXT("[GridMove] CharacterMovement disabled for test.")
                        );
                    }
                }
        
        // 2. Initialize the grid origin from PlayerStart.
        GridOrigin = SpawnLocation;
        GridCoordinate = FIntPoint::ZeroValue;

        
        // 3. Determine the nearest cardinal direction.
        // 0 = North, 1 = East, 2 = South, 3 = West.
        static const float CardinalYaws[4] =
        {
            90.0f,
            0.0f,
            -90.0f,
            180.0f
        };

        float BestDelta = MAX_flt;
        int32 BestFacingIndex = 0;

        for (int32 Index = 0; Index < 4; ++Index)
        {
            const float Delta = FMath::Abs(
                FMath::FindDeltaAngleDegrees(
                    SpawnYaw,
                    CardinalYaws[Index]
                )
            );

            if (Delta < BestDelta)
            {
                BestDelta = Delta;
                BestFacingIndex = Index;
            }
        }

        FacingIndex = BestFacingIndex;

        // 4. Warn if PlayerStart is not aligned to the grid.
        if (BestDelta > 2.0f)
        {
            UE_LOG(
                LogTemp,
                Warning,
                TEXT("[ARDungeon Grid] PlayerStart yaw %.2f is not aligned to a cardinal direction."),
                SpawnYaw
            );
        }

        // 5. Debug information.
        UE_LOG(
            LogTemp,
            Log,
            TEXT("[ARDungeon Grid] Initialized from PlayerStart | Origin: %s | Coordinate: (%d, %d) | Facing: %d"),
            *GridOrigin.ToString(),
            GridCoordinate.X,
            GridCoordinate.Y,
            FacingIndex
        );
    }

    // Movement tick is enabled only during an active movement.
    SetComponentTickEnabled(false);
}


FVector UARDungeonGridMovementComponent::GetGridWorldLocation(const FIntPoint Coordinate) const
{
    return GridOrigin + FVector(Coordinate.X * GridCellSize, Coordinate.Y * GridCellSize, 0.0f);
}

FIntPoint UARDungeonGridMovementComponent::GetFacingDelta() const
{
    switch ((FacingIndex % 4 + 4) % 4)
    {
    case 0: return FIntPoint(0, 1);  // North
    case 1: return FIntPoint(1, 0);  // East
    case 2: return FIntPoint(0, -1); // South
    default: return FIntPoint(-1, 0);// West
    }
}

float UARDungeonGridMovementComponent::GetFacingYaw() const
{
    static const float Yaws[4] = {90.0f, 0.0f, 270.0f, 180.0f};
    return Yaws[(FacingIndex % 4 + 4) % 4];
}

void UARDungeonGridMovementComponent::SetGridState(const FIntPoint NewCoordinate, const int32 NewFacingIndex, const bool bSnapActorToGrid)
{
    GridCoordinate = NewCoordinate;
    FacingIndex = (NewFacingIndex % 4 + 4) % 4;
    if (bSnapActorToGrid && GetOwner())
    {
        GetOwner()->SetActorLocation(GetGridWorldLocation(GridCoordinate));
        GetOwner()->SetActorRotation(FRotator(0.0f, GetFacingYaw(), 0.0f));
    }
}


void UARDungeonGridMovementComponent::SubmitAction(
    const EARDungeonGridAction Action)
{
    AActor* Owner = GetOwner();

    UE_LOG(
        LogTemp,
        Warning,
        TEXT("[GridMove][INPUT] Action=%d | InMotion=%d | Pending=%d | Locked=%d | Grid=(%d,%d) | Location=%s | Facing=%d"),
        static_cast<int32>(Action),
        bInMotion,
        static_cast<int32>(PendingAction),
        bMovementLocked,
        GridCoordinate.X,
        GridCoordinate.Y,
        Owner ? *Owner->GetActorLocation().ToString() : TEXT("None"),
        FacingIndex
    );

    if (Action == EARDungeonGridAction::None || bMovementLocked)
    {
        UE_LOG(LogTemp, Warning,
            TEXT("[GridMove][INPUT] REJECTED"));
        return;
    }

    if (bInMotion)
    {
        const EARDungeonGridAction PreviousPending = PendingAction;

        PendingAction = Action;

        UE_LOG(
            LogTemp,
            Warning,
            TEXT("[GridMove][BUFFER] Replaced=%d | New=%d"),
            static_cast<int32>(PreviousPending),
            static_cast<int32>(PendingAction)
        );

        return;
    }

    ExecuteAction(Action);
}

void UARDungeonGridMovementComponent::ExecuteAction(const EARDungeonGridAction Action)
{
    if (bMovementLocked) return;
    switch (Action)
    {
    case EARDungeonGridAction::Forward: StartForwardStep(); break;
    case EARDungeonGridAction::TurnLeft: StartRotation(-1); break;
    case EARDungeonGridAction::TurnRight: StartRotation(1); break;
    case EARDungeonGridAction::TurnAround: StartRotation(2); break;
    case EARDungeonGridAction::Interact: InteractForward(); OnGridActionCompleted.Broadcast(Action); break;
    default: break;
    }
}


bool UARDungeonGridMovementComponent::StartForwardStep()
{
    AActor* Owner = GetOwner();
    if (!Owner) return false;

    const FIntPoint CurrentCoordinate = GridCoordinate;
    const FIntPoint NextCoordinate =
        GridCoordinate + GetFacingDelta();

    const FVector Start = Owner->GetActorLocation();
    const FVector Target = GetGridWorldLocation(NextCoordinate);

    float CapsuleRadius = 34.0f;
    float CapsuleHalfHeight = 88.0f;

    if (const UCapsuleComponent* Capsule =
        Owner->FindComponentByClass<UCapsuleComponent>())
    {
        CapsuleRadius = Capsule->GetScaledCapsuleRadius();
        CapsuleHalfHeight = Capsule->GetScaledCapsuleHalfHeight();
    }

    FCollisionQueryParams Params(
        SCENE_QUERY_STAT(ARDungeonGridMove),
        false,
        Owner
    );

    const FCollisionShape Shape =
        FCollisionShape::MakeCapsule(
            CapsuleRadius,
            CapsuleHalfHeight
        );

    FHitResult Hit;

    const bool bBlocked = GetWorld()->SweepSingleByChannel(
        Hit,
        Start,
        Target,
        Owner->GetActorQuat(),
        ECC_WorldStatic,
        Shape,
        Params
    );

    UE_LOG(
        LogTemp,
        Warning,
        TEXT("[GridMove][SWEEP] Result=%s | Grid=(%d,%d)->(%d,%d) | Start=%s | Target=%s | Radius=%.2f | HalfHeight=%.2f"),
        bBlocked ? TEXT("BLOCKED") : TEXT("CLEAR"),
        CurrentCoordinate.X,
        CurrentCoordinate.Y,
        NextCoordinate.X,
        NextCoordinate.Y,
        *Start.ToString(),
        *Target.ToString(),
        CapsuleRadius,
        CapsuleHalfHeight
    );

    if (bBlocked)
    {
        const UPrimitiveComponent* HitComponent = Hit.GetComponent();

        const UStaticMeshComponent* MeshComponent =
            Cast<UStaticMeshComponent>(HitComponent);

        const FString MeshPath =
            MeshComponent && MeshComponent->GetStaticMesh()
            ? MeshComponent->GetStaticMesh()->GetPathName()
            : TEXT("None");

        const FString ActorPath =
            Hit.GetActor()
            ? Hit.GetActor()->GetPathName()
            : TEXT("None");

        const FString CollisionProfile =
            HitComponent
            ? HitComponent->GetCollisionProfileName().ToString()
            : TEXT("None");

        UE_LOG(
            LogTemp,
            Warning,
            TEXT("[GridMove][HIT] Actor=%s | Mesh=%s | Component=%s | Profile=%s | Point=%s | Normal=%s | Time=%.3f | StartPenetrating=%d"),
            *ActorPath,
            *MeshPath,
            *GetNameSafe(HitComponent),
            *CollisionProfile,
            *Hit.ImpactPoint.ToString(),
            *Hit.ImpactNormal.ToString(),
            Hit.Time,
            Hit.bStartPenetrating
        );

        return false;
    }

    GridCoordinate = NextCoordinate;

    StartMotion(
        EARDungeonGridAction::Forward,
        Target,
        FRotator(0.0f, GetFacingYaw(), 0.0f)
    );

    return true;
}


void UARDungeonGridMovementComponent::StartRotation(const int32 QuarterTurns)
{
    AActor* Owner = GetOwner();
    if (!Owner) return;
    FacingIndex = (FacingIndex + QuarterTurns + 4) % 4;
    StartMotion(
        QuarterTurns == 2 ? EARDungeonGridAction::TurnAround : (QuarterTurns < 0 ? EARDungeonGridAction::TurnLeft : EARDungeonGridAction::TurnRight),
        GetGridWorldLocation(GridCoordinate),
        FRotator(0.0f, GetFacingYaw(), 0.0f));
}

void UARDungeonGridMovementComponent::StartMotion(
    const EARDungeonGridAction Action,
    const FVector& TargetLocation,
    const FRotator& TargetRotation)
{
    AActor* Owner = GetOwner();
    if (!Owner) return;
    ActiveAction = Action;
    MotionElapsed = 0.0f;
    MotionStartLocation = Owner->GetActorLocation();
    MotionTargetLocation = TargetLocation;
    MotionStartRotation = Owner->GetActorRotation();
    MotionTargetRotation = TargetRotation;
    bInMotion = true;
    SetComponentTickEnabled(true);
}

void UARDungeonGridMovementComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
    Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
    if (!bInMotion || !GetOwner()) return;

    MotionElapsed += DeltaTime;
    const float Alpha = MoveDuration <= KINDA_SMALL_NUMBER ? 1.0f : FMath::Clamp(MotionElapsed / MoveDuration, 0.0f, 1.0f);
    const float SmoothAlpha = FMath::InterpEaseInOut(0.0f, 1.0f, Alpha, 2.0f);
    GetOwner()->SetActorLocation(FMath::Lerp(MotionStartLocation, MotionTargetLocation, SmoothAlpha));
    GetOwner()->SetActorRotation(FMath::Lerp(MotionStartRotation, MotionTargetRotation, SmoothAlpha));
    if (Alpha >= 1.0f) FinishMotion();
}

void UARDungeonGridMovementComponent::FinishMotion()
{
    AActor* Owner = GetOwner();
    if (Owner)
    {
        Owner->SetActorLocation(MotionTargetLocation);
        Owner->SetActorRotation(MotionTargetRotation);
    }
    bInMotion = false;
    SetComponentTickEnabled(false);
    OnGridActionCompleted.Broadcast(ActiveAction);
    CheckEncounterAdjacency();

    const EARDungeonGridAction NextAction = PendingAction;
    PendingAction = EARDungeonGridAction::None;

    UE_LOG(
        LogTemp,
        Warning,
        TEXT("[GridMove][FINISH] Completed=%d | Next=%d | Grid=(%d,%d) | Location=%s | Locked=%d"),
        static_cast<int32>(ActiveAction),
        static_cast<int32>(NextAction),
        GridCoordinate.X,
        GridCoordinate.Y,
        GetOwner() ? *GetOwner()->GetActorLocation().ToString() : TEXT("None"),
        bMovementLocked
    );

    if (NextAction != EARDungeonGridAction::None && !bMovementLocked)
    {
        ExecuteAction(NextAction);
    }
}

void UARDungeonGridMovementComponent::InteractForward()
{
    AActor* Owner = GetOwner();
    if (!Owner || !GetWorld()) return;
    const FVector Start = Owner->GetActorLocation() + FVector(0.0f, 0.0f, 45.0f);
    const FVector Direction = FRotator(0.0f, GetFacingYaw(), 0.0f).Vector();
    const FVector End = Start + Direction * (GridCellSize * 1.05f);
    FCollisionQueryParams Params(SCENE_QUERY_STAT(ARDungeonInteract), false, Owner);
    FHitResult Hit;
    if (GetWorld()->LineTraceSingleByChannel(Hit, Start, End, ECC_Visibility, Params))
    {
        AActor* Target = Hit.GetActor();
        if (Target && Target->GetClass()->ImplementsInterface(UARDungeonGridInteractableInterface::StaticClass()) &&
            IARDungeonGridInteractableInterface::Execute_CanInteract(Target, Owner))
        {
            IARDungeonGridInteractableInterface::Execute_Interact(Target, Owner);
        }
    }
}

void UARDungeonGridMovementComponent::CheckEncounterAdjacency()
{
    if (!GetWorld() || bMovementLocked) return;
    for (TActorIterator<AARDungeonEncounterGroupActor> It(GetWorld()); It; ++It)
    {
        if (It->TryTriggerFromPlayerGrid(GridCoordinate))
        {
            bMovementLocked = true;
            OnEncounterDetected.Broadcast(*It);
            PendingAction = EARDungeonGridAction::None;
            return;
        }
    }
}
