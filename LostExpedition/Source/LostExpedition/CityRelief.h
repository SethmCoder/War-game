#pragma once
#include "CityPlan.h"

namespace Aegis
{
    // All inputs derive from the existing objective journal, including legacy slots.
    struct Relief
    {
        bool ClinicGuide,WorkerShift,Dry,Dispatch,Alarm,Power;
        bool NeedSecurity() const { return Alarm && !Dispatch; }
        bool BackupLights() const { return Power || WorkerShift; }
        bool HasGuide(bool Clinic) const { return Clinic ? ClinicGuide : Dispatch && WorkerShift; }
        bool Exposed(bool Clinic) const
        {
            return !HasGuide(Clinic) && (NeedSecurity() || (!Clinic && !Dry) || !BackupLights());
        }
        int Risk() const { return int(NeedSecurity())+int(!BackupLights())+int(!Dry); }
    };
    template<class Flags> Relief ReadRelief(const Flags& F)
    {
        return {F.Contains("City.Trust") || F.Contains("City.Nurse"),
            F.Contains("Quiet.StopProduction") || F.Contains("City.Union"),
            F.Contains("Quiet.Isolate") || F.Contains("City.PumpB"),F.Contains("Quiet.Reroute") || F.Contains("City.Clerk"),
            F.Contains("City.Alert"),F.Contains("City.Power")};
    }
    // The emergency bypass is optional. Existing quiet handovers remain dry.
    template<class Flags> bool PumpAvailable(const Trail& T,const Site& S,const Flags& F)
    {
        if (S.Type!=Pump || !T.World.Flooded || T.Mission>MissionCount || ReadRelief(F).Dry) return false;
        return std::string_view(S.Event)=="City.PumpA" ? !F.Contains("City.PumpA") : F.Contains("City.PumpA");
    }
    struct Voice { const char* Flag; int From,Until; const char* Detail; };
    inline constexpr Voice Voices[]={
        {"City.Clerk",2,7,"Transit clerk"},
        {"City.Nurse",3,11,"Clinic nurse"},
        {"City.Union",4,10,"Shift steward"},
        {"City.Power",9,10,"Pump mechanic"},
        {"City.Family",3,11,"Block C parent"},
        {"City.Auditor",6,9,"Research auditor"},
        {"City.Fitter",8,8,"Apron fitter"},
        {"City.Pilot",12,12,"Harbor pilot"}
    };
    inline const Voice* WitnessFor(std::string_view Event)
    {
        for (const auto& V:Voices) if (Event==V.Flag) return &V;
        return nullptr;
    }
    inline bool SiteOpen(const Trail& T,const Site& S)
    {
        if (S.Type==AidCase) return T.Mission>=2 && T.Mission<=MissionCount;
        if (S.Type==Pump) return T.World.Flooded && T.Mission<=MissionCount;
        if (S.Type!=Witness) return Ready(T,S);
        const auto* V=WitnessFor(S.Event);
        return V && T.Mission>=V->From && T.Mission<=V->Until &&
            (S.D!=Residential || !T.Has("Regroup"));
    }
}
