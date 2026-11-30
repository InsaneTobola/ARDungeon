#include "ARDungeonEncounterFlowComponent.h"

#include "ARDungeonEncounterGroupActor.h"
#include "ARDungeonGridMovementComponent.h"
#include "ARDungeonCombatManagerComponent.h"
#include "ARDungeonParticipantComponent.h"
#include "ARDungeonEnemyAIComponent.h"
#include "ARDungeonStatusComponent.h"
#include "ARDungeonWeakPointComponent.h"
#include "ARDungeonCheckpointSubsystem.h"
#include "AARDungeonCombatArenaActor.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/GameStateBase.h"
#include "Kismet/GameplayStatics.h"
#include "EngineUtils.h"

UARDungeonEncounterFlowComponent::UARDungeonEncounterFlowComponent()
{
    PrimaryComponentTick.bCanEverTick = false;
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
    TEXT("[Encounter] Starting CombatManager with %d participants"),
    Participants.Num()
);
    
    if (!CombatManager->StartCombat(Participants, PlayerActor))
    {
        UE_LOG(
    LogTemp,
    Error,
    TEXT("[Encounter] CombatManager StartCombat FAILED")
);
        
        CombatManager->OnCombatEnded.RemoveDynamic(this, &UARDungeonEncounterFlowComponent::HandleCombatEnded);
        DestroySpawnedEnemies();
        ResumeExplorationAtSavedPosition();
        EncounterGroup->ResetEncounter();
        bEncounterInProgress = false;
        ActiveGroup = nullptr;
        return false;
    }
    return true;
}

void UARDungeonEncounterFlowComponent::HandleCombatEnded(const bool bPlayerWon)
{
    if (!bEncounterInProgress) return;
    CombatManager->OnCombatEnded.RemoveDynamic(this, &UARDungeonEncounterFlowComponent::HandleCombatEnded);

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
