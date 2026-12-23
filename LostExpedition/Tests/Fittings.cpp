#include "../Source/LostExpedition/CityFittings.h"
#include "../Source/LostExpedition/CityLayout.h"
#include <cassert>
#include <cmath>
#include <cstdio>
using namespace Aegis;
int main()
{
    using namespace SeaRoute;
    bool furnished[DistrictCount]={};
    for(const auto& f:Fittings)
    {
        furnished[f.Area]=true;
        const auto origin=Zones[f.Area];
        auto hit=[&](Vec p,Vec s,Finish,bool solid=true){
            if(!solid || std::abs(p.X-origin.X-f.X)>=(s.X+f.Width)*.5 ||
                std::abs(p.Y-origin.Y-f.Y)>=(s.Y+f.Depth)*.5 ||
                std::abs(p.Z-origin.Z-f.Z-f.Height*.5)>=(s.Z+f.Height)*.5)return;
            std::fprintf(stderr,"%s %s (%d,%d) intersects %.0f %.0f %.0f\n",origin.Name,f.Model,f.X,f.Y,p.X-origin.X,p.Y-origin.Y,p.Z-origin.Z);
            assert(false);
        };
        Layout(AegisDock,hit);
        BuildPlatforms(hit);
        for(const auto& s:Aegis::Sites)if(s.D==f.Area)
        {
            if(s.Type==AidCase)
            {
                hit({double(origin.X+s.X),double(origin.Y+s.Y),origin.Z+85.5},{54,36,11},Steel);
                continue;
            }
            hit({double(origin.X+s.X),double(origin.Y+s.Y),origin.Z+90.},{74,84,180},Steel);
        }
        bool supported=f.Z==0 || f.Z>=200;
        for(const auto& g:Fittings) if(&g!=&f && g.Area==f.Area)
        {
            hit({double(origin.X+g.X),double(origin.Y+g.Y),origin.Z+g.Z+g.Height*.5},
                {double(g.Width),double(g.Depth),double(g.Height)},Steel);
            if(g.Z+g.Height==f.Z && std::abs(f.X-g.X)*2+f.Width<=g.Width &&
                std::abs(f.Y-g.Y)*2+f.Depth<=g.Depth)supported=true;
        }
        assert(supported);
    }
    for(bool ok:furnished)assert(ok);
}
