#include "../Source/LostExpedition/CityLayout.h"
#include <cassert>
#include <array>
#include <cmath>

int main()
{
    using namespace SeaRoute;
    std::array<int,FinishCount> uses{};
    auto inspect=[&](Vec,Vec size,Finish f,bool solid=true)
    {
        assert(f>=Navy && f<FinishCount);
        if(f<WalkTile) return;
        assert(solid && size.X>0 && size.Y>0 && size.Z>0);
        for(double n:{size.X,size.Y,size.Z}) assert(std::floor(n)==n);
        ++uses[f];
    };
    for(auto area:{Glass,Graycap,Blackwater,AegisDock}) Layout(area,inspect);
    Aegis::BuildPlatforms(inspect);
    for(int f=WalkTile;f<FinishCount;++f) assert(uses[f]>0);
    assert(uses[WalkTile]==20*int(std::size(Aegis::Bridges)));
    assert(uses[GangwayMetal]==uses[WalkTile]);
    assert(uses[CoastalPier]==1 && uses[Runway]==1 && uses[NavyPier]==1);
}
