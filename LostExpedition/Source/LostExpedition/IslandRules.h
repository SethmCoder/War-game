#pragma once
namespace Island
{
    enum class Goal { Marker, Blade, Supplies, Plan, Fuse, Radio, Relay, Clear };
    struct Site
    {
        const char* Key;
        const char* Item;
        const char* Task;
        int X, Y;
    };
    constexpr Site Sites[] = {
        {"WR.Marker","Test route marker","Inspect the test marker by the rocks",2600,0},
        {"FA.Blade","Machete","Find a blade in the workshop",900,780},
        {"FA.Kit","Water and rations","Search the stores for provisions",900,-800},
        {"FA.Plan","Operations map","Inspect the operations table",100,680},
        {"FA.Fuse","Receiver fuse","Retrieve the spare fuse",2400,850},
        {"FA.Radio","Radio transcript","Restore the receiver in signals",1950,-740},
        {"FA.Relay","Station codes","Disable surveillance on the jungle trail",5400,0},
        {"","", "Surveillance offline   /   Return to Fort Ardent",0,0},
        {"FA.Tag","Arlen's tag","",2450,-1200},
        {"FA.Med","Field dressing","",-420,-680}
    };
    constexpr Goal Next(bool AtFort,bool Blade,bool Supplies,bool Plan,bool Fuse,bool Radio,bool Relay)
    {
        if (!AtFort) return Goal::Marker;
        if (!Blade) return Goal::Blade;
        if (!Supplies) return Goal::Supplies;
        if (!Plan) return Goal::Plan;
        if (!Fuse) return Goal::Fuse;
        if (!Radio) return Goal::Radio;
        return Relay ? Goal::Clear : Goal::Relay;
    }
    constexpr bool CanUse(Goal Action,bool Fuse,bool Plan,bool Radio)
    {
        if (Action==Goal::Radio) return Fuse && Plan;
        if (Action==Goal::Relay) return Radio;
        return true;
    }
    constexpr int Shore = 30000;
    constexpr int Fort = 60000;
}
