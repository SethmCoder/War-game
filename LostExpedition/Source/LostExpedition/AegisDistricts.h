#pragma once
#include <array>
#include <cstddef>

namespace Aegis
{
    enum District { Cargo, Hub, Residential, Industry, Military, Research, Aviation, Lower, Defense, DistrictCount };
    enum class Condition { Operational, Investigated, Threatened, Damaged, Disabled, Evacuating, Evacuated, Collapsed };
    inline constexpr const char* DistrictIds[]={"Cargo","Hub","Residential","Industry","Military","Research","Aviation","Lower","Defense"};
    inline constexpr const char* Conditions[]={"Operational","Investigated","Under threat","Damaged","Disabled","Evacuating","Evacuated","Collapsed"};

    struct City
    {
        std::array<Condition,DistrictCount> State{};
        bool Alarm=false;
        bool Flooded=false;
        bool Discovered(District D) const { return State[D]!=Condition::Operational; }
        bool Running(District D) const
        {
            return State[D]!=Condition::Disabled && State[D]!=Condition::Collapsed && State[D]!=Condition::Evacuated;
        }
        bool Resupply() const { return Running(Cargo) && Running(Industry); }
        bool Coordinated() const { return Running(Hub) && Running(Military); }
        bool SafeToLeave() const
        {
            if (State[Residential]!=Condition::Evacuated) return false;
            for (int i=0;i<DistrictCount;++i)
                if (i!=Residential && State[i]!=Condition::Disabled) return false;
            return true;
        }
        void ShutDown(District D)
        {
            if (D==Residential || !Discovered(D) || !Running(D)) return;
            State[D]=Condition::Disabled;
            if (D==Lower) Flooded=true;
        }
        void Collapse()
        {
            if (!SafeToLeave()) return;
            for (int i=0;i<DistrictCount;++i) if (i!=Residential) State[i]=Condition::Collapsed;
        }
    };
}
