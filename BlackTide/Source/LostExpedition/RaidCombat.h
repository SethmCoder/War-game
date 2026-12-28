#pragma once
#include "LandingPath.h"

namespace RaidCombat
{
    enum class Scene { Gameplay, Contact, Dossier, Extraction, Blast, Insertion };

    inline float Duration(Scene Current)
    {
        switch (Current)
        {
            case Scene::Insertion: return float(TideInsertion::Duration);
            case Scene::Blast: return 6.5f;
            case Scene::Contact: return 5.3f;
            case Scene::Dossier: return 5.6f;
            case Scene::Extraction: return 3.5f;
            default: return 0;
        }
    }

    inline int Burst(float Before, float Now)
    {
        constexpr float Cues[] = {2.45f,2.68f,2.91f,3.62f,3.85f};
        int Count = 0;
        for (float Cue : Cues)
            if (Before < Cue && Now >= Cue) ++Count;
        return Count;
    }

    enum class Mode { Patrol, Search, Aim, Recover, Flinch, Down };

    struct Guard
    {
        Mode State = Mode::Patrol;
        float Remaining = 0;
        int Health = 100;

        void Enter(Mode Next, float Duration)
        {
            State = Next;
            Remaining = Duration;
        }

        void Hit(int Damage)
        {
            if (State == Mode::Down) return;
            Health -= Damage;
            Enter(Health <= 0 ? Mode::Down : Mode::Flinch, .38f);
        }

        // A shot is an edge event. Recheck visibility throughout the windup.
        bool Step(float Dt, bool Visible, bool Noise, float Windup)
        {
            if (State == Mode::Down) return false;
            Remaining -= Dt;
            if (State == Mode::Recover || State == Mode::Flinch)
            {
                if (Remaining > 0) return false;
                Enter(Mode::Search, 3);
            }
            if (Visible)
            {
                if (State != Mode::Aim) Enter(Mode::Aim, Windup);
                else if (Remaining <= 0)
                {
                    Enter(Mode::Recover, 1.25f);
                    return true;
                }
            }
            else if (State == Mode::Aim || Noise) Enter(Mode::Search, 4);
            else if (State == Mode::Search && Remaining <= 0) Enter(Mode::Patrol, 0);
            return false;
        }
    };

    struct Carbine
    {
        static constexpr int Capacity = 12;
        int Loaded = Capacity;
        int Spare = 36;
        float Delay = 0;
        bool Reloading = false;

        bool Shoot()
        {
            if (Delay > 0 || Loaded <= 0 || Reloading) return false;
            --Loaded;
            Delay = .18f;
            return true;
        }

        void Reload()
        {
            if (Loaded == Capacity || Spare <= 0 || Delay > 0 || Reloading) return;
            Reloading = true;
            Delay = 1.45f;
        }

        void Step(float Dt)
        {
            Delay = Delay > Dt ? Delay - Dt : 0;
            if (!Reloading || Delay > 0) return;
            int Count = Capacity - Loaded;
            if (Count > Spare) Count = Spare;
            Spare -= Count;
            Loaded += Count;
            Reloading = false;
        }
    };
}
