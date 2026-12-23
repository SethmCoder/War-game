#pragma once
#include "CampaignTrail.h"

namespace Underworks
{
    // Section-only entry uses the same validated departure record as a carried save.
    // No optional interventions, recovered documents or clock positions are invented.
    template<class Append> bool Departure(Append SaveEvent)
    {
        Aegis::Trail Prior;
        Prior.Begin(true);
        for (int n=0;n<Aegis::StepCount;++n)
        {
            bool Found=false;
            for (const auto& Step:Aegis::Steps)
            {
                if (!Prior.Available(Step)) continue;
                if (!Prior.Record(Step.Id) || !SaveEvent(Step.Id)) return false;
                Found=true;
                break;
            }
            if (!Found) return false;
        }
        return Prior.Has("Depart");
    }
}
