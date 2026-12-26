#pragma once
#include "DesertRules.h"
#include "DesertEntry.h"
#include "JointRules.h"

namespace Narrows
{
    // A new isolated section begins after a completed Desert Base. Never called on restore.
    template<class Keys> bool PrepareBriefing(Keys& K)
    {
        if(!DryLake::PrepareStrip(K)) return false;
        K.AddUnique("DB.Arrived");
        for(int i=0;i<24 && !DryLake::Read(K).Has(DryLake::Depart);++i)
        {
            const auto P=DryLake::Read(K);
            const int Next=P.Next();
            if(!P.Ready(Next)) return false;
            if(Next==DryLake::Board)
                K.AddUnique(!P.Trained()?"DB.Solo":P.East()?"DB.Home":"DB.East");
            else K.AddUnique(DryLake::Stops[Next].Key);
        }
        return DryLake::Read(K).Valid() && DryLake::Read(K).Has(DryLake::Depart);
    }
}
