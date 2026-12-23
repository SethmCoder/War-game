#pragma once
#include <cmath>
#include <cstdint>

namespace ExpeditionDisk
{
    constexpr int Current=5;
    constexpr bool NeedsFieldDefaults(int Version) { return Version==1 || Version==2; }
    constexpr int Latest(std::int64_t First,std::int64_t Second)
    {
        // Negative timestamps mean absent or invalid. Legacy saves have zero.
        return First<0 && Second<0 ? -1 : Second>First ? 1 : 0;
    }
    constexpr int WriteTarget(std::int64_t Primary,std::int64_t Backup)
    {
        return Latest(Primary,Backup)==0 ? 1 : 0;
    }
    inline bool Valid(int Version,float Health,float Stamina,int Loaded,int Reserve)
    {
        return (Version>=1 && Version<=Current) && std::isfinite(Health) && Health>0 && Health<=100 &&
            std::isfinite(Stamina) && Stamina>=0 && Stamina<=100 &&
            Loaded>=0 && Loaded<=12 && Reserve>=0 && Reserve<=36;
    }
}
