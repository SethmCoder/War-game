#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ExpeditionInteractable.h"
#include "ExpeditionPickup.generated.h"

class UStaticMeshComponent;

UCLASS()
class LOSTEXPEDITION_API AExpeditionPickup : public AActor, public IExpeditionInteractable
{
    GENERATED_BODY()
public:
    AExpeditionPickup();
    void SetCollected(bool Collected);
    virtual void BeginPlay() override;
    virtual FExpeditionPrompt GetPrompt_Implementation(AExpeditionCharacter* Player) const override;
    virtual void Interact_Implementation(AExpeditionCharacter* Player) override;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly) TObjectPtr<UStaticMeshComponent> Mesh;
    UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category="Pickup") FName PersistentId;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Pickup") FName ItemId;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Pickup", meta=(ClampMin="1")) int32 Quantity = 1;
};
