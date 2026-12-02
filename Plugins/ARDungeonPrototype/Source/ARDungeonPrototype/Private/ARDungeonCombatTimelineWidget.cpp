#include "ARDungeonCombatTimelineWidget.h"


#include "ARDungeonCombatManagerComponent.h"
#include "ARDungeonParticipantComponent.h"
#include "ARDungeonActiveDefenseComponent.h"
#include "Components/SizeBox.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/Border.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Border.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"

#include "Blueprint/WidgetTree.h"

void UARDungeonCombatTimelineWidget::NativeOnInitialized()
{
    Super::NativeOnInitialized();

    BuildWidgetTree();

    UE_LOG(
        LogTemp,
        Warning,
        TEXT("[Combat UI] Widget Tree initialized. RootCanvas: %s"),
        *GetNameSafe(RootCanvas)
    );
}

void UARDungeonCombatTimelineWidget::NativeConstruct()
{
    if (ActiveDefenseComponent)
    {
        ActiveDefenseComponent->OnTimingStarted.RemoveDynamic(
            this,
            &UARDungeonCombatTimelineWidget::HandleTimingStarted
        );

        ActiveDefenseComponent->OnTimingProgress.RemoveDynamic(
            this,
            &UARDungeonCombatTimelineWidget::HandleTimingProgress
        );

        ActiveDefenseComponent->OnDefenseReactionResolved.RemoveDynamic(
            this,
            &UARDungeonCombatTimelineWidget::HandleDefenseReactionResolved
        );
    }
    Super::NativeConstruct();

    RefreshTimeline();
}

void UARDungeonCombatTimelineWidget::NativeDestruct()
{
    if (CombatManager)
    {
        CombatManager->OnTurnStarted.RemoveDynamic(
            this,
            &UARDungeonCombatTimelineWidget::HandleTurnStarted
        );

        CombatManager->OnRoundStarted.RemoveDynamic(
            this,
            &UARDungeonCombatTimelineWidget::HandleRoundStarted
        );

        CombatManager->OnCombatEnded.RemoveDynamic(
            this,
            &UARDungeonCombatTimelineWidget::HandleCombatEnded
        );
    }

    Super::NativeDestruct();
}

void UARDungeonCombatTimelineWidget::BuildWidgetTree()
{
    if (!WidgetTree || RootCanvas)
    {
        return;
    }

    RootCanvas = WidgetTree->ConstructWidget<UCanvasPanel>(
        UCanvasPanel::StaticClass(),
        TEXT("CombatTimelineRoot")
    );

    WidgetTree->RootWidget = RootCanvas;

    TimelineList = WidgetTree->ConstructWidget<UVerticalBox>(
        UVerticalBox::StaticClass(),
        TEXT("CombatTimelineList")
    );

    UCanvasPanelSlot* RootSlot =
        RootCanvas->AddChildToCanvas(TimelineList);

    RootSlot->SetAnchors(FAnchors(0.0f, 0.0f));
    RootSlot->SetPosition(FVector2D(28.0f, 140.0f));
    RootSlot->SetSize(FVector2D(230.0f, 280.0f));

    for (int32 Index = 0; Index < TimelineEntryCount; ++Index)
    {
        UBorder* EntryBorder =
            WidgetTree->ConstructWidget<UBorder>();

        EntryBorder->SetBrushColor(
            FLinearColor(0.025f, 0.035f, 0.05f, 0.88f)
        );

        EntryBorder->SetPadding(FMargin(7.0f));

        UHorizontalBox* EntryContent =
            WidgetTree->ConstructWidget<UHorizontalBox>();

        EntryBorder->SetContent(EntryContent);

        USizeBox* PortraitSizeBox =
    WidgetTree->ConstructWidget<USizeBox>();

        PortraitSizeBox->SetWidthOverride(52.0f);
        PortraitSizeBox->SetHeightOverride(52.0f);

        UImage* Portrait =
            WidgetTree->ConstructWidget<UImage>();

        Portrait->SetBrushSize(FVector2D(52.0f, 52.0f));

        PortraitSizeBox->SetContent(Portrait);

        UHorizontalBoxSlot* PortraitSlot =
            EntryContent->AddChildToHorizontalBox(PortraitSizeBox);

        PortraitSlot->SetPadding(FMargin(0.0f, 0.0f, 10.0f, 0.0f));
        PortraitSlot->SetVerticalAlignment(VAlign_Center);

        UVerticalBox* TextContainer =
            WidgetTree->ConstructWidget<UVerticalBox>();

        EntryContent->AddChildToHorizontalBox(TextContainer);

        UTextBlock* NumberLabel =
            WidgetTree->ConstructWidget<UTextBlock>();

        NumberLabel->SetColorAndOpacity(
            FSlateColor(FLinearColor(0.65f, 0.68f, 0.72f))
        );
        FSlateFontInfo NumberFont = NumberLabel->GetFont();
        NumberFont.Size = 13;
        NumberFont.TypefaceFontName = FName(TEXT("Regular"));
        NumberLabel->SetFont(NumberFont);

        TextContainer->AddChildToVerticalBox(NumberLabel);

        UTextBlock* NameLabel =
            WidgetTree->ConstructWidget<UTextBlock>();

        NameLabel->SetColorAndOpacity(
            FSlateColor(FLinearColor::White)
        );

        TextContainer->AddChildToVerticalBox(NameLabel);

        FSlateFontInfo NameFont = NameLabel->GetFont();
        NameFont.Size = 16;
        NameFont.TypefaceFontName = FName(TEXT("Regular"));
        NameLabel->SetFont(NameFont);
        
        UTextBlock* StatusLabel =
            WidgetTree->ConstructWidget<UTextBlock>();

        StatusLabel->SetColorAndOpacity(
            FSlateColor(FLinearColor(1.0f, 0.75f, 0.2f))
        );

        TextContainer->AddChildToVerticalBox(StatusLabel);

        FSlateFontInfo StatusFont = StatusLabel->GetFont();
        StatusFont.Size = 12;
        StatusFont.TypefaceFontName = FName(TEXT("Regular"));
        StatusLabel->SetFont(StatusFont);
        
        UVerticalBoxSlot* EntrySlot =
            TimelineList->AddChildToVerticalBox(EntryBorder);

        EntrySlot->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 7.0f));

        EntryBorders.Add(EntryBorder);
        PortraitImages.Add(Portrait);
        EntryNumbers.Add(NumberLabel);
        NameLabels.Add(NameLabel);
        StatusLabels.Add(StatusLabel);
    }
    // Timing bar canvas
    TimingCanvas = WidgetTree->ConstructWidget<UCanvasPanel>(
        UCanvasPanel::StaticClass(),
        TEXT("CombatTimingCanvas")
    );

    UCanvasPanelSlot* TimingRootSlot =
        RootCanvas->AddChildToCanvas(TimingCanvas);

    TimingRootSlot->SetAnchors(FAnchors(0.5f, 1.0f));
    TimingRootSlot->SetAlignment(FVector2D(0.5f, 1.0f));
    TimingRootSlot->SetPosition(FVector2D(0.0f, -110.0f));
    TimingRootSlot->SetSize(FVector2D(500.0f, 28.0f));

    // Background
    UBorder* TimingBackground =
        WidgetTree->ConstructWidget<UBorder>();

    TimingBackground->SetBrushColor(
        FLinearColor(0.08f, 0.08f, 0.08f, 0.95f)
    );

    UCanvasPanelSlot* BackgroundSlot =
        TimingCanvas->AddChildToCanvas(TimingBackground);

    BackgroundSlot->SetPosition(FVector2D(0.0f, 0.0f));
    BackgroundSlot->SetSize(FVector2D(500.0f, 28.0f));

    // Dodge window - yellow
    DodgeWindowBorder =
        WidgetTree->ConstructWidget<UBorder>();

    DodgeWindowBorder->SetBrushColor(
        FLinearColor(1.0f, 0.76f, 0.05f, 0.85f)
    );

    DodgeWindowSlot =
        TimingCanvas->AddChildToCanvas(DodgeWindowBorder);

    // Parry window - green
    ParryWindowBorder =
        WidgetTree->ConstructWidget<UBorder>();

    ParryWindowBorder->SetBrushColor(
        FLinearColor(0.10f, 0.85f, 0.25f, 0.95f)
    );

    ParryWindowSlot =
        TimingCanvas->AddChildToCanvas(ParryWindowBorder);

    // Moving slider - white
    TimingSliderBorder =
        WidgetTree->ConstructWidget<UBorder>();

    TimingSliderBorder->SetBrushColor(FLinearColor::White);

    TimingSliderSlot =
        TimingCanvas->AddChildToCanvas(TimingSliderBorder);

    TimingCanvas->SetVisibility(ESlateVisibility::Collapsed);
}

void UARDungeonCombatTimelineWidget::BindCombatManager(
    UARDungeonCombatManagerComponent* InCombatManager)
{
    if (CombatManager)
    {
        CombatManager->OnTurnStarted.RemoveDynamic(
            this,
            &UARDungeonCombatTimelineWidget::HandleTurnStarted
        );

        CombatManager->OnRoundStarted.RemoveDynamic(
            this,
            &UARDungeonCombatTimelineWidget::HandleRoundStarted
        );

        CombatManager->OnCombatEnded.RemoveDynamic(
            this,
            &UARDungeonCombatTimelineWidget::HandleCombatEnded
        );
    }

    CombatManager = InCombatManager;

    if (CombatManager)
    {
        CombatManager->OnTurnStarted.AddDynamic(
            this,
            &UARDungeonCombatTimelineWidget::HandleTurnStarted
        );

        CombatManager->OnRoundStarted.AddDynamic(
            this,
            &UARDungeonCombatTimelineWidget::HandleRoundStarted
        );

        CombatManager->OnCombatEnded.AddDynamic(
            this,
            &UARDungeonCombatTimelineWidget::HandleCombatEnded
        );
    }

    RefreshTimeline();
}

void UARDungeonCombatTimelineWidget::RefreshTimeline()
{
    if (!CombatManager)
    {
        return;
    }

    const TArray<AActor*> UpcomingActors =
        CombatManager->GetUpcomingTurnOrder(TimelineEntryCount);

    AActor* CurrentActor = CombatManager->GetCurrentParticipant();

    for (int32 Index = 0; Index < TimelineEntryCount; ++Index)
    {
        if (!EntryBorders.IsValidIndex(Index))
        {
            continue;
        }

        if (!UpcomingActors.IsValidIndex(Index) ||
            !IsValid(UpcomingActors[Index]))
        {
            EntryBorders[Index]->SetVisibility(
                ESlateVisibility::Collapsed
            );

            continue;
        }

        AActor* Actor = UpcomingActors[Index];

        EntryBorders[Index]->SetVisibility(
            ESlateVisibility::Visible
        );

        const UARDungeonParticipantComponent* Participant =
            Actor->FindComponentByClass<UARDungeonParticipantComponent>();

        const bool bIsCurrent = Actor == CurrentActor;

        EntryBorders[Index]->SetBrushColor(
            bIsCurrent
            ? FLinearColor(0.24f, 0.17f, 0.055f, 0.96f)
            : FLinearColor(0.025f, 0.035f, 0.05f, 0.88f)
        );

        if (Participant && Participant->TurnPortrait)
        {
            PortraitImages[Index]->SetBrushFromTexture(
     Participant->TurnPortrait,
     false
 );

            PortraitImages[Index]->SetDesiredSizeOverride(
                FVector2D(48.0f, 48.0f)
            );

            PortraitImages[Index]->SetVisibility(
                ESlateVisibility::Visible
            );
        }
        else
        {
            PortraitImages[Index]->SetVisibility(
                ESlateVisibility::Collapsed
            );
        }

        EntryNumbers[Index]->SetText(
            FText::FromString(
                FString::Printf(TEXT("%02d"), Index + 1)
            )
        );

        FText DisplayName;

        if (Participant && !Participant->TurnDisplayName.IsEmpty())
        {
            DisplayName = Participant->TurnDisplayName;
        }
        else if (Participant && Participant->bIsPlayer)
        {
            DisplayName = FText::FromString(TEXT("Character"));
        }
        else
        {
            DisplayName = Actor->GetClass()->GetDisplayNameText();
        }

        NameLabels[Index]->SetText(DisplayName);

        StatusLabels[Index]->SetText(
            bIsCurrent
            ? FText::FromString(TEXT("YOUR TURN"))
            : FText::GetEmpty()
        );
    }
}

void UARDungeonCombatTimelineWidget::HandleTurnStarted(
    AActor* Participant,
    int32 RoundNumber,
    bool bIsPlayerTurn)
{
    RefreshTimeline();
}

void UARDungeonCombatTimelineWidget::HandleRoundStarted(int32 RoundNumber)
{
    RefreshTimeline();
}

void UARDungeonCombatTimelineWidget::HandleCombatEnded(bool bPlayerWon)
{
    SetVisibility(ESlateVisibility::Collapsed);
}

void UARDungeonCombatTimelineWidget::UpdateTimingLayout()
{
    constexpr float BarWidth = 500.0f;
    constexpr float BarHeight = 28.0f;

    if (!DodgeWindowSlot ||
        !ParryWindowSlot ||
        !TimingSliderSlot)
    {
        return;
    }

    const float DodgeStart =
        FMath::Clamp(ActiveDodgeWindow.Start, 0.0f, 1.0f);

    const float DodgeEnd =
        FMath::Clamp(ActiveDodgeWindow.End, DodgeStart, 1.0f);

    const float ParryStart =
        FMath::Clamp(ActiveParryWindow.Start, 0.0f, 1.0f);

    const float ParryEnd =
        FMath::Clamp(ActiveParryWindow.End, ParryStart, 1.0f);

    // Dodge window
    DodgeWindowSlot->SetPosition(
        FVector2D(DodgeStart * BarWidth, 0.0f)
    );

    DodgeWindowSlot->SetSize(
        FVector2D(
            (DodgeEnd - DodgeStart) * BarWidth,
            BarHeight
        )
    );

    // Parry window
    ParryWindowSlot->SetPosition(
        FVector2D(ParryStart * BarWidth, 0.0f)
    );

    ParryWindowSlot->SetSize(
        FVector2D(
            (ParryEnd - ParryStart) * BarWidth,
            BarHeight
        )
    );

    // Moving slider
    TimingSliderSlot->SetPosition(
        FVector2D(TimingProgress * BarWidth - 2.0f, 0.0f)
    );

    TimingSliderSlot->SetSize(
        FVector2D(4.0f, BarHeight)
    );
}

void UARDungeonCombatTimelineWidget::HandleTimingStarted(
    FARDungeonAttackHitDefinition Hit)
{
    ActiveDodgeWindow = Hit.DodgeWindow;
    ActiveParryWindow = Hit.ParryWindow;

    TimingProgress = 0.0f;

    if (TimingCanvas)
    {
        TimingCanvas->SetVisibility(
            ESlateVisibility::HitTestInvisible
        );
    }

    UpdateTimingLayout();

    UE_LOG(
        LogTemp,
        Log,
        TEXT("[Combat UI] Timing started. Dodge: %.2f-%.2f | Parry: %.2f-%.2f"),
        Hit.DodgeWindow.Start,
        Hit.DodgeWindow.End,
        Hit.ParryWindow.Start,
        Hit.ParryWindow.End
    );
}

void UARDungeonCombatTimelineWidget::HandleTimingProgress(
    const float NormalizedProgress)
{
    TimingProgress = FMath::Clamp(
        NormalizedProgress,
        0.0f,
        1.0f
    );

    UpdateTimingLayout();
}

void UARDungeonCombatTimelineWidget::HandleDefenseReactionResolved(
    const EARDungeonReactionResult Result,
    const float DamageToApply)
{
    if (TimingCanvas)
    {
        TimingCanvas->SetVisibility(
            ESlateVisibility::Collapsed
        );
    }

    UE_LOG(
        LogTemp,
        Log,
        TEXT("[Combat UI] Defense resolved. Result: %d | Damage: %.2f"),
        static_cast<int32>(Result),
        DamageToApply
    );
}

void UARDungeonCombatTimelineWidget::BindActiveDefense(
    UARDungeonActiveDefenseComponent* InDefenseComponent)
{
    if (ActiveDefenseComponent)
    {
        ActiveDefenseComponent->OnTimingStarted.RemoveDynamic(
            this,
            &UARDungeonCombatTimelineWidget::HandleTimingStarted
        );

        ActiveDefenseComponent->OnTimingProgress.RemoveDynamic(
            this,
            &UARDungeonCombatTimelineWidget::HandleTimingProgress
        );

        ActiveDefenseComponent->OnDefenseReactionResolved.RemoveDynamic(
            this,
            &UARDungeonCombatTimelineWidget::HandleDefenseReactionResolved
        );
    }

    ActiveDefenseComponent = InDefenseComponent;

    if (!ActiveDefenseComponent)
    {
        UE_LOG(
            LogTemp,
            Warning,
            TEXT("[Combat UI] ActiveDefenseComponent not found.")
        );

        return;
    }

    ActiveDefenseComponent->OnTimingStarted.AddDynamic(
        this,
        &UARDungeonCombatTimelineWidget::HandleTimingStarted
    );

    ActiveDefenseComponent->OnTimingProgress.AddDynamic(
        this,
        &UARDungeonCombatTimelineWidget::HandleTimingProgress
    );

    ActiveDefenseComponent->OnDefenseReactionResolved.AddDynamic(
        this,
        &UARDungeonCombatTimelineWidget::HandleDefenseReactionResolved
    );

    UE_LOG(
        LogTemp,
        Log,
        TEXT("[Combat UI] ActiveDefenseComponent successfully bound.")
    );
}