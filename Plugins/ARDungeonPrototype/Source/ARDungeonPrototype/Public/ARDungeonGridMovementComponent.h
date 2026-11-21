#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "ARDungeonPrototypeTypes.h"
#include "ARDungeonGridMovementComponent.generated.h"

class AARDungeonEncounterGroupActor;
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FARDungeonEncounterDetectedEvent, AARDungeonEncounterGroupActor*, EncounterGroup);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FARDungeonGridActionEvent, EARDungeonGridAction, Action);

UCLASS(ClassGroup=(ARDungeon), meta=(BlueprintSpawnableComponent))
class ARDUNGEONPROTOTYPE_API UARDungeonGridMovementComponent : public UActorComponent
{
    GENERATED_BODY()
public:
    UARDungeonGridMovementComponent();
    virtual void BeginPlay() override;
    virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Grid")
    float GridCellSize = 200.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Grid")
    float MoveDuration = 0.3f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Grid")
    FVector GridOrigin = FVector::ZeroVector;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Grid")
    FIntPoint GridCoordinate = FIntPoint::ZeroValue;

    // 0=North, 1=East, 2=South, 3=West.
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Grid")
    int32 FacingIndex = 0;

    UPROPERTY(BlueprintReadOnly, Category="Grid")
    bool bMovementLocked = false;

    UPROPERTY(BlueprintAssignable, Category="Grid Events")
    FARDungeonEncounterDetectedEvent OnEncounterDetected;

    UPROPERTY(BlueprintAssignable, Category="Grid Events")
    FARDungeonGridActionEvent OnGridActionCompleted;

    UFUNCTION(BlueprintCallable, Category="ARDungeon|Grid")
    void SubmitAction(EARDungeonGridAction Action);

    UFUNCTION(BlueprintCallable, Category="ARDungeon|Grid")
    void SetGridState(FIntPoint NewCoordinate, int32 NewFacingIndex, bool bSnapActorToGrid = true);

    UFUNCTION(BlueprintCallable, Category="ARDungeon|Grid")
    void SetMovementLocked(bool bLocked) { bMovementLocked = bLocked; }

    UFUNCTION(BlueprintPure, Category="ARDungeon|Grid")
    FVector GetGridWorldLocation(FIntPoint Coordinate) const;

    UFUNCTION(BlueprintCallable, Category="ARDungeon|Grid")
    void CheckEncounterAdjacency();

private:
    EARDungeonGridAction PendingAction = EARDungeonGridAction::None;
    EARDungeonGridAction ActiveAction = EARDungeonGridAction::None;
    bool bInMotion = false;
    float MotionElapsed = 0.0f;
    FVector MotionStartLocation = FVector::ZeroVector;
    FVector MotionTargetLocation = FVector::ZeroVector;
    FRotator MotionStartRotation = FRotator::ZeroRotator;
    FRotator MotionTargetRotation = FRotator::ZeroRotator;

    void ExecuteAction(EARDungeonGridAction Action);
    bool StartForwardStep();
    void StartRotation(int32 QuarterTurns);
    void StartMotion(EARDungeonGridAction Action, const FVector& TargetLocation, const FRotator& TargetRotation);
    void FinishMotion();
    void InteractForward();
    FIntPoint GetFacingDelta() const;
    float GetFacingYaw() const;
};
