#include "ARDungeonEncounterFlowComponent.h"

#include "ARDungeonEncounterGroupActor.h"
#include "ARDungeonActiveDefenseComponent.h"
#include "ARDungeonGridMovementComponent.h"
#include "ARDungeonCombatManagerComponent.h"
#include "ARDungeonParticipantComponent.h"
#include "ARDungeonEnemyAIComponent.h"
#include "ARDungeonStatusComponent.h"
#include "ARDungeonWeakPointComponent.h"
#include "ARDungeonCheckpointSubsystem.h"
#include "AARDungeonCombatArenaActor.h"
#include "ARDungeonCombatTimelineWidget.h"
#include "Blueprint/UserWidget.h"
#include "TimerManager.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/GameStateBase.h"
#include "Kismet/GameplayStatics.h"
#include "EngineUtils.h"

UARDungeonEncounterFlowComponent::UARDungeonEncounterFlowComponent()
{
    PrimaryComponentTick.bCanEverTick = false;
    
    CombatTimelineWidgetClass =
     UARDungeonCombatTimelineWidget::StaticClass();
}

void UARDungeonEncounterFlowComponent::BeginPlay()
{
    Super::BeginPlay();
    if (!CombatManager && GetWorld() && GetWorld()->GetGameState())
    {
        CombatManager = GetWorld()->GetGameState()->FindComponentByClass<UARDungeonCombatManagerComponent>();
    }
    if (AActor* Owner = GetOwner())
    {
        GridMovement = Owner->FindComponentByClass<UARDungeonGridMovementComponent>();
        if (GridMovement)
        {
            GridMovement->OnEncounterDetected.AddDynamic(this, &UARDungeonEncounterFlowComponent::HandleEncounterDetected);
        }
    }
    if (GetWorld() && GetWorld()->GetGameInstance())
    {
        CheckpointSubsystem = GetWorld()->GetGameInstance()->GetSubsystem<UARDungeonCheckpointSubsystem>();
        if (CheckpointSubsystem)
        {
            CheckpointSubsystem->OnCheckpointRestored.AddDynamic(this, &UARDungeonEncounterFlowComponent::HandleCheckpointRestored);
        }
    }
}

void UARDungeonEncounterFlowComponent::HandleEncounterDetected(AARDungeonEncounterGroupActor* EncounterGroup)
{
    StartEncounter(EncounterGroup);
}

void UARDungeonEncounterFlowComponent::ShowCombatTimelineWidget()
{
    if (!CombatManager || !GetWorld())
    {
        return;
    }

    if (!CombatTimelineWidget)
    {
        APlayerController* PlayerController =
            UGameplayStatics::GetPlayerController(GetWorld(), 0);

        if (!PlayerController || !CombatTimelineWidgetClass)
        {
            UE_LOG(
                LogTemp,
                Warning,
                TEXT("[Combat UI] Missing PlayerController or WidgetClass.")
            );

            return;
        }

        CombatTimelineWidget = CreateWidget<UARDungeonCombatTimelineWidget>(
            PlayerController,
            CombatTimelineWidgetClass
        );

        if (!CombatTimelineWidget)
        {
            UE_LOG(
                LogTemp,
                Warning,
                TEXT("[Combat UI] Failed to create Combat Timeline Widget.")
            );

            return;
        }

        CombatTimelineWidget->AddToViewport(50);
    }

    CombatTimelineWidget->BindCombatManager(CombatManager);

    if (AActor* PlayerActor = GetOwner())
    {
        UARDungeonActiveDefenseComponent* DefenseComponent =
            PlayerActor->FindComponentByClass<UARDungeonActiveDefenseComponent>();

        CombatTimelineWidget->BindActiveDefense(DefenseComponent);
    }
    
    CombatTimelineWidget->SetVisibility( 
    ESlateVisibility::HitTestInvisible
);

    UE_LOG(
        LogTemp,
        Log,
        TEXT("[Combat UI] Combat Timeline Widget displayed.")
    );
}

void UARDungeonEncounterFlowComponent::HideCombatTimelineWidget()
{
    if (CombatTimelineWidget)
    {
        CombatTimelineWidget->SetVisibility(
            ESlateVisibility::Collapsed
        );

        UE_LOG(
            LogTemp,
            Log,
            TEXT("[Combat UI] Combat Timeline Widget hidden.")
        );
    }
}

bool UARDungeonEncounterFlowComponent::StartEncounter(AARDungeonEncounterGroupActor* EncounterGroup)
{
    AActor* PlayerActor = GetOwner();
    if (bEncounterInProgress ||
    !IsValid(PlayerActor) ||
    !IsValid(EncounterGroup) ||
    !EncounterGroup->EncounterDefinition ||
    !CombatManager ||
    !IsValid(CombatArenaActor))
    {
        return false;
    }

    const UARDungeonEncounterDefinition* Definition = EncounterGroup->EncounterDefinition;
    if (Definition->Members.Num() < 1 || Definition->Members.Num() > 4) return false;
   
    TSet<int32> ConfiguredTargetOrders;

    for (int32 Index = 0; Index < Definition->Members.Num(); ++Index)
    {
        const FARDungeonEncounterMember& Member = Definition->Members[Index];

        UE_LOG(
            LogTemp,
            Warning,
            TEXT("[Encounter] Member[%d] TargetOrder=%d EnemyDefinition=%s"),
            Index,
            Member.TargetOrder,
            *GetNameSafe(Member.EnemyDefinition)
        );

        if (Member.TargetOrder < 1 ||
            Member.TargetOrder > Definition->Members.Num() ||
            ConfiguredTargetOrders.Contains(Member.TargetOrder))
        {
            UE_LOG(
                LogTemp,
                Error,
                TEXT("[Encounter] INVALID TARGET ORDER at Member[%d]"),
                Index
            );

            return false;
        }

        ConfiguredTargetOrders.Add(Member.TargetOrder);
    }

    ActiveGroup = EncounterGroup;
    bEncounterInProgress = true;
    SavedExplorationTransform = PlayerActor->GetActorTransform();
    if (GridMovement)
    {
        SavedGridCoordinate = GridMovement->GridCoordinate;
        SavedFacingIndex = GridMovement->FacingIndex;
        GridMovement->SetMovementLocked(true);
    }

    PlayerActor->SetActorTransform(CombatArenaActor->GetPlayerSpawnTransform());
    SetCameraTarget(CombatCameraActor);

    TArray<AActor*> Participants;
    for (int32 MemberIndex = 0;
     MemberIndex < Definition->Members.Num();
     ++MemberIndex)
    {
        const FARDungeonEncounterMember& Member = Definition->Members[MemberIndex];
    
        if (!Member.EnemyDefinition || !Member.EnemyDefinition->EnemyActorClass)
        {
            DestroySpawnedEnemies();
            ResumeExplorationAtSavedPosition();
            EncounterGroup->ResetEncounter();
            bEncounterInProgress = false;
            ActiveGroup = nullptr;
            return false;
        }

        FTransform EnemyWorld;

        if (!CombatArenaActor->GetEnemySpawnTransform(
                MemberIndex,
                EnemyWorld))
        {
            DestroySpawnedEnemies();
            ResumeExplorationAtSavedPosition();
            EncounterGroup->ResetEncounter();
            bEncounterInProgress = false;
            ActiveGroup = nullptr;
            return false;
        }

        UE_LOG(
    LogTemp,
    Warning,
    TEXT("[Encounter] Spawning Member[%d] at %s"),
    MemberIndex,
    *EnemyWorld.GetLocation().ToString()
);
        
        AActor* Enemy = GetWorld()->SpawnActor<AActor>(Member.EnemyDefinition->EnemyActorClass, EnemyWorld);
        if (!Enemy)
        {
            UE_LOG(
    LogTemp,
    Error,
    TEXT("[Encounter] SpawnActor FAILED for Member[%d]"),
    MemberIndex
);
            
            DestroySpawnedEnemies();
            ResumeExplorationAtSavedPosition();
            EncounterGroup->ResetEncounter();
            bEncounterInProgress = false;
            ActiveGroup = nullptr;
            return false;
        }

        UARDungeonParticipantComponent* Participant = Enemy->FindComponentByClass<UARDungeonParticipantComponent>();
        UARDungeonEnemyAIComponent* AI = Enemy->FindComponentByClass<UARDungeonEnemyAIComponent>();
        if (!Participant || !AI)
        {
            UE_LOG(
    LogTemp,
    Error,
    TEXT("[Encounter] Missing components on Member[%d]. Participant=%s AI=%s"),
    MemberIndex,
    Participant ? TEXT("VALID") : TEXT("NULL"),
    AI ? TEXT("VALID") : TEXT("NULL")
);
            Enemy->Destroy();
            DestroySpawnedEnemies();
            ResumeExplorationAtSavedPosition();
            EncounterGroup->ResetEncounter();
            bEncounterInProgress = false;
            ActiveGroup = nullptr;
            return false;
        }
        Participant->bIsPlayer = false;
        Participant->TargetOrder = FMath::Clamp(Member.TargetOrder, 1, 4);
        AI->EnemyDefinition = Member.EnemyDefinition;
        AI->ConfigureEncounterOverrides(Member.ActionOverrides, Member.ActionsPerTurnOverride);
        if (UARDungeonStatusComponent* Status = Enemy->FindComponentByClass<UARDungeonStatusComponent>())
        {
            Status->StatusResistance = Member.EnemyDefinition->StatusResistance;
        }
        for (const TPair<EARDungeonElement, float>& Resistance : Member.EnemyDefinition->ElementalResistance)
        {
            Participant->SetElementalResistance(Resistance.Key, Resistance.Value);
        }
        if (UARDungeonWeakPointComponent* WeakPoints = Enemy->FindComponentByClass<UARDungeonWeakPointComponent>())
        {
            WeakPoints->ConfigureFromDefinition(Member.EnemyDefinition);
        }

        SpawnedEnemies.Add(Enemy);
        Participants.Add(Enemy);
    }

    if (UARDungeonParticipantComponent* PlayerStats = PlayerActor->FindComponentByClass<UARDungeonParticipantComponent>())
    {
        PlayerStats->bIsPlayer = true;
    }
    Participants.Add(PlayerActor);

    CombatManager->OnCombatEnded.RemoveDynamic(this, &UARDungeonEncounterFlowComponent::HandleCombatEnded);
    CombatManager->OnCombatEnded.AddDynamic(this, &UARDungeonEncounterFlowComponent::HandleCombatEnded);
    
    UE_LOG(
       LogTemp,
       Warning,
       TEXT("[Encounter] Arena ready. Combat starts in %.2f seconds. Participants: %d"),
       CombatIntroDelay,
       Participants.Num()
   );

    if (CombatIntroDelay <= 0.0f)
    {
        StartCombatAfterIntro();
    }
    else
    {
        GetWorld()->GetTimerManager().SetTimer(
            CombatIntroTimerHandle,
            this,
            &UARDungeonEncounterFlowComponent::StartCombatAfterIntro,
            CombatIntroDelay,
            false
        );
    }

    return true;
}

void UARDungeonEncounterFlowComponent::StartCombatAfterIntro()
{
    if (!bEncounterInProgress ||
        !CombatManager ||
        !IsValid(ActiveGroup) ||
        !IsValid(GetOwner()))
    {
        return;
    }

    AActor* PlayerActor = GetOwner();

    TArray<AActor*> Participants;
    Participants.Reserve(SpawnedEnemies.Num() + 1);

    for (AActor* Enemy : SpawnedEnemies)
    {
        if (IsValid(Enemy))
        {
            Participants.Add(Enemy);
        }
    }

    Participants.Add(PlayerActor);

    ShowCombatTimelineWidget();

    UE_LOG(
        LogTemp,
        Warning,
        TEXT("[Encounter] Starting CombatManager after intro. Participants: %d"),
        Participants.Num()
    );

    if (!CombatManager->StartCombat(Participants, PlayerActor))
    {
        UE_LOG(
            LogTemp,
            Error,
            TEXT("[Encounter] CombatManager StartCombat FAILED after intro.")
        );

        CombatManager->OnCombatEnded.RemoveDynamic(
            this,
            &UARDungeonEncounterFlowComponent::HandleCombatEnded
        );

        HideCombatTimelineWidget();

        DestroySpawnedEnemies();
        ResumeExplorationAtSavedPosition();

        if (ActiveGroup)
        {
            ActiveGroup->ResetEncounter();
        }

        ActiveGroup = nullptr;
        bEncounterInProgress = false;
    }
}

void UARDungeonEncounterFlowComponent::HandleCombatEnded(const bool bPlayerWon)
{
    if (!bEncounterInProgress) return;
    CombatManager->OnCombatEnded.RemoveDynamic(this, &UARDungeonEncounterFlowComponent::HandleCombatEnded);

    HideCombatTimelineWidget();
    
    if (bPlayerWon)
    {
        if (ActiveGroup)
        {
            ActiveGroup->MarkEncounterCompleted();
            if (CheckpointSubsystem && ActiveGroup->EncounterDefinition)
            {
                CheckpointSubsystem->RegisterEncounterDefeated(ActiveGroup->EncounterDefinition->EncounterId);
            }
        }
        DestroySpawnedEnemies();
        ResumeExplorationAtSavedPosition();
        AARDungeonEncounterGroupActor* CompletedGroup = ActiveGroup;
        ActiveGroup = nullptr;
        bEncounterInProgress = false;
        OnExplorationResumed.Broadcast(CompletedGroup);
    }
    else
    {
        if (CheckpointSubsystem && CheckpointSubsystem->HasCheckpoint())
        {
            CheckpointSubsystem->RestoreCheckpoint(GetOwner());
        }
        else
        {
            // Before the first checkpoint exists, return to the encounter start rather than leaving the player stranded.
            DestroySpawnedEnemies();
            if (ActiveGroup) ActiveGroup->ResetEncounter();
            ResumeExplorationAtSavedPosition();
            ActiveGroup = nullptr;
            bEncounterInProgress = false;
        }
    }
}

void UARDungeonEncounterFlowComponent::HandleCheckpointRestored(
    const FARDungeonCheckpointSnapshot& Snapshot,
    const TArray<FName>& DefeatedEncounterIds)
{
    if (GetWorld())
    {
        GetWorld()->GetTimerManager().ClearTimer(CombatIntroTimerHandle);
    }
    
    HideCombatTimelineWidget();
    DestroySpawnedEnemies();

    // Reset all groups defeated after the saved checkpoint. Their logical TargetOrder is never rewritten.
    if (GetWorld())
    {
        for (TActorIterator<AARDungeonEncounterGroupActor> It(GetWorld()); It; ++It)
        {
            if (It->EncounterDefinition && DefeatedEncounterIds.Contains(It->EncounterDefinition->EncounterId))
            {
                It->ResetEncounter();
            }
        }
    }
    if (ActiveGroup) ActiveGroup->ResetEncounter();

    if (GridMovement)
    {
        GridMovement->SetGridState(Snapshot.GridCoordinate, Snapshot.FacingIndex, false);
        GridMovement->SetMovementLocked(false);
    }
    SetCameraTarget(GetOwner());
    AARDungeonEncounterGroupActor* PreviousGroup = ActiveGroup;
    ActiveGroup = nullptr;
    bEncounterInProgress = false;
    OnExplorationResumed.Broadcast(PreviousGroup);
}

void UARDungeonEncounterFlowComponent::DestroySpawnedEnemies()
{
    for (AActor* Enemy : SpawnedEnemies)
    {
        if (IsValid(Enemy)) Enemy->Destroy();
    }
    SpawnedEnemies.Reset();
}

void UARDungeonEncounterFlowComponent::SetCameraTarget(AActor* ViewTarget)
{
    if (!GetWorld() || !IsValid(ViewTarget)) return;
    if (APlayerController* PC = UGameplayStatics::GetPlayerController(GetWorld(), 0))
    {
        PC->SetViewTargetWithBlend(ViewTarget, CameraBlendDuration);
    }
}

void UARDungeonEncounterFlowComponent::ResumeExplorationAtSavedPosition()
{
    if (AActor* PlayerActor = GetOwner()) PlayerActor->SetActorTransform(SavedExplorationTransform);
    if (GridMovement)
    {
        GridMovement->SetGridState(SavedGridCoordinate, SavedFacingIndex, false);
        GridMovement->SetMovementLocked(false);
    }
    SetCameraTarget(GetOwner());
}
