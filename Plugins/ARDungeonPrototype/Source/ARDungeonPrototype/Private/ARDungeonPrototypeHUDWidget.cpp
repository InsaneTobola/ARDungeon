#include "ARDungeonPrototypeHUDWidget.h"

#include "ARDungeonParticipantComponent.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Components/ProgressBar.h"
#include "Components/TextBlock.h"
#include "Components/Button.h"
#include "Components/Border.h"
#include "Components/SizeBox.h"
#include "Blueprint/WidgetTree.h"

void UARDungeonPrototypeHUDWidget::NativeConstruct()
{
    Super::NativeConstruct();
    BuildWidgetTree();
    UpdateHUDValues();
}

void UARDungeonPrototypeHUDWidget::BuildWidgetTree()
{
    if (!WidgetTree || RootCanvas) return;
    RootCanvas = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("ARDungeonRoot"));
    WidgetTree->RootWidget = RootCanvas;

    EnemyBarsBox = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("EnemyBars"));
    UCanvasPanelSlot* EnemySlot = RootCanvas->AddChildToCanvas(EnemyBarsBox);
    EnemySlot->SetAnchors(FAnchors(0.0f, 0.0f, 1.0f, 0.0f));
    EnemySlot->SetOffsets(FMargin(28.0f, 22.0f, -28.0f, 100.0f));

    for (int32 Index = 0; Index < 4; ++Index)
    {
        UVerticalBox* EnemyCard = WidgetTree->ConstructWidget<UVerticalBox>();
        UTextBlock* Label = WidgetTree->ConstructWidget<UTextBlock>();
        Label->SetText(FText::FromString(FString::Printf(TEXT("Enemy %d — empty"), Index + 1)));
        Label->SetJustification(ETextJustify::Center);
        UProgressBar* Bar = WidgetTree->ConstructWidget<UProgressBar>();
        Bar->SetPercent(0.0f);
        Bar->SetFillColorAndOpacity(FLinearColor(0.75f, 0.12f, 0.10f, 1.0f));
        EnemyCard->AddChildToVerticalBox(Label);
        EnemyCard->AddChildToVerticalBox(Bar);
        UHorizontalBoxSlot* CardSlot = EnemyBarsBox->AddChildToHorizontalBox(EnemyCard);
        CardSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
        CardSlot->SetPadding(FMargin(8.0f, 0.0f));
        EnemyBars.Add(Bar);
        EnemyLabels.Add(Label);
    }

    UVerticalBox* PlayerPanel = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("PlayerPanel"));
    UCanvasPanelSlot* PlayerSlot = RootCanvas->AddChildToCanvas(PlayerPanel);
    PlayerSlot->SetAnchors(FAnchors(1.0f, 1.0f));
    PlayerSlot->SetAlignment(FVector2D(1.0f, 1.0f));
    PlayerSlot->SetPosition(FVector2D(-28.0f, -28.0f));
    PlayerSlot->SetSize(FVector2D(260.0f, 138.0f));

    PlayerHealthText = WidgetTree->ConstructWidget<UTextBlock>();
    PlayerHealthText->SetText(FText::FromString(TEXT("HP 0 / 0")));
    PlayerPanel->AddChildToVerticalBox(PlayerHealthText);
    PlayerHealthBar = WidgetTree->ConstructWidget<UProgressBar>();
    PlayerHealthBar->SetFillColorAndOpacity(FLinearColor(0.12f, 0.75f, 0.22f, 1.0f));
    PlayerPanel->AddChildToVerticalBox(PlayerHealthBar);

    PlayerManaText = WidgetTree->ConstructWidget<UTextBlock>();
    PlayerManaText->SetText(FText::FromString(TEXT("Mana 0 / 0")));
    PlayerPanel->AddChildToVerticalBox(PlayerManaText);
    PlayerManaBar = WidgetTree->ConstructWidget<UProgressBar>();
    PlayerManaBar->SetFillColorAndOpacity(FLinearColor(0.15f, 0.35f, 0.95f, 1.0f));
    PlayerPanel->AddChildToVerticalBox(PlayerManaBar);

    EndTurnButton = WidgetTree->ConstructWidget<UButton>();
    UTextBlock* EndTurnLabel = WidgetTree->ConstructWidget<UTextBlock>();
    EndTurnLabel->SetText(FText::FromString(TEXT("END TURN")));
    EndTurnLabel->SetJustification(ETextJustify::Center);
    EndTurnButton->AddChild(EndTurnLabel);
    PlayerPanel->AddChildToVerticalBox(EndTurnButton);
    EndTurnButton->OnClicked.AddDynamic(this, &UARDungeonPrototypeHUDWidget::HandleEndTurnClicked);

    TimingCanvas = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("TimingBar"));
    UCanvasPanelSlot* TimingRootSlot = RootCanvas->AddChildToCanvas(TimingCanvas);
    TimingRootSlot->SetAnchors(FAnchors(0.5f, 1.0f));
    TimingRootSlot->SetAlignment(FVector2D(0.5f, 1.0f));
    TimingRootSlot->SetPosition(FVector2D(0.0f, -165.0f));
    TimingRootSlot->SetSize(FVector2D(520.0f, 32.0f));

    UBorder* TimingBackground = WidgetTree->ConstructWidget<UBorder>();
    TimingBackground->SetBrushColor(FLinearColor(0.12f, 0.12f, 0.12f, 0.92f));
    UCanvasPanelSlot* BackgroundSlot = TimingCanvas->AddChildToCanvas(TimingBackground);
    BackgroundSlot->SetPosition(FVector2D(0.0f, 0.0f));
    BackgroundSlot->SetSize(FVector2D(520.0f, 32.0f));

    DodgeWindowBorder = WidgetTree->ConstructWidget<UBorder>();
    DodgeWindowBorder->SetBrushColor(FLinearColor(1.0f, 0.78f, 0.05f, 0.75f));
    DodgeWindowSlot = TimingCanvas->AddChildToCanvas(DodgeWindowBorder);

    ParryWindowBorder = WidgetTree->ConstructWidget<UBorder>();
    ParryWindowBorder->SetBrushColor(FLinearColor(0.12f, 0.85f, 0.26f, 0.9f));
    ParryWindowSlot = TimingCanvas->AddChildToCanvas(ParryWindowBorder);

    TimingSliderBorder = WidgetTree->ConstructWidget<UBorder>();
    TimingSliderBorder->SetBrushColor(FLinearColor::White);
    TimingSliderSlot = TimingCanvas->AddChildToCanvas(TimingSliderBorder);
    TimingCanvas->SetVisibility(ESlateVisibility::Collapsed);
}

void UARDungeonPrototypeHUDWidget::BindCombatParticipants(AActor* PlayerActor, const TArray<AActor*>& EnemyActors)
{
    Player = PlayerActor;
    EnemiesByTargetOrder.SetNum(4);
    for (AActor* Enemy : EnemyActors)
    {
        if (!IsValid(Enemy)) continue;
        if (const UARDungeonParticipantComponent* Participant = Enemy->FindComponentByClass<UARDungeonParticipantComponent>())
        {
            const int32 TargetSlot = FMath::Clamp(Participant->TargetOrder, 1, 4) - 1;
            EnemiesByTargetOrder[TargetSlot] = Enemy;
        }
    }
    UpdateHUDValues();
}

void UARDungeonPrototypeHUDWidget::SetPlayerTurnActive(const bool bActive)
{
    bPlayerTurnActive = bActive;
    if (EndTurnButton) EndTurnButton->SetIsEnabled(bActive);
}

void UARDungeonPrototypeHUDWidget::SetTimingPreview(
    const bool bVisible,
    const float NormalizedProgress,
    const FARDungeonTimingWindow DodgeWindow,
    const FARDungeonTimingWindow ParryWindow)
{
    if (!TimingCanvas) return;
    TimingCanvas->SetVisibility(bVisible ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
    TimingProgress = FMath::Clamp(NormalizedProgress, 0.0f, 1.0f);
    UpdateTimingLayout(DodgeWindow, ParryWindow);
}

void UARDungeonPrototypeHUDWidget::UpdateTimingLayout(const FARDungeonTimingWindow& DodgeWindow, const FARDungeonTimingWindow& ParryWindow)
{
    constexpr float BarWidth = 520.0f;
    constexpr float BarHeight = 32.0f;
    if (DodgeWindowSlot)
    {
        DodgeWindowSlot->SetPosition(FVector2D(FMath::Clamp(DodgeWindow.Start, 0.0f, 1.0f) * BarWidth, 0.0f));
        DodgeWindowSlot->SetSize(FVector2D(FMath::Max(0.0f, DodgeWindow.End - DodgeWindow.Start) * BarWidth, BarHeight));
    }
    if (ParryWindowSlot)
    {
        ParryWindowSlot->SetPosition(FVector2D(FMath::Clamp(ParryWindow.Start, 0.0f, 1.0f) * BarWidth, 0.0f));
        ParryWindowSlot->SetSize(FVector2D(FMath::Max(0.0f, ParryWindow.End - ParryWindow.Start) * BarWidth, BarHeight));
    }
    if (TimingSliderSlot)
    {
        TimingSliderSlot->SetPosition(FVector2D(TimingProgress * BarWidth - 2.0f, 0.0f));
        TimingSliderSlot->SetSize(FVector2D(4.0f, BarHeight));
    }
}

void UARDungeonPrototypeHUDWidget::NativeTick(const FGeometry& MyGeometry, const float InDeltaTime)
{
    Super::NativeTick(MyGeometry, InDeltaTime);
    UpdateHUDValues();
}

void UARDungeonPrototypeHUDWidget::UpdateHUDValues()
{
    if (IsValid(Player))
    {
        if (const UARDungeonParticipantComponent* Stats = Player->FindComponentByClass<UARDungeonParticipantComponent>())
        {
            const float MaxHP = FMath::Max(1.0f, Stats->GetMaxHealth());
            const float MaxMP = FMath::Max(1.0f, Stats->GetMaxMana());
            if (PlayerHealthBar) PlayerHealthBar->SetPercent(FMath::Clamp(Stats->GetHealth() / MaxHP, 0.0f, 1.0f));
            if (PlayerManaBar) PlayerManaBar->SetPercent(FMath::Clamp(Stats->GetMana() / MaxMP, 0.0f, 1.0f));
            if (PlayerHealthText) PlayerHealthText->SetText(FText::FromString(FString::Printf(TEXT("HP %.0f / %.0f"), Stats->GetHealth(), MaxHP)));
            if (PlayerManaText) PlayerManaText->SetText(FText::FromString(FString::Printf(TEXT("MANA %.0f / %.0f"), Stats->GetMana(), MaxMP)));
        }
    }

    for (int32 Index = 0; Index < 4; ++Index)
    {
        AActor* Enemy = EnemiesByTargetOrder.IsValidIndex(Index) ? EnemiesByTargetOrder[Index].Get() : nullptr;
        if (!IsValid(Enemy))
        {
            if (EnemyLabels.IsValidIndex(Index) && EnemyLabels[Index]) EnemyLabels[Index]->SetText(FText::FromString(FString::Printf(TEXT("Slot %d — empty"), Index + 1)));
            if (EnemyBars.IsValidIndex(Index) && EnemyBars[Index]) EnemyBars[Index]->SetPercent(0.0f);
            continue;
        }
        if (const UARDungeonParticipantComponent* Stats = Enemy->FindComponentByClass<UARDungeonParticipantComponent>())
        {
            const float MaxHP = FMath::Max(1.0f, Stats->GetMaxHealth());
            const float HP = FMath::Clamp(Stats->GetHealth(), 0.0f, MaxHP);
            if (EnemyBars.IsValidIndex(Index) && EnemyBars[Index]) EnemyBars[Index]->SetPercent(HP / MaxHP);
            if (EnemyLabels.IsValidIndex(Index) && EnemyLabels[Index])
            {
                EnemyLabels[Index]->SetText(FText::FromString(HP <= 0.0f
                    ? FString::Printf(TEXT("Enemy %d — defeated"), Index + 1)
                    : FString::Printf(TEXT("Enemy %d  %.0f / %.0f"), Index + 1, HP, MaxHP)));
            }
        }
    }
}

void UARDungeonPrototypeHUDWidget::HandleEndTurnClicked()
{
    if (bPlayerTurnActive) OnEndTurnRequested.Broadcast();
}
