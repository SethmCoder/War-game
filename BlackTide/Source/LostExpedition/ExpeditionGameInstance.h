#pragma once
#include "CoreMinimal.h"
#include "Engine/GameInstance.h"
#include "ExpeditionGameInstance.generated.h"
class AExpeditionCharacter;

UCLASS()
class LOSTEXPEDITION_API UExpeditionGameInstance : public UGameInstance
{
    GENERATED_BODY()
public:
    UPROPERTY(BlueprintReadWrite, Category="Campaign") TArray<FName> CompletedObjectives;
    UPROPERTY(BlueprintReadWrite, Category="Campaign") TArray<FName> DiscoveredLocations;
    UPROPERTY(BlueprintReadWrite, Category="Campaign") TArray<FName> CollectedPickups;
    UPROPERTY(BlueprintReadWrite, Category="Campaign") bool bLoadPending = false;
    UFUNCTION(BlueprintCallable, Category="Campaign") bool SaveCampaign(AExpeditionCharacter* Player, int32 Slot = 0);
    UFUNCTION(BlueprintCallable, Category="Campaign") bool LoadCampaign(AExpeditionCharacter* Player, int32 Slot = 0);
    UFUNCTION(BlueprintPure, Category="Campaign") bool HasCampaign(int32 Slot = 0) const;
};
