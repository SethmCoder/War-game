#pragma once
#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "ExpeditionInteractable.generated.h"
class AExpeditionCharacter;

USTRUCT(BlueprintType)
struct LOSTEXPEDITION_API FExpeditionPrompt
{
    GENERATED_BODY()
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Interaction") FText DisplayName;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Interaction") FText Action;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Interaction") FText Key = FText::FromString(TEXT("E"));
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Interaction") FText Description;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Interaction") bool bAvailable = true;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Interaction") FText Reason;
};

UINTERFACE(BlueprintType)
class LOSTEXPEDITION_API UExpeditionInteractable : public UInterface { GENERATED_BODY() };
class LOSTEXPEDITION_API IExpeditionInteractable
{
    GENERATED_BODY()
public:
    UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category="Interaction")
    FExpeditionPrompt GetPrompt(AExpeditionCharacter* Player) const;
    virtual FExpeditionPrompt GetPrompt_Implementation(AExpeditionCharacter* Player) const;
    UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category="Interaction") void Interact(AExpeditionCharacter* Player);
};
