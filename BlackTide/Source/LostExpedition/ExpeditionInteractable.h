#pragma once
#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "ExpeditionInteractable.generated.h"
class AExpeditionCharacter;
UINTERFACE(BlueprintType)
class LOSTEXPEDITION_API UExpeditionInteractable : public UInterface { GENERATED_BODY() };
class LOSTEXPEDITION_API IExpeditionInteractable
{
    GENERATED_BODY()
public:
    UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category="Interaction") void Interact(AExpeditionCharacter* Player);
};
