#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "ARDungeonPrototypeTypes.h"

class AActor;
#include "ARDungeonPrototypeHUDWidget.generated.h"

class UCanvasPanel;
class UCanvasPanelSlot;
class UHorizontalBox;
class UVerticalBox;
class UProgressBar;
class UTextBlock;
class UButton;
class UBorder;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FARDungeonEndTurnRequestedEvent);

UCLASS()
class ARDUNGEONPROTOTYPE_API UARDungeonPrototypeHUDWidget : public UUserWidget
{
    GENERATED_BODY()
public:
    virtual void NativeConstruct() override;
    virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

    UPROPERTY(BlueprintAssignable, Category="ARDungeon HUD")
    FARDungeonEndTurnRequestedEvent OnEndTurnRequested;

    UFUNCTION(BlueprintCallable, Category="ARDungeon|HUD")
    void BindCombatParticipants(AActor* PlayerActor, const TArray<AActor*>& EnemyActors);

    UFUNCTION(BlueprintCallable, Category="ARDungeon|HUD")
    void SetPlayerTurnActive(bool bActive);

    UFUNCTION(BlueprintCallable, Category="ARDungeon|HUD")
    void SetTimingPreview(bool bVisible, float NormalizedProgress, FARDungeonTimingWindow DodgeWindow, FARDungeonTimingWindow ParryWindow);

private:
    UPROPERTY()
    TObjectPtr<AActor> Player;

    UPROPERTY()
    TArray<TObjectPtr<AActor>> EnemiesByTargetOrder;

    UPROPERTY()
    TObjectPtr<UCanvasPanel> RootCanvas;

    UPROPERTY()
    TObjectPtr<UHorizontalBox> EnemyBarsBox;

    UPROPERTY()
    TArray<TObjectPtr<UProgressBar>> EnemyBars;

    UPROPERTY()
    TArray<TObjectPtr<UTextBlock>> EnemyLabels;

    UPROPERTY()
    TObjectPtr<UProgressBar> PlayerHealthBar;

    UPROPERTY()
    TObjectPtr<UProgressBar> PlayerManaBar;

    UPROPERTY()
    TObjectPtr<UTextBlock> PlayerHealthText;

    UPROPERTY()
    TObjectPtr<UTextBlock> PlayerManaText;

    UPROPERTY()
    TObjectPtr<UButton> EndTurnButton;

    UPROPERTY()
    TObjectPtr<UCanvasPanel> TimingCanvas;

    UPROPERTY()
    TObjectPtr<UBorder> DodgeWindowBorder;

    UPROPERTY()
    TObjectPtr<UBorder> ParryWindowBorder;

    UPROPERTY()
    TObjectPtr<UBorder> TimingSliderBorder;

    UPROPERTY()
    TObjectPtr<UCanvasPanelSlot> DodgeWindowSlot;

    UPROPERTY()
    TObjectPtr<UCanvasPanelSlot> ParryWindowSlot;

    UPROPERTY()
    TObjectPtr<UCanvasPanelSlot> TimingSliderSlot;

    bool bPlayerTurnActive = false;
    float TimingProgress = 0.0f;

    void BuildWidgetTree();
    void UpdateHUDValues();
    void UpdateTimingLayout(const FARDungeonTimingWindow& DodgeWindow, const FARDungeonTimingWindow& ParryWindow);

    UFUNCTION()
    void HandleEndTurnClicked();
};
