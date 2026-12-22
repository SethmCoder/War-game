#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RaidCombat.h"
#include "FieldSense.h"
#include "ArchiveGuard.generated.h"

class AExpeditionCharacter;
class UStaticMeshComponent;

UCLASS()
class LOSTEXPEDITION_API AArchiveGuard : public AActor
{
    GENERATED_BODY()
public:
    AArchiveGuard();
    void Deploy(FName Key, FVector Start, float Span, float AimSeconds, bool Defeated);
    void Advance(float Delta, AExpeditionCharacter* Player, bool Noise, bool Staging);
    void Strike(int Damage);
    void Pose(float Delta, float Speed, bool Raised);
    FVector Muzzle() const;
    Field::Perception Senses;
    FName Id;
    RaidCombat::Guard Brain;
private:
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Rifle;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Left;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Right;
    FVector Origin, LastContact;
    float Limit = 0, Direction = 1, Windup = 1, Stride = 0, Fall = 0;
};

void RaidTracer(UWorld* World, FVector Start, FVector End);
