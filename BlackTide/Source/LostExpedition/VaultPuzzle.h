#pragma once
#include "ForestRules.h"
#include "ArchiveLocks.h"

namespace TideVault
{
    struct Shipment { const char* Label; int Seal; int Arrival; };
    inline constexpr Shipment Cargo[]={
        {"KITE",6,842},{"REEF",3,918},{"MOTH",8,807},{"TERN",1,856}
    };
    constexpr int Digit(int slot)
    {
        for(const auto& item:Cargo)
        {
            int rank=0;
            for(const auto& other:Cargo)if(other.Arrival<item.Arrival)++rank;
            if(rank==slot)return item.Seal;
        }
        return -1;
    }
    template<class Flags> bool Ready(const Flags& done)
    {
        return ArchiveLocks::Stage(done)==2 && ArchiveLocks::Secure(done,2) && TideForest::VaultClear(done) && done.Contains("BT.Research") &&
            done.Contains("BT.Dispatch") && !done.Contains("BT.Vault") && !done.Contains("BT.Extracted");
    }
    struct Entry
    {
        int Digits[4]={};
        int Count=0;
        int Attempts=0;
        void Press(int key)
        {
            if(key==-1 && Count>0)--Count;
            else if(key>=0 && key<=9 && Count<4)Digits[Count++]=key;
        }
        bool Submit()
        {
            if(Count!=4)return false;
            for(int i=0;i<4;++i)
                if(Digits[i]!=Digit(i)){++Attempts;Count=0;return false;}
            return true;
        }
    };
}
