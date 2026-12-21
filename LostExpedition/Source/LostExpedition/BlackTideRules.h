#pragma once

namespace BlackTide
{
    enum class Phase { Approach, Archive, Escape, Extracted };

    constexpr Phase Current(bool HasPass, bool HasFiles, bool Extracted)
    {
        return Extracted ? Phase::Extracted : HasFiles ? Phase::Escape :
            HasPass ? Phase::Archive : Phase::Approach;
    }

    // Local coordinates in centimetres, relative to the landing pad.
    constexpr bool CanExtract(Phase Stage, double X, double Y, double Z)
    {
        return Stage == Phase::Escape && X*X + Y*Y <= 300*300 && Z >= 0 && Z < 200;
    }

    constexpr bool InScanner(double X, double Y, double Z, double SweepY)
    {
        return X > 1400 && X < 3000 && Y > SweepY-125 && Y < SweepY+125 && Z < 250;
    }

    inline float Exposure(float Previous, bool Seen, float Seconds)
    {
        float Next = Previous + Seconds * (Seen ? 1.5f : -0.5f);
        return Next < 0 ? 0 : Next > 1 ? 1 : Next;
    }
}

namespace BlackTide
{
    constexpr int Resupply(int Spare) { return Spare>24 ? 36 : Spare+12; }
    constexpr float BlastHealth(float Health) { return Health>23 ? Health-22 : 1; }
    enum class Task { Kit, Observe, Pass, Breach, Research, Files, Withdrawal, Return, Done };
    template<class Keys>
    Task Next(const Keys& Found,const Keys& Done)
    {
        if (Done.Contains("BT.Extracted")) return Task::Done;
        // Older saves can already be inside the archive or carrying the routing copy.
        if (Found.Contains("BT.Files")) return Done.Contains("BT.Concussion") ? Task::Return : Task::Withdrawal;
        if (Done.Contains("BT.Access")) return Done.Contains("BT.Research") ? Task::Files : Task::Research;
        if (Found.Contains("BT.Pass")) return Task::Breach;
        if (!Done.Contains("BT.Kit")) return Task::Kit;
        if (!Done.Contains("BT.Observed")) return Task::Observe;
        return Task::Pass;
    }
    constexpr bool SensorActive(bool Bypass) { return !Bypass; }
    constexpr bool InjuryDue(Task CurrentTask,double X) { return CurrentTask==Task::Withdrawal && X<3800; }
    struct Order { int X,Y; const char* Text; };
    inline constexpr Order Briefs[]={
        {190,390,"Check the field kit beside the landing pad"},
        {865,905,"Read the perimeter feed at the north observation post"},
        {1000,-480,"Recover a credential at the south checkpoint"},
        {3380,0,"Breach the archive door  /  Relay bypass optional in south signals"},
        {4020,-560,"Examine the trial console in the archive's south lab"},
        {4420,0,"Find the routing copy that matches the trial seal"},
        {3380,0,"Leave the archive with the evidence"},
        {0,0,"Return to the landing pad for medical extraction"},
        {0,0,"Operation complete"}
    };
    struct Soldier { const char* Name; const char* Role; int Color; };
    inline constexpr Soldier Team[]={
        {"Cpl Reyes","Medic",0xb94d40},{"Sgt Arlen","Second",0xcc963b},{"Cpl Bell","Engineer",0x89989b},
        {"Sgt Park","Recon",0x668357},{"Cpl Moss","Signals",0x4d8fa5},
        {"Pte Shaw","Support",0x997757},{"Pte Cole","Security",0x817696}
    };
}
