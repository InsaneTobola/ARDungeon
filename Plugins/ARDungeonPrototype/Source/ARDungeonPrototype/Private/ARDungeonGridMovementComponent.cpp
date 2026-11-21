#include "ARDungeonGridMovementComponent.h"

#include "ARDungeonEncounterGroupActor.h"
#include "ARDungeonGridInteractableInterface.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/Actor.h"

UARDungeonGridMovementComponent::UARDungeonGridMovementComponent()
{
    PrimaryComponentTick.bCanEverTick = true;
}

void UARDungeonGridMovementComponent::BeginPlay()
{
    Super::BeginPlay();
    FacingIndex = (FacingIndex % 4 + 4) % 4;
    if (AActor* Owner = GetOwner())
    {
        Owner->SetActorLocation(GetGridWorldLocation(GridCoordinate));
        Owner->SetActorRotation(FRotator(0.0f, GetFacingYaw(), 0.0f));
    }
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

void UARDungeonGridMovementComponent::SubmitAction(const EARDungeonGridAction Action)
{
    if (Action == EARDungeonGridAction::None || bMovementLocked) return;
    if (bInMotion)
    {
        // One-slot latest-action buffer: every new input replaces the one waiting action.
        PendingAction = Action;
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

    const FIntPoint NextCoordinate = GridCoordinate + GetFacingDelta();
    const FVector Start = Owner->GetActorLocation();
    const FVector Target = GetGridWorldLocation(NextCoordinate);

    FCollisionQueryParams Params(SCENE_QUERY_STAT(ARDungeonGridMove), false, Owner);
    FCollisionShape Shape = FCollisionShape::MakeCapsule(34.0f, 88.0f);
    if (const UCapsuleComponent* Capsule = Owner->FindComponentByClass<UCapsuleComponent>())
    {
        Shape = FCollisionShape::MakeCapsule(Capsule->GetScaledCapsuleRadius(), Capsule->GetScaledCapsuleHalfHeight());
    }
    FHitResult Hit;
    const bool bBlocked = GetWorld()->SweepSingleByChannel(Hit, Start, Target, Owner->GetActorQuat(), ECC_WorldStatic, Shape, Params);
    if (bBlocked) return false; // Static walls stop movement; no approach animation is played.

    GridCoordinate = NextCoordinate;
    StartMotion(EARDungeonGridAction::Forward, Target, FRotator(0.0f, GetFacingYaw(), 0.0f));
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
    if (NextAction != EARDungeonGridAction::None && !bMovementLocked) ExecuteAction(NextAction);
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
