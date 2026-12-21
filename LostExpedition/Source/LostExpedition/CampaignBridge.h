#pragma once
#include "CoreMinimal.h"
#include "CampaignTrail.h"
#include <string>

namespace CampaignBridge
{
    inline bool Ready(const TArray<FName>& Found,const TArray<FName>& Done)
    {
        return Aegis::DepartureReady(
            [&](const char* Key){ return Found.Contains(FName(UTF8_TO_TCHAR(Key))); },
            [&](const char* Key){ return Done.Contains(FName(UTF8_TO_TCHAR(Key))); });
    }
    inline bool Replay(Aegis::Trail& Out,const TArray<FString>& Events,
                       const TArray<FName>& Found,const TArray<FName>& Done)
    {
        return Aegis::Restore(Out,Ready(Found,Done),Events.Num(),[&](int Index)
        {
            return std::string(TCHAR_TO_UTF8(*Events[Index]));
        });
    }
}
