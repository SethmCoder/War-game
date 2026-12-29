#pragma once
#include "CoreMinimal.h"
class AExpeditionCharacter;
class AExpeditionGameMode;
struct FExpeditionDesk
{
    int Current=0;
    bool Remote=false;
    FString Response;
    TWeakObjectPtr<AActor> Source;
    float Cooldown=0;
    static FName Token(int Id,int Route);
    static bool Solved(const TArray<FName>& Done,int Id);
    void Open(AExpeditionCharacter& Player,int Id,bool Other,AActor* Site);
    void Choose(AExpeditionGameMode& Game,AExpeditionCharacter& Player,int Digit);
    bool Secondary(AExpeditionCharacter& Player,AActor* Site);
    static bool ApplyFinding(AExpeditionGameMode& Game,int Id);
    void Restore(const TArray<FName>& Done);
    float Sight(const TArray<FName>& Done,int Part,bool Low,float Now) const;
};
