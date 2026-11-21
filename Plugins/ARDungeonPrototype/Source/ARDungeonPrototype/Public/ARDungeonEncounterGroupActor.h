#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ARDungeonPrototypeTypes.h"
#include "ARDungeonEncounterGroupActor.generated.h"

class AARDungeonEncounterGroupActor;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FARDungeonEncounterEvent, AARDungeonEncounterGroupActor*, EncounterGroup);

UCLASS()
class ARDUNGEONPROTOTYPE_API AARDungeonEncounterGroupActor : public AActor
{
    GENERATED_BODY()
public:
    AARDungeonEncounterGroupActor();

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Encounter")
    TObjectPtr<UARDungeonEncounterDefinition> EncounterDefinition = nullptr;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Grid")
    FIntPoint GridCoordinate = FIntPoint::ZeroValue;

    UPROPERTY(BlueprintReadOnly, Category="Encounter")
    bool bTriggered = false;

    UPROPERTY(BlueprintReadOnly, Category="Encounter")
    bool bCompleted = false;

    UPROPERTY(BlueprintAssignable, Category="Encounter")
    FARDungeonEncounterEvent OnEncounterTriggered;

    UPROPERTY(BlueprintAssignable, Category="Encounter")
    FARDungeonEncounterEvent OnEncounterReset;

    UFUNCTION(BlueprintCallable, Category="ARDungeon|Encounter")
    bool TryTriggerFromPlayerGrid(FIntPoint PlayerGridCoordinate);

    UFUNCTION(BlueprintCallable, Category="ARDungeon|Encounter")
    void MarkEncounterCompleted();

    UFUNCTION(BlueprintCallable, Category="ARDungeon|Encounter")
    void ResetEncounter();

    UFUNCTION(BlueprintCallable, Category="ARDungeon|Encounter")
    void TriggerEncounter();
};
