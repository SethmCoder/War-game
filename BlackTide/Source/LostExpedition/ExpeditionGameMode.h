#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "RaidCombat.h"
#include "SquadRules.h"
#include "ExpeditionGameMode.generated.h"

UCLASS()
class LOSTEXPEDITION_API AExpeditionGameMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    AExpeditionGameMode();
    virtual void InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage) override;
    virtual void StartPlay() override;
    virtual void Tick(float Delta) override;
    void SyncWorld();
    void StartRaid();
    FString Objective() const;
    FVector Target() const;
    FVector Landing;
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
