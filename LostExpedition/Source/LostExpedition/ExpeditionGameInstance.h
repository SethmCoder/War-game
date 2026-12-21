#pragma once
#include "CoreMinimal.h"
#include "FieldRecords.h"
#include "Engine/GameInstance.h"
#include "CampaignTrail.h"
#include "ExpeditionGameInstance.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FExpeditionCampaignChanged);
class AExpeditionCharacter;

UCLASS()
class LOSTEXPEDITION_API UExpeditionGameInstance : public UGameInstance
{
    GENERATED_BODY()
public:
    UPROPERTY() FFieldRecords Records;
    int32 StorySection() const { return CampaignPart(); }
    UPROPERTY(BlueprintReadWrite, Category="Campaign") TArray<FName> CompletedObjectives;
    UPROPERTY(BlueprintReadWrite, Category="Campaign") TArray<FName> DiscoveredLocations;
    UPROPERTY(BlueprintReadWrite, Category="Campaign") TArray<FName> CollectedPickups;
    UPROPERTY() TArray<int32> Explored;
    UPROPERTY(BlueprintAssignable, Category="Campaign") FExpeditionCampaignChanged OnCampaignChanged;
    UFUNCTION(BlueprintPure, Category="Campaign") int32 CampaignPart() const { return CompletedObjectives.Contains("JO.Start") ? 5 : CompletedObjectives.Contains("DB.Arrived") ? 4 : CompletedObjectives.Contains("HC.Arrived") ? 3 : Trail.Mission ? 2 : CompletedObjectives.Contains("BT.Extracted") ? 1 : 0; }
    UFUNCTION(BlueprintPure, Category="Campaign") int32 AegisMission() const;
    UFUNCTION(BlueprintPure, Category="Campaign") FString CampaignTitle() const;
    UFUNCTION(BlueprintPure, Category="Campaign") FString CampaignLead() const;
    UFUNCTION(BlueprintPure, Category="Campaign") FString DistrictCondition(FName DistrictId) const;
    UFUNCTION(BlueprintPure, Category="Campaign") bool HasCampaignEvent(const FString& EventId) const;
    UFUNCTION(BlueprintCallable, Category="Campaign") bool RecordCampaignEvent(const FString& EventId);
    const Aegis::Trail& CityTrail() const { return Trail; }
    void ResetTrail();
    void BeginDeadCalm();
    bool ChapterOnly() const { return !CampaignEvents.IsEmpty() && CampaignEvents[0]==TEXT("Chapter.DeadCalm"); }
    UPROPERTY(BlueprintReadWrite, Category="Campaign") bool bLoadPending = false;
    UFUNCTION(BlueprintCallable, Category="Campaign") bool SaveCampaign(AExpeditionCharacter* Player, int32 Slot = 0);
    UFUNCTION(BlueprintCallable, Category="Campaign") bool LoadCampaign(AExpeditionCharacter* Player, int32 Slot = 0);
    int32 LatestSlot(int32 Base=0) const;
    bool Unsaved(const AExpeditionCharacter* Player) const;
    UPROPERTY(Transient) TObjectPtr<class UExpeditionSaveGame> Baseline;
    UFUNCTION(BlueprintPure, Category="Campaign") bool HasCampaign(int32 Slot = 0) const;
private:
    UPROPERTY() TArray<FString> CampaignEvents;
    Aegis::Trail Trail;
};
