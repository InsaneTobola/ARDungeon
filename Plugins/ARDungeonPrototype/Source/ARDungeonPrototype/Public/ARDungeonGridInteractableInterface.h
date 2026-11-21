#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"

class AActor;
#include "ARDungeonGridInteractableInterface.generated.h"

UINTERFACE(BlueprintType)
class ARDUNGEONPROTOTYPE_API UARDungeonGridInteractableInterface : public UInterface
{
    GENERATED_BODY()
};

class ARDUNGEONPROTOTYPE_API IARDungeonGridInteractableInterface
{
    GENERATED_BODY()
public:
    UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category="ARDungeon|Interaction")
    bool CanInteract(AActor* Interactor) const;

    UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category="ARDungeon|Interaction")
    void Interact(AActor* Interactor);
};
