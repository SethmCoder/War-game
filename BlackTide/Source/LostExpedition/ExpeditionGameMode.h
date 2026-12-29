#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "RaidCombat.h"
#include "SquadRules.h"
#include "FieldDesk.h"
#include "ExpeditionGameMode.generated.h"

class AExpeditionCharacter;
class AArchiveGuard;

UCLASS()
class LOSTEXPEDITION_API AExpeditionGameMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    AExpeditionGameMode();
    virtual void InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage) override;
    virtual void StartPlay() override;
    virtual void Tick(float Delta) override;
    FExpeditionDesk Inquiry;
    void SyncWorld();
    void StartRaid();
    FString Objective() const;
    FVector Target() const;
    FVector Landing;
    void StreamForest(FVector Position);
    void WildlifeTick(float Delta,AExpeditionCharacter* Player);
    bool HitWildlife(AActor* Animal);
    bool SubmitVault(class AExpeditionPlayerController* PC);
    bool LiftStation(FName Key,AExpeditionCharacter* Player);
    void TravelLift(AExpeditionCharacter* Player,bool Down);
    bool InLift() const {return LiftTime>0;}
    float LiftTime=0;
    bool Descending=false;
    float Exposure = 0;
    FString Feedback;
    bool Gunshot = false;
    bool RaidOver = false;
    bool UnderAim = false;
    bool InScene() const { return Sequence != RaidCombat::Scene::Gameplay; }
    void FinishScene();
    FString Subtitle;
    float Suspicion=0;
    TideTeam::Orders Orders;
    void Muster();
    void SquadTick(float Delta,class AExpeditionCharacter* Hale);
    bool EngageDetail(class AArchiveGuard* Shooter,FVector Target);
    void CommandSquad();
    void Checkpoint();
    void Notify(const FString& Message){Feedback=Message;}
    bool UseStation(FName Key,class AExpeditionCharacter* Player);
    void Sound(FName Key,FVector Where);
private:
    void BuildTransport();
    void FlyIn(AExpeditionCharacter* Player,float Delta);
    void EndInsertion();
    UPROPERTY() TObjectPtr<AActor> Transport;
    UPROPERTY() TObjectPtr<class USceneComponent> MainRotor;
    UPROPERTY() TObjectPtr<class USceneComponent> TailRotor;
    UPROPERTY() TObjectPtr<class USceneComponent> CabinDoor;
    UPROPERTY() TObjectPtr<class UAudioComponent> RotorSound;
    UPROPERTY() TObjectPtr<AActor> VaultDoor;
    UPROPERTY() TArray<TObjectPtr<AActor>> ArchiveDoors;
    friend struct FExpeditionDesk;
    void RestoreArchiveDoors();
    UPROPERTY() TMap<FIntPoint,TObjectPtr<AActor>> Woods;
    UPROPERTY() TArray<TObjectPtr<AActor>> Animals;
    FIntPoint ForestCenter=FIntPoint(MAX_int32,MAX_int32);
    float BiteDelay=0;
    void BuildGrove(FIntPoint Cell);
    void ResetAnimals();
    UPROPERTY() TArray<TObjectPtr<AArchiveGuard>> Squad;
    UPROPERTY() TMap<FName,TObjectPtr<class USoundWave>> Clips;
    FString LastFeedback;
    float Fade=0;
    UPROPERTY() TObjectPtr<class UStaticMesh> Block;
    UPROPERTY() TObjectPtr<AActor> Gate;
    UPROPERTY() TObjectPtr<AActor> Scanner;
    UPROPERTY() TArray<TObjectPtr<class AArchiveGuard>> Guards;
    UPROPERTY() TObjectPtr<class ACameraActor> ShotCamera;
    RaidCombat::Scene Sequence = RaidCombat::Scene::Gameplay;
    float Elapsed = 0;
    void BeginScene(RaidCombat::Scene Next);
    void Direct(float Delta);
    void DeployGuards();
    float Clock = 0;
};
