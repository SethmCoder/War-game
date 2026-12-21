#pragma once
#include <algorithm>

namespace Field
{
    struct Perception
    {
        float Awareness = 0;
        bool Confirmed = false;
        bool Tracking = false;

        // Hearing can provoke a search but never authorizes a shot through cover.
        bool Update(float Dt, float Distance, float Facing, float Range,
                    bool Crouched, bool Clear, bool Heard)
        {
            const float Limit = Range*(Crouched ? .62f : 1.f);
            const bool Close = Distance < 155.f;
            const bool InView = Clear && Distance < Limit && (Close || Facing > .38f);
            if (InView)
            {
                const float Proximity = 1.f - Distance/Limit;
                const float Rate = Close ? 8.f : (.85f + 2.6f*Proximity)
                    * (Facing < .68f ? .58f : 1.f) * (Crouched ? .64f : 1.f);
                Awareness = std::min(1.f,Awareness + Dt*Rate);
                if (Awareness >= 1.f) Confirmed = true;
            }
            else
            {
                Awareness = std::max(0.f,Awareness-Dt*.42f);
                if (Awareness < .33f) Confirmed = false;
            }
            if (Heard) Awareness = std::max(Awareness,.45f);
            Tracking=Confirmed && InView;
            return Tracking;
        }
    };

    constexpr bool NoticeCasualty(float Distance,float Facing,bool Visible,bool SeenAlready)
    {
        return !SeenAlready && Visible && Distance<1350 && (Distance<160 || Facing>.38f);
    }
    constexpr bool CanRespond(bool OnDuty,bool Reporting,bool Searching,float Distance)
    {
        return OnDuty && Reporting && !Searching && Distance<1850;
    }
    inline bool HearsFootsteps(float Distance, float Speed, bool Crouched, bool Obstructed)
    {
        if (Speed<40.f) return false;
        const float Radius = Crouched ? 105.f : Speed>520.f ? 1150.f : 410.f;
        return Distance < Radius * (Obstructed ? .38f : 1.f);
    }
}
