#pragma once
#include "CoreMinimal.h"
#include "Engine/StaticMeshActor.h"
#include "ExpeditionInteractable.h"
#include "ArchiveDoor.generated.h"

UCLASS()
class LOSTEXPEDITION_API AArchiveDoor : public AStaticMeshActor, public IExpeditionInteractable
{
    GENERATED_BODY()
public:
    virtual FExpeditionPrompt GetPrompt_Implementation(AExpeditionCharacter* Player) const override;
    virtual void Interact_Implementation(AExpeditionCharacter* Player) override;
};
