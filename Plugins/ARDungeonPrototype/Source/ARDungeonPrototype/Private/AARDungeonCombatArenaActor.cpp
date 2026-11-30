
#include "AARDungeonCombatArenaActor.h"
#include "Components/SceneComponent.h"

AARDungeonCombatArenaActor::AARDungeonCombatArenaActor()
{
    PrimaryActorTick.bCanEverTick = false;

    // Root
    USceneComponent* Root =
        CreateDefaultSubobject<USceneComponent>(TEXT("Root"));

    SetRootComponent(Root);

    // Player Spawn
    PlayerSpawnPoint =
        CreateDefaultSubobject<USceneComponent>(TEXT("PlayerSpawnPoint"));

    PlayerSpawnPoint->SetupAttachment(Root);

    PlayerSpawnPoint->SetRelativeLocation(
        FVector(-1800.f, 2260.f, 10.f));

    PlayerSpawnPoint->SetRelativeRotation(
        FRotator(0.f, 100.f, 0.f));

    // Enemy Spawn 0
    EnemySpawnPoint0 =
        CreateDefaultSubobject<USceneComponent>(TEXT("EnemySpawnPoint0"));

    EnemySpawnPoint0->SetupAttachment(Root);

    EnemySpawnPoint0->SetRelativeLocation(
        FVector(-2150.f, 2420.f, 10.f));

    EnemySpawnPoint0->SetRelativeRotation(
        FRotator(0.f, -120.f, 0.f));

    // Enemy Spawn 1
    EnemySpawnPoint1 =
        CreateDefaultSubobject<USceneComponent>(TEXT("EnemySpawnPoint1"));

    EnemySpawnPoint1->SetupAttachment(Root);

    EnemySpawnPoint1->SetRelativeLocation(
        FVector(-2190.f, 2270.f, 10.f));

    EnemySpawnPoint1->SetRelativeRotation(
        FRotator(0.f, -90.f, 0.f));

    // Enemy Spawn 2
    EnemySpawnPoint2 =
        CreateDefaultSubobject<USceneComponent>(TEXT("EnemySpawnPoint2"));

    EnemySpawnPoint2->SetupAttachment(Root);

    EnemySpawnPoint2->SetRelativeLocation(
        FVector(-2170.f, 2110.f, 10.f));

    EnemySpawnPoint2->SetRelativeRotation(
        FRotator(0.f, -70.f, 0.f));

    // Enemy Spawn 3
    EnemySpawnPoint3 =
        CreateDefaultSubobject<USceneComponent>(TEXT("EnemySpawnPoint3"));

    EnemySpawnPoint3->SetupAttachment(Root);

    EnemySpawnPoint3->SetRelativeLocation(
        FVector(-2100.f, 2000.f, 10.f));

    EnemySpawnPoint3->SetRelativeRotation(
        FRotator(0.f, -60.f, 0.f));
}

FTransform AARDungeonCombatArenaActor::GetPlayerSpawnTransform() const
{
    return PlayerSpawnPoint
        ? PlayerSpawnPoint->GetComponentTransform()
        : GetActorTransform();
}

bool AARDungeonCombatArenaActor::GetEnemySpawnTransform(
    const int32 MemberIndex,
    FTransform& OutTransform
) const
{
    USceneComponent* SpawnPoint = nullptr;

    switch (MemberIndex)
    {
        case 0:
            SpawnPoint = EnemySpawnPoint0;
            break;

        case 1:
            SpawnPoint = EnemySpawnPoint1;
            break;

        case 2:
            SpawnPoint = EnemySpawnPoint2;
            break;

        case 3:
            SpawnPoint = EnemySpawnPoint3;
            break;

        default:
            OutTransform = FTransform::Identity;
            return false;
    }

    if (!SpawnPoint)
    {
        OutTransform = FTransform::Identity;
        return false;
    }

    OutTransform = SpawnPoint->GetComponentTransform();

    return true;
}
