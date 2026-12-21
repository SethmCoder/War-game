#pragma once

namespace RaidCombat
{
    enum class Scene { Gameplay, Contact, Dossier, Extraction, WhiteRain, Blast, Selection, Sailing, IntakeRun, Reel, Recall, Overload, Withdrawal, SaltRoad, Narrows, Coalition, Reckoning, Aftermath, Recollection };

    inline float Duration(Scene Current)
    {
        switch (Current)
        {
            case Scene::Coalition: case Scene::Reckoning: return 20.f;
            case Scene::Recollection: return 3600.f;
            case Scene::Aftermath: return 40.f;
            case Scene::SaltRoad: case Scene::Narrows: return 20.f;
            case Scene::IntakeRun: return 20.f;
            case Scene::Reel: return 10.f;
            case Scene::Recall: return 12.f;
            case Scene::Overload: return 16.f;
            case Scene::Withdrawal: return 20.f;
            case Scene::Selection: return 22.f;
            case Scene::Sailing: return 8.f;
            case Scene::Contact: return 11.5f;
            case Scene::Blast: return 7.f;
            case Scene::Dossier: return 10.f;
            case Scene::WhiteRain: return 9.5f;
            case Scene::Extraction: return 9.f;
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

    struct Cut
    {
        float Windup, Recovery, Reach, Cost;
        int Damage;
        float Pitch, Yaw;
    };
    // Down, left, right, up, high left/right and low left/right.
    constexpr Cut Cuts[] = {
        {.24f,.42f,185,21,54,-80,0}, {.16f,.31f,172,15,36,0,-78},
        {.17f,.30f,175,16,38,0,78}, {.28f,.44f,190,22,56,80,0},
        {.21f,.37f,182,18,45,55,-62}, {.22f,.36f,183,19,46,55,62},
        {.19f,.34f,179,17,42,-55,-62}, {.20f,.35f,180,18,44,-55,62}
    };

    constexpr const char* DirectionName(int Axis)
    {
        constexpr const char* Names[]={"Down","Left","Right","Up","Upper left","Upper right","Lower left","Lower right"};
        return Axis>=0 && Axis<8 ? Names[Axis] : "";
    }

    struct SightStatus
    {
        bool Detected=false;
        float LostTime=0;
        void Update(bool Visible,float Delta)
        {
            if (Visible) LostTime=0;
            else if (Detected) LostTime=1.35f;
            else LostTime=LostTime>Delta ? LostTime-Delta : 0;
            Detected=Visible;
        }
    };

    inline constexpr Cut Jab{.13f,.29f,112,9,16,0,0};
    struct Blade
    {
        static constexpr float ParryWindow=.21f, BlockCost=12.f;
        int Direction = 0;
        float Remaining = 0, GuardTime = 0;
        bool Blocking = false, Pending = false;
        bool Unarmed=false;
        const Cut& Current() const { return Unarmed ? Jab : Cuts[Direction]; }
        float PhaseLeft() const
        {
            const auto& C=Current();
            return Pending ? (Remaining-C.Recovery)/C.Windup : Remaining/C.Recovery;
        }
        bool Start(int Axis,float Energy,bool Bare=false)
        {
            if (Axis<0 || Axis>=8 || Remaining>0 || Blocking || (Bare && Axis!=0) || Energy<(Bare ? Jab : Cuts[Axis]).Cost) return false;
            Unarmed=Bare;
            Direction = Axis;
            Pending = true;
            Remaining = Current().Windup+Current().Recovery;
            return true;
        }
        bool Step(float Dt)
        {
            GuardTime = Blocking ? GuardTime+Dt : 0;
            Remaining = Remaining>Dt ? Remaining-Dt : 0;
            if (!Pending || Remaining>Current().Recovery) return false;
            Pending = false;
            return true;
        }
        int Defend(float& Energy,bool Facing)
        {
            if (!Facing || !Blocking || Energy<BlockCost) return 26;
            Energy -= BlockCost;
            return GuardTime<=ParryWindow ? 0 : 5;
        }
    };

    struct Evasion
    {
        float Time=0;
        static constexpr float Duration=.26f, Cost=24.f;
        static constexpr float Recovery=.52f;
        bool Active() const { return Time>Recovery; }
        bool Start(float& Energy,bool Grounded,bool Occupied)
        {
            if (!Grounded || Occupied || Time>0 || Energy<Cost) return false;
            Energy-=Cost;
            Time=Duration+Recovery;
            return true;
        }
        float Travel(float Dt)
        {
            const float Before=Time;
            Time=Time>Dt ? Time-Dt : 0.f;
            if (Before<=Recovery) return 0;
            const float Left=(Before-Recovery)/Duration;
            const float Right=Time>Recovery ? (Time-Recovery)/Duration : 0;
            return 210.f*(Left*Left-Right*Right);
        }
    };

    struct Carbine
    {
        static constexpr int Capacity = 12;
        static constexpr float ReloadTime=1.45f;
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
            Delay = ReloadTime;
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
