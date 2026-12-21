#pragma once
#include "CoreMinimal.h"
#include "FieldRecords.h"
#include "GameFramework/SaveGame.h"
#include "ExpeditionSaveGame.generated.h"
UCLASS()
class LOSTEXPEDITION_API UExpeditionSaveGame : public USaveGame
{
    GENERATED_BODY()
public:
    UPROPERTY() FFieldRecords Records;
    UPROPERTY() FString SectionTitle;
    UPROPERTY(VisibleAnywhere, BlueprintReadWrite) int32 Version = 1;
    UPROPERTY(VisibleAnywhere, BlueprintReadWrite) FTransform PlayerTransform;
    // Empty for Part 1. Part 2 stores ordered stable IDs, not enum ordinals.
    UPROPERTY() TArray<FString> CampaignEvents;
    UPROPERTY() FName EquippedGear;
    UPROPERTY() TArray<int32> Explored;
    UPROPERTY() int64 Written = 0;
    UPROPERTY() FRotator View = FRotator::ZeroRotator;
    UPROPERTY() float ArmLength = 350.f;
    UPROPERTY() int32 Magazine = 12;
    UPROPERTY() int32 Reserve = 36;
    UPROPERTY(VisibleAnywhere, BlueprintReadWrite) float Health = 100.f;
    UPROPERTY(VisibleAnywhere, BlueprintReadWrite) float Stamina = 100.f;
    UPROPERTY(VisibleAnywhere, BlueprintReadWrite) TMap<FName, int32> Inventory;
    UPROPERTY(VisibleAnywhere, BlueprintReadWrite) FName EquippedWeapon;
    UPROPERTY(VisibleAnywhere, BlueprintReadWrite) TArray<FName> CompletedObjectives;
    UPROPERTY(VisibleAnywhere, BlueprintReadWrite) TArray<FName> DiscoveredLocations;
    UPROPERTY(VisibleAnywhere, BlueprintReadWrite) TArray<FName> CollectedPickups;
};
