#pragma once
#include "CoreMinimal.h"
#include "Engine/StaticMeshActor.h"
#include "ExpeditionInteractable.h"
#include "FortFixture.generated.h"

UENUM()
enum class EFortFixture : uint8 { Locker, Breaker, Desk };

UCLASS()
class LOSTEXPEDITION_API AFortFixture : public AStaticMeshActor, public IExpeditionInteractable
{
    GENERATED_BODY()
public:
    EFortFixture Kind=EFortFixture::Locker;
    virtual FExpeditionPrompt GetPrompt_Implementation(AExpeditionCharacter* Player) const override;
    virtual void Interact_Implementation(AExpeditionCharacter* Player) override;
};
