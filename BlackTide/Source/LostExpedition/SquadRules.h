#pragma once
#include <algorithm>

namespace TideTeam
{
    struct Orders
    {
        bool Hold=false;
        float Cooldown=0;
        float Treatment=0;
        int NextShooter=0;
        void Update(float Seconds) { Cooldown=std::max(0.f,Cooldown-Seconds); }
        bool Treat(float Seconds,float Health,bool Near,bool Safe,bool Used)
        {
            if (Used || Health>40 || Health<=0 || !Near || !Safe)
            {
                Treatment=0;
                return false;
            }
            Treatment+=Seconds;
            if (Treatment<2) return false;
            Treatment=0;
            return true;
        }
        bool Support(bool Alert,bool Clear,float Range)
        {
            if (Cooldown>0 || !Alert || !Clear || Range>2250 || Range<120) return false;
            Cooldown=2.4f;
            NextShooter=(NextShooter+1)%7;
            return true;
        }
    };

    // The entry element uses the clear center of the lane between the stacks.
    inline float Line(float HaleX,int Rank,bool GateOpen)
    {
        return std::clamp(HaleX-220.f-165.f*Rank,-585.f,GateOpen ? 4050.f : 3160.f);
    }
}
