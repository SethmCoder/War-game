#pragma once
#include <algorithm>
#include <cmath>
namespace Care
{
    enum class Trauma { Cut,Impact,Heat };
    template<class Body> void Hit(Body& B,float Damage,Trauma Type)
    {
        if (Damage<=0) return;
        if (Type==Trauma::Cut && Damage>=10) B.Bleed=std::min(3.f,B.Bleed+Damage/24);
        if (Type==Trauma::Impact && Damage>=22) B.Fracture=90;
        if (Type==Trauma::Heat) B.Burn=std::min(90.f,B.Burn+Damage*2);
    }
    template<class Body> float Advance(Body& B,float Seconds,bool Sprint)
    {
        B.Water=std::max(0.f,B.Water-Seconds*(Sprint?.095f:.032f));
        B.Fracture=std::max(0.f,B.Fracture-Seconds);
        B.Burn=std::max(0.f,B.Burn-Seconds);
        return Seconds*(B.Bleed*.23f+(B.Burn>0?.08f:0.f));
    }
    template<class Body> float Mobility(const Body& B)
    {
        return (B.Fracture>0?.61f:1.f)*(B.Water<20?.8f:1.f);
    }
    template<class Body> void Dress(Body& B)
    {
        B.Bleed=0;
        B.Burn=0;
        B.Fracture=std::min(20.f,B.Fracture);
    }
    template<class Body> bool Valid(const Body& B)
    {
        return B.Water>=0 && B.Water<=100 && B.Bleed>=0 && B.Bleed<=3 &&
            B.Burn>=0 && B.Burn<=90 && B.Fracture>=0 && B.Fracture<=90;
    }
}
