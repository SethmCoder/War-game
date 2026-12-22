#pragma once
#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "ExpeditionHUD.generated.h"

UCLASS()
class LOSTEXPEDITION_API AExpeditionHUD : public AHUD
{
    GENERATED_BODY()
public:
    virtual void DrawHUD() override;
    virtual void NotifyHitBoxClick(FName BoxName) override;
};
