#pragma once
#include "CityPlan.h"
#include <cmath>
namespace Aegis
{
    struct Waypoint { double X,Y; bool AtShelter; };
    inline double Gallery(int Person) { return (Person<7?-1:1)*(1180+44*(Person%4)); }
    // Group indices 3..6 are clinic patients, 7..10 come from the apartments.
    inline Waypoint Escort(int Person,double X,double Y,double Distance,bool Guide)
    {
        const double SafeX=(Person<7?-1:1)*(165+83*(Person%4));
        const double Lane=Gallery(Person);
        if (std::hypot(X-SafeX,Y+1430)<=55) return {X,Y,true};
        if (!Guide && Distance>1250) return {X,Y,false};
        if (Y<=-1320) return {SafeX,-1430,false};
        if (std::abs(X-Lane)>45) return {Lane,Y,false};
        return {Lane,-1430,false};
    }
    inline bool OnWatch(const Trail& T,District D,bool Alert)
    {
        return D!=Cargo && T.Mission>=2 && T.World.Running(D) && !T.Has("StandDown") &&
            (D==Defense || D==Research || D==Industry || (D==Military && T.Has("Reload")) ||
             (D==Aviation && Alert) || (T.World.Alarm && (T.World.Coordinated() || D==Lower)));
    }
    inline bool Surge(const Trail& T,bool Handover,double X,double Y,double Height)
    {
        return T.World.Flooded && !Handover && std::abs(Y)<320 && std::abs(X)<1500 && Height<150;
    }
}
