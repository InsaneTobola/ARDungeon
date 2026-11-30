
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "AARDungeonCombatArenaActor.generated.h"

class USceneComponent;

UCLASS(BlueprintType, Blueprintable)
class ARDUNGEONPROTOTYPE_API AARDungeonCombatArenaActor : public AActor
{
	GENERATED_BODY()

public:
	AARDungeonCombatArenaActor();

	// Returns the fixed player spawn transform.
	UFUNCTION(BlueprintPure, Category = "ARDungeon|Combat Arena")
	FTransform GetPlayerSpawnTransform() const;

	// MemberIndex directly determines the enemy spawn point:
	// Members[0] -> EnemySpawnPoint0
	// Members[1] -> EnemySpawnPoint1
	// Members[2] -> EnemySpawnPoint2
	// Members[3] -> EnemySpawnPoint3
	UFUNCTION(BlueprintCallable, Category = "ARDungeon|Combat Arena")
	bool GetEnemySpawnTransform(
		int32 MemberIndex,
		FTransform& OutTransform
	) const;

	// Player spawn point
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Combat Arena")
	TObjectPtr<USceneComponent> PlayerSpawnPoint;

	// Enemy spawn points
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Combat Arena")
	TObjectPtr<USceneComponent> EnemySpawnPoint0;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Combat Arena")
	TObjectPtr<USceneComponent> EnemySpawnPoint1;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Combat Arena")
	TObjectPtr<USceneComponent> EnemySpawnPoint2;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Combat Arena")
	TObjectPtr<USceneComponent> EnemySpawnPoint3;
};
