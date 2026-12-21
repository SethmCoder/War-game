#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RaidCombat.h"
#include "FieldSense.h"
#include "ExpeditionInteractable.h"
#include "ArchiveGuard.generated.h"

class AExpeditionCharacter;
class UStaticMeshComponent;

UCLASS()
class LOSTEXPEDITION_API AArchiveGuard : public AActor, public IExpeditionInteractable
{
    GENERATED_BODY()
public:
    AArchiveGuard();
    virtual FExpeditionPrompt GetPrompt_Implementation(AExpeditionCharacter* Player) const override;
    virtual void Interact_Implementation(AExpeditionCharacter* Player) override;
    void Deploy(FName Key, FVector Start, float Span, float AimSeconds, bool Defeated);
    void Advance(float Delta, AExpeditionCharacter* Player, bool Noise, bool Staging);
    void AdvanceBlade(float Delta,AExpeditionCharacter* Player,bool Loud=false);
    void SetCivilian(FLinearColor Shirt);
    void DelayAttack(float Seconds) { Windup = Seconds; }
    void Strike(int Damage);
    void CheckPost(const TArray<TObjectPtr<AArchiveGuard>>& Posts,float Delta);
    float PostDelay=0;
    TSet<FName> Investigated;
    void Pose(float Delta, float Speed, bool Raised);
    FVector Muzzle() const;
    FName Id;
    RaidCombat::Guard Brain;
    Field::Perception Senses;
private:
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Rifle;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Left;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Right;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> LeftShin;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> RightShin;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> LeftBoot;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> RightBoot;
    bool Observe(AExpeditionCharacter* Player, float Delta, float Range, bool& Heard);
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Sleeve;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Support;
    bool Civilian=false,CityPost=false;
    FVector Origin, LastContact;
    float Limit = 0, Direction = 1, Windup = 1, Stride = 0, Fall = 0;
};

void RaidTracer(UWorld* World, FVector Start, FVector End);
