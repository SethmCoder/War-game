#pragma once
#include "AegisMissions.h"

namespace Aegis
{
    // Read established pickup and objective IDs directly, including on legacy saves.
    template<class HasPickup,class IsDone>
    bool DepartureReady(HasPickup Found, IsDone Done)
    {
        return Found("BT.Files") && Found("WR.Marker") && Found("FA.Relay") &&
            Found("PK.Ledger") && Found("PK.Report") && Found("GF.Research") &&
            Found("BW.Orders") && Done("BW.Departed");
    }

    struct Trail
    {
        City World;
        int Mission=0; // 0 = archipelago, 13 = escaped
        std::array<bool,StepCount> Recorded{};
        bool Has(std::string_view Id) const
        {
            for (int i=0;i<StepCount;++i) if (Id==Steps[i].Id) return Recorded[i];
            return false;
        }
        bool Available(const Step& S) const
        {
            return S.Mission==Mission && !Has(S.Id) && (!*S.First || Has(S.First)) &&
                (!*S.Second || Has(S.Second)) && (std::string_view(S.Id)!="Depart" || World.SafeToLeave());
        }
        const char* Objective() const
        {
            for (const Step& S:Steps) if (Available(S)) return S.Objective;
            return "";
        }
        bool Begin(bool Ready)
        {
            if (Mission || !Ready) return false;
            Mission=1;
            return true;
        }
        bool Record(std::string_view Id)
        {
            int Index=0;
            while (Index<StepCount && Id!=Steps[Index].Id) ++Index;
            if (Index==StepCount || !Available(Steps[Index])) return false;
            Recorded[Index]=true;
            const District Area=Chapters[Mission-1].Area;
            auto& State=World.State[Area];
            if (!World.Discovered(Area)) State=Condition::Investigated;
            if (Id=="SupplyLink" || Id=="Analysis") State=Condition::Threatened;
            if (Id=="StopProduction" || Id=="StopResearch" || Id=="Silence" ||
                Id=="Ground" || Id=="Isolate" || Id=="DefenseOff" || Id=="ClosePort")
                World.ShutDown(Area);
            if (Id=="Saran") { World.Alarm=true; if(!Has("Reroute"))State=Condition::Threatened; }
            if (Id=="Reroute") State=Condition::Damaged;
            if (Id=="StandDown") World.ShutDown(Military);
            if (Id=="DefenseOff") World.Alarm=false;
            if (Id=="Regroup") State=Condition::Evacuating;
            if (Id=="Clear") State=Condition::Evacuated;
            if (Id=="Depart") World.Collapse();
            for (int i=0;i<StepCount;++i)
                if (Steps[i].Mission==Mission && !Recorded[i]) return true;
            ++Mission;
            return true;
        }
    };

    // Build a temporary candidate so a corrupt event never partially changes the live world.
    template<class EventAt>
    bool Restore(Trail& Out,bool Ready,int Count,EventAt At)
    {
        Trail Candidate;
        if (Count<0 || Count>StepCount+1) return false;
        if (Count)
        {
            const auto Start=At(0);
            if (Start=="Chapter.DeadCalm") Candidate.Begin(true);
            else if (Start!="Blackwater" || !Candidate.Begin(Ready)) return false;
        }
        for (int i=1;i<Count;++i) if (!Candidate.Record(At(i))) return false;
        Out=Candidate;
        return true;
    }
}
