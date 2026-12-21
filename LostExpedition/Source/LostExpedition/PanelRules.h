#pragma once
namespace Panels
{
    enum class Destination { Stay, Game, Pause, Title, Inventory };
    template<class Name>
    Destination ReturnTo(const Name& Page,const Name& SettingsCaller,const Name& OverlayCaller)
    {
        if (Page=="Title") return Destination::Stay;
        if (Page=="Settings") return SettingsCaller=="Title" ? Destination::Title : Destination::Pause;
        if (Page=="Document") return Destination::Inventory;
        if (Page=="Confirm" || ((Page=="Map" || Page=="Inventory") && OverlayCaller=="Paused"))
            return Destination::Pause;
        return Destination::Game;
    }
}
