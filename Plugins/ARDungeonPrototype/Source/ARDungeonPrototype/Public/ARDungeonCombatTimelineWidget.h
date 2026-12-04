#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "ARDungeonPrototypeTypes.h"
#include "ARDungeonCombatTimelineWidget.generated.h"

class AActor;
class UARDungeonActiveDefenseComponent;
class UCanvasPanelSlot;
class UARDungeonCombatManagerComponent;
class UCanvasPanel;
class UVerticalBox;
class UBorder;
class UImage;
class UTextBlock;

UCLASS()
class ARDUNGEONPROTOTYPE_API UARDungeonCombatTimelineWidget : public UUserWidget
{
    GENERATED_BODY()

public:
    virtual void NativeOnInitialized() override;
    virtual void NativeConstruct() override;
    virtual void NativeDestruct() override;

    UFUNCTION(BlueprintCallable, Category = "ARDungeon|Combat UI")
    void BindCombatManager(UARDungeonCombatManagerComponent* InCombatManager);

    UFUNCTION(BlueprintCallable, Category = "ARDungeon|Combat UI")
    void BindActiveDefense(UARDungeonActiveDefenseComponent* InDefenseComponent);
private:
    static constexpr int32 TimelineEntryCount = 4;

    UPROPERTY()
    TObjectPtr<UARDungeonCombatManagerComponent> CombatManager = nullptr;

    UPROPERTY()
    TObjectPtr<UCanvasPanel> RootCanvas = nullptr;

    UPROPERTY()
    TObjectPtr<UVerticalBox> TimelineList = nullptr;

    UPROPERTY()
    TArray<TObjectPtr<UBorder>> EntryBorders;

    UPROPERTY()
    TArray<TObjectPtr<UImage>> PortraitImages;

    UPROPERTY()
    TArray<TObjectPtr<UTextBlock>> EntryNumbers;

    UPROPERTY()
    TArray<TObjectPtr<UTextBlock>> NameLabels;

    UPROPERTY()
    TArray<TObjectPtr<UTextBlock>> StatusLabels;

    UPROPERTY()
    TObjectPtr<UARDungeonActiveDefenseComponent> ActiveDefenseComponent = nullptr;

    // Timing UI
    UPROPERTY()
    TObjectPtr<UCanvasPanel> TimingCanvas = nullptr;

    UPROPERTY()
    TObjectPtr<UBorder> DodgeWindowBorder = nullptr;

    UPROPERTY()
    TObjectPtr<UBorder> ParryWindowBorder = nullptr;

    UPROPERTY()
    TObjectPtr<UBorder> TimingSliderBorder = nullptr;

    UPROPERTY()
    TObjectPtr<UCanvasPanelSlot> DodgeWindowSlot = nullptr;

    UPROPERTY()
    TObjectPtr<UCanvasPanelSlot> ParryWindowSlot = nullptr;

    UPROPERTY()
    TObjectPtr<UCanvasPanelSlot> TimingSliderSlot = nullptr;

    FARDungeonTimingWindow ActiveDodgeWindow;
    FARDungeonTimingWindow ActiveParryWindow;

    float TimingProgress = 0.0f;

    void UpdateTimingLayout();

    UFUNCTION()
    void HandleTimingStarted(FARDungeonAttackHitDefinition Hit);

    UFUNCTION()
    void HandleTimingProgress(float NormalizedProgress);

    UFUNCTION()
    void HandleDefenseReactionResolved(
        EARDungeonReactionResult Result,
        float DamageToApply
    );
    
    void BuildWidgetTree();
    void RefreshTimeline();

    UFUNCTION()
    void HandleTurnStarted(AActor* Participant, int32 RoundNumber, bool bIsPlayerTurn);

    UFUNCTION()
    void HandleRoundStarted(int32 RoundNumber);

    UFUNCTION()
    void HandleCombatEnded(bool bPlayerWon);
    
    // Threat Indicators
    UPROPERTY()
    TArray<TObjectPtr<UBorder>> ThreatGlowBorders;
    
    UPROPERTY()
    TArray<TObjectPtr<UBorder>> ThreatCoreBorders;
    
    int32 ActiveThreatIndicatorIndex = INDEX_NONE;
    
    void BuildThreatIndicators();
    void HideThreatIndicators();
    void UpdateThreatIndicator();
};