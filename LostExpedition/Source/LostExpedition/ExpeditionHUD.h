#pragma once
#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "ExpeditionHUD.generated.h"

UCLASS()
class LOSTEXPEDITION_API AExpeditionHUD : public AHUD
{
    GENERATED_BODY()
public:
    void DrawLocalMap(class AExpeditionGameMode* Raid,FVector Here,FVector Goal,float S,float OffsetX,float OffsetY);
    virtual void DrawHUD() override;
    virtual void NotifyHitBoxClick(FName BoxName) override;
};
