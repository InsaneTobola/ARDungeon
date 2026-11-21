#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "ARDungeonPrototypeTypes.h"
#include "ARDungeonWeakPointComponent.generated.h"

UCLASS(ClassGroup=(ARDungeon), meta=(BlueprintSpawnableComponent))
class ARDUNGEONPROTOTYPE_API UARDungeonWeakPointComponent : public UActorComponent
{
    GENERATED_BODY()
public:
    UARDungeonWeakPointComponent();

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Weak Points")
    bool bEnabled = true;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Weak Points")
    TArray<FARDungeonWeakPointEntry> WeakPoints;

    UFUNCTION(BlueprintCallable, Category="ARDungeon|Weak Points")
    void ConfigureFromDefinition(const UARDungeonEnemyDefinition* Definition);

    UFUNCTION(BlueprintPure, Category="ARDungeon|Weak Points")
    float GetBonusPercent(FGameplayTag BodyPartTag, EARDungeonElement Element) const;
};
