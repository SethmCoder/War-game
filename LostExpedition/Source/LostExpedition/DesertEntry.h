#pragma once
#include "ComplexRules.h"

namespace DryLake
{
    // Standalone backstory only. Never inject choices into a continuing campaign.
    template<class Keys> bool PrepareStrip(Keys& Flags)
    {
        using namespace Underworks;
        Flags.AddUnique("HC.Arrived");
        const Underworks::Point Path[]={Intake,Base,Survey,Bypass,Charter,Tape,Seal,Echo,Cutout,
                            LogWest,LogEast,Underworks::Compare,Rescue,Dispatch,Exit};
        Flags.AddUnique(Marks[0][4]);
        Flags.AddUnique(Marks[1][3]);
        for(auto Id:Path)
        {
            if(!Underworks::Read(Flags).Ready(Id)) return false;
            Flags.AddUnique(Underworks::Sites[Id].Key);
        }
        return Underworks::Read(Flags).Valid() && Underworks::Read(Flags).Has(Exit);
    }
}
