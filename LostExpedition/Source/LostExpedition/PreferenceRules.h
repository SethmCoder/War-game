#pragma once
#include <algorithm>
#include <cmath>
namespace Preferences
{
    inline float Level(float Value,int Delta,int Minimum,int Maximum)
    {
        const float Safe=std::isfinite(Value) ? std::clamp(Value,Minimum*.1f,Maximum*.1f) : 1.f;
        return std::clamp(int(std::round(Safe*10))+Delta,Minimum,Maximum)/10.f;
    }
    inline int Limit(float Current,int Direction)
    {
        constexpr int Rates[]={30,45,60,90,120};
        if (Direction>0)
        {
            for (const int Rate : Rates) if (Rate>Current) return Rate;
            return 0;
        }
        if (Current<=0) return 120;
        for (int i=4;i>=0;--i) if (Rates[i]<Current) return Rates[i];
        return 0;
    }
}
