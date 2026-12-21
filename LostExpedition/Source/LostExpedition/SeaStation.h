#pragma once
#include "CoreMinimal.h"
#include "Engine/StaticMeshActor.h"
#include "ExpeditionInteractable.h"
#include "SeaRoute.h"
#include "SeaStation.generated.h"

UCLASS()
class LOSTEXPEDITION_API ASeaStation : public AStaticMeshActor, public IExpeditionInteractable
{
    GENERATED_BODY()
public:
    SeaRoute::Point Station=SeaRoute::Count;
    virtual FExpeditionPrompt GetPrompt_Implementation(AExpeditionCharacter* Player) const override;
    virtual void Interact_Implementation(AExpeditionCharacter* Player) override;
};
