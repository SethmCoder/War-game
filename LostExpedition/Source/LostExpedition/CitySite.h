#pragma once
#include "CoreMinimal.h"
#include "Engine/StaticMeshActor.h"
#include "ExpeditionInteractable.h"
#include "CitySite.generated.h"

UCLASS()
class LOSTEXPEDITION_API ACitySite : public AStaticMeshActor, public IExpeditionInteractable
{
    GENERATED_BODY()
public:
    int32 Index=-1;
    virtual FExpeditionPrompt GetPrompt_Implementation(AExpeditionCharacter* Player) const override;
    virtual void Interact_Implementation(AExpeditionCharacter* Player) override;
};
