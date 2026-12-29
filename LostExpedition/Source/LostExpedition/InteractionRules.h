#pragma once
#include <string_view>

namespace Interaction
{
    struct Label { std::string_view Id; const char* Action; const char* Name; };
    inline constexpr Label Labels[] = {
        {"BT.Kit","Check","Entry kit"}, {"BT.Observed","Study","Perimeter feed"},
        {"BT.Bypass","Interrupt","Scanner uplink"}, {"BT.Research","Compare","Trial power logs"},
        {"BT.Files","Examine","Namarra dossier"}, {"WR.Marker","Inspect","Test route marker"},
        {"FA.Plan","Examine","Operations map"}, {"FA.Radio","Access","Radio receiver"},
        {"FA.Relay","Disable","Surveillance relay"}, {"FA.Tag","Examine","Arlen's tag"},
        {"PK.Imani","Talk","Imani Vale"}, {"PK.Cargo","Collect","Clinic shipment"},
        {"PK.Clinic","Deliver","Clinic shipment"}, {"PK.Courier","Help","Missing courier"},
        {"PK.Safe","Read","Imani's note"}, {"PK.Rook","Release","Rook"},
        {"PK.Repair","Talk","Rook"}, {"PK.Ledger","Copy","Transit ledger"},
        {"PK.Report","Decode manifest with","Rook"},
        {"PK.Tools","Recover","Union tool case"}, {"PK.Packet","Recover","Sealed dispatch"}, {"PK.Meter","Recover","Clinic meter"}
    };
    constexpr Label Lookup(std::string_view Id)
    {
        for (const auto& Row : Labels) if (Row.Id==Id) return Row;
        return {{}, "Collect", nullptr};
    }
    constexpr bool Reachable(double Distance,bool Blocked)
    {
        return Distance>=0 && Distance<=250 && !Blocked;
    }
    constexpr bool CanLootLocker(bool Emptied,int Owned)
    {
        return !Emptied && Owned==0;
    }
    constexpr bool Eligible(bool Collected,int Count,bool Ready)
    {
        return !Collected && Count>0 && Ready;
    }
}
