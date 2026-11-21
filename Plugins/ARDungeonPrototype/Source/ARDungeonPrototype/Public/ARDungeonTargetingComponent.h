#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "ARDungeonPrototypeTypes.h"

class AActor;
#include "ARDungeonTargetingComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_FourParams(FARDungeonSpellTargetConfirmedEvent, EARDungeonTargetMode, Mode, AActor*, SingleTarget, const TArray<int32>&, TargetOrders, FGameplayTag, BodyPartTag);

UCLASS(ClassGroup=(ARDungeon), meta=(BlueprintSpawnableComponent))
class ARDUNGEONPROTOTYPE_API UARDungeonTargetingComponent : public UActorComponent
{
    GENERATED_BODY()
public:
    UARDungeonTargetingComponent();

    UPROPERTY(BlueprintAssignable, Category="Targeting")
    FARDungeonSpellTargetConfirmedEvent OnSpellTargetConfirmed;

    UFUNCTION(BlueprintCallable, Category="ARDungeon|Targeting")
    void BeginTargeting(UARDungeonSpellDefinition* Spell, int32 ConfiguredSlotCount, const TArray<int32>& LivingTargetOrders);

    UFUNCTION(BlueprintCallable, Category="ARDungeon|Targeting")
    void SetHoveredTargetOrder(int32 TargetOrder);

    UFUNCTION(BlueprintPure, Category="ARDungeon|Targeting")
    TArray<int32> GetPreviewTargetOrders() const;

    UFUNCTION(BlueprintCallable, Category="ARDungeon|Targeting")
    bool ConfirmHoveredAOE();

    UFUNCTION(BlueprintCallable, Category="ARDungeon|Targeting")
    bool ConfirmBodyPartTarget(AActor* Enemy, FGameplayTag BodyPartTag);

    UFUNCTION(BlueprintCallable, Category="ARDungeon|Targeting")
    bool ConfirmAutomaticTarget();

    UFUNCTION(BlueprintCallable, Category="ARDungeon|Targeting")
    void CancelTargeting();

    UFUNCTION(BlueprintPure, Category="ARDungeon|Targeting")
    bool IsTargetingActive() const { return bTargetingActive; }

    UFUNCTION(BlueprintPure, Category="ARDungeon|Targeting")
    EARDungeonTargetMode GetCurrentTargetMode() const { return CurrentMode; }

private:
    UPROPERTY()
    TObjectPtr<UARDungeonSpellDefinition> ActiveSpell = nullptr;

    TArray<int32> LivingSlots;
    int32 ConfiguredSlotCount = 0;
    int32 HoveredTargetOrder = 1;
    EARDungeonTargetMode CurrentMode = EARDungeonTargetMode::NoTarget;
    bool bTargetingActive = false;
};
