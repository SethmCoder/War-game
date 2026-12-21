#include "../Source/LostExpedition/Namarra.h"
#include "../Source/LostExpedition/FieldCatalog.h"
#include "../Source/LostExpedition/IslandRules.h"
#include "../Source/LostExpedition/KestrelRules.h"
#include "../Source/LostExpedition/SeaRoute.h"
#include <set>
#include <cassert>
using namespace Namarra;
struct State:std::set<std::string_view>
{
    bool Contains(std::string_view key) const { return count(key)!=0; }
};
int main()
{
    static_assert(std::size(Roster)==14 && Military==10 && std::size(CastOrder)==13);
    std::set<int> slots={1};
    for (int i:CastOrder) assert(i>=0 && i<Count && slots.insert(i).second);
    assert(CastOrder[6]==2 && slots.size()==14);
    State names;
    for (const auto& m:Roster) assert(names.insert(m.Name).second && *m.Post && *m.History && *m.Note);
    State done;
    done.insert("NE.Preparing");
    assert(!Allowed(Depart,done));
    for (int i=Depart-1;i>=0;--i)
    {
        assert(Allowed(i,done));
        done.insert(Sites[i].Key);
        assert(!Allowed(i,done));
    }
    assert(Allowed(Depart,done));
    done.erase("NE.Preparing");
    done.insert("WR.Landed");
    auto reverse=done;
    for(int i:{Listen,Survey,Scout}){
        assert(Allowed(i,reverse) && !Allowed(Report,reverse));
        reverse.insert(Sites[i].Key);
    }
    assert(Allowed(Report,reverse));
    for (int i=Scout;i<=Report;++i)
    {
        const auto restored=done;
        assert(Next(restored)==i && Allowed(i,restored));
        assert(Allowed(Report,restored)==(i==Report));
        done.insert(Sites[i].Key);
    }
    assert(Next(done)==Total);
    done.insert("FA.Awake");
    assert(!Allowed(Canopy,done));
    done.insert("FA.Offline");
    assert(Allowed(Canopy,done));
    done.insert("NE.Search");
    for (int i=Binder;i<Leave;++i)
    {
        assert(Allowed(i,done) && Index(Sites[i].Key)==i);
        assert(Pack::Find(Sites[i].Label).Group==Pack::Documents);
    }
    for (int i:{Movement,Route,Log,Binder})
    {
        assert(!Allowed(Leave,done));
        done.insert(Sites[i].Key);
    }
    assert(Allowed(Leave,done));
    Kestrel::Progress P{};
    for (int i=0;i<Kestrel::Count;++i)
    {
        assert(P.Open(Kestrel::Stop(i)));
        P.Bits|=1u<<i;
    }
    SeaRoute::Progress sea{SeaRoute::Port,true,false,false,false,false,false,false};
    assert(sea.Enabled(SeaRoute::Ferry));
    sea.Zone=SeaRoute::Glass;
    assert(sea.Enabled(SeaRoute::Samples));
    sea.Research=true;
    assert(sea.Enabled(SeaRoute::Launch));
    sea.Zone=SeaRoute::Graycap;
    assert(sea.Enabled(SeaRoute::Plan));
    sea.Flight=true;
    assert(sea.Enabled(SeaRoute::Crossing));
    sea.Zone=SeaRoute::Blackwater;
    assert(sea.Enabled(SeaRoute::Orders) && !sea.Enabled(SeaRoute::Vessel));
    sea.Naval=true;
    assert(sea.Enabled(SeaRoute::Command));
    sea.Released=true;
    assert(sea.Enabled(SeaRoute::Vessel));
    for (int fps:{30,60,120})
    {
        Boat b,miss;
        for (int i=0;i<12*fps && b.X<14800;++i)
        {
            b.Move(1,i<fps*.29 ? 1:0,1./fps);
            miss.Move(1,0,1./fps);
            if (i==4*fps) b=Boat{b.X,b.Y,b.Yaw,b.Speed};
        }
        assert(b.Clear() && !miss.Clear());
    }
}
