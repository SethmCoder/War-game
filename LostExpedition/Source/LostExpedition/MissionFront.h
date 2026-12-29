#pragma once
#include "CoreMinimal.h"
class AArchiveGuard;
class AExpeditionCharacter;
class AExpeditionGameMode;

struct FMissionFront
{
    FString Title,Hint;
    bool Intercept(AExpeditionGameMode& Game,AExpeditionCharacter& Player,AActor* Target);
    bool Decode(AExpeditionCharacter& Player);
    void Tick(AExpeditionGameMode& Game,AExpeditionCharacter& Player,float Delta);
    void Reset();
    bool Active() const { return Mission!=0; }
private:
    int Mission=0,Stage=0,Cursor=0;
    float Wait=0,Lost[10]={};
    FVector Rally=FVector::ZeroVector;
    float Hold=0;
    bool Marked=false;
    bool Locked=false,Solved=false;
    TWeakObjectPtr<AArchiveGuard> Patrol[10];
};
