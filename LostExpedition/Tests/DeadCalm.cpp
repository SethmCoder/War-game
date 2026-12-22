#include "../Source/LostExpedition/SeaLayout.h"
#include "../Source/LostExpedition/CampaignTrail.h"
#include <array>
#include <cassert>
#include <cmath>
#include <queue>
#include <string>
#include <vector>

using namespace SeaRoute;

// Conservative walking clearance in the same box layout emitted into UE.
// Excludes jumping, moving guards and camera collision.
static void Walk(Area zone,bool open,int blockedEntrance=0)
{
    struct Box { Vec Center, Size; };
    std::vector<Box> boxes;
    Layout(zone,[&](Vec center,Vec size,Finish,bool solid=true) {
        if (solid) boxes.push_back({center,size});
    });
    if (blockedEntrance) boxes.push_back({{double(blockedEntrance),-1880,130},{850,45,260}});
    if (zone==AegisDock && !open) boxes.push_back({GateCenter,GateSize});
    for (int i=0;i<Count;++i)
        if (Sites[i].Zone==zone && !(i==Dock && open))
            boxes.push_back({{double(Sites[i].X),double(Sites[i].Y),86},StationSize});
    auto clear=[&](int x,int y){
        bool floor=false;
        for (const auto& b:boxes)
        {
            const double dx=std::abs(x-b.Center.X)-b.Size.X/2;
            const double dy=std::abs(y-b.Center.Y)-b.Size.Y/2;
            const double top=b.Center.Z+b.Size.Z/2;
            if (top==0 && dx<=0 && dy<=0) floor=true;
            if (top>0 && b.Center.Z-b.Size.Z/2<194 && dx<=44 && dy<=44) return false;
        }
        return floor;
    };
    assert(clear(225,0));
    std::array<bool,Count> reached{};
    std::queue<std::pair<int,int>> pending;
    bool visited[301][350]={};
    pending.emplace(225,0);
    while (!pending.empty())
    {
        auto [x,y]=pending.front();
        pending.pop();
        if (x< -900 || x>6500 || y< -6300 || y>2300) continue;
        auto& seen=visited[(x+900)/25][(y+6300)/25];
        if (seen) continue;
        seen=true;
        if (!clear(x,y)) continue;
        for (int i=0;i<Count;++i)
            if (Sites[i].Zone==zone && std::hypot(x-Sites[i].X,y-Sites[i].Y)<175) reached[i]=true;
        for (int d:{-25,25}) { pending.emplace(x+d,y); pending.emplace(x,y+d); }
    }
    if (HasAnnex(zone))
    {
        for(int i=0;i<Count;++i) if(Sites[i].Zone==zone) assert(reached[i]);
        for(int x:{2175,5500}) for(int y=-5560;y<=-3240;y+=20) assert(clear(x,y));
    }
    if (zone==Glass) assert(reached[Samples] && reached[Launch]);
    if (zone==Graycap) assert(reached[Plan] && reached[Crossing]);
    if (zone==Blackwater) assert(reached[Orders] && reached[Vessel] && reached[Command]);
    if (zone==AegisDock)
    {
        assert(reached[Board] && reached[Dock]);
        assert(reached[Manifest]==open && reached[Berth]==open);
    }
}

int main()
{
    Walk(Glass,true);
    Walk(Graycap,true);
    Walk(Blackwater,true);
    // Each path must work even when the opposite entrance is blocked.
    for (auto island:{Glass,Graycap,Blackwater})
        for(int blocked:{1925,5475}) Walk(island,true,blocked);
    Walk(AegisDock,false);
    Walk(AegisDock,true);
    Progress p{};
    assert(!p.Enabled(Ferry));
    p.Report=true;
    assert(p.Enabled(Ferry));
    p.Zone=Glass;
    assert(!p.Enabled(Launch) && p.Enabled(Samples));
    assert(p.Enabled(Clinic) && !p.Enabled(Diversion));
    p.Treated=true;
    assert(!p.Enabled(Clinic) && p.Next()==Samples);
    p.Research=true;
    assert(p.Enabled(Launch) && !p.Enabled(Samples));
    p.Zone=Graycap;
    assert(p.Enabled(Plan) && !p.Enabled(Crossing));
    assert(p.Enabled(Diversion));
    p.Diverted=true;
    assert(!p.Enabled(Diversion) && p.Next()==Plan);
    p.Flight=true;
    assert(p.Enabled(Crossing));
    p.Zone=Blackwater;
    assert(!p.Enabled(Vessel) && p.Enabled(Orders));
    assert(p.Enabled(Recall));
    p.Recalled=true;
    assert(!p.Enabled(Recall) && p.Next()==Orders);
    p.Naval=true;
    assert(p.Enabled(Command) && !p.Enabled(Vessel));
    p.Released=true;
    assert(p.Enabled(Vessel));
    for (bool chapter:{true,false}) for (bool reverse:{true,false})
    {
        std::vector<std::string> events={chapter ? "Chapter.DeadCalm" : "Blackwater"};
        Aegis::Trail game;
        auto load=[&](){
            assert(Aegis::Restore(game,!chapter,int(events.size()),[&](int i){return events[i];}));
            return Progress{AegisDock,false,false,false,game.Has("Dock"),game.Has("Manifest"),
                game.Has("BerthLog"),game.Has("Board")};
        };
        auto route=load();
        assert(route.Enabled(Dock) && route.Enabled(Board) && !route.CanLink());
        assert(!route.Enabled(Manifest) && !route.Enabled(Berth));
        events.push_back("Dock");
        route=load();
        assert(route.Enabled(Manifest) && route.Enabled(Berth) && !route.Enabled(Dock));
        events.push_back(reverse ? "BerthLog" : "Manifest");
        route=load();
        assert(!route.CanLink() && route.Next()==(reverse ? Manifest : Berth));
        events.push_back(reverse ? "Manifest" : "BerthLog");
        route=load();
        assert(route.Next()==Board && route.CanLink());
        events.push_back("Board");
        route=load();
        assert(!route.CanLink() && route.Linked && game.Mission==2);
    }
}
