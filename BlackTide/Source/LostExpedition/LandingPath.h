#pragma once
#include <algorithm>
#include <cmath>

namespace TideInsertion
{
    constexpr double Duration=16., Touch=5.6, Lift=11.5;
    inline double Ease(double t,double start,double end)
    {
        const double x=std::clamp((t-start)/(end-start),0.,1.);
        return x*x*(3.-2.*x);
    }
    struct Flight { double X,Y,Z,Pitch,Roll,Door; };
    inline Flight At(double t)
    {
        const double descent=1.-Ease(t,0.,Touch);
        const double climb=Ease(t,Lift,Duration+1.);
        const double approach=1.-Ease(t,-2.,Touch-.6);
        const double departure=Ease(t,Lift+1.,Duration+2.);
        return {-160.-4300.*approach+3200.*departure,-345.-170.*approach-820.*departure,
                -6.+3600.*descent+3500.*climb,5.*descent-9.*climb,4.*approach-12.*departure,
                Ease(t,Touch,6.3)*(1.-Ease(t,10.6,Lift))};
    }
    inline double Exit(double t,int index)
    {
        const double begin=6.3+.4*index;
        return Ease(t,begin,begin+1.8);
    }
    template<class Flags> bool HasTiming(const Flags& done)
    {
        return done.Contains("BT.Cache.Logging spur") && done.Contains("BT.Cache.Dry creek camp");
    }
    inline double KnownRoad(bool found,bool wire,bool ruts)
    {
        return found ? 0. : wire ? -6400. : ruts ? -43500. : -88500.;
    }
}
