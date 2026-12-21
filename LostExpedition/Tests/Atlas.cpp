#include "../Source/LostExpedition/LocalAtlas.h"
#include <cassert>
#include <set>
#include <string_view>
int main()
{
    using namespace Atlas;
    assert(OfficeRoom(-1500,-900)==0 && OfficeRoom(1500,900)==7 && OfficeRoom(0,0)==-1);
    assert(!Reveal(false,false,false));
    assert(Reveal(false,true,false)&&Reveal(false,false,true)&&Reveal(true,false,false));
    assert(!Visible(false,false,false,false));
    assert(Visible(true,false,false,false) && Visible(false,true,false,false));
    assert(!Visible(true,true,true,true));
    assert(Cell(Fort,0,0)!=Cell(Landing,0,0));
    assert(!OnSheet(Cell(Fort,9000,0),Fort,false));
    assert(OnSheet(Cell(Fort,9000,0),Fort,true));
    assert(!OnSheet(Cell(Fort,6000,0),Archive,true));
    assert(Cell(Fort,-1601,0)<0 && Cell(Fort,0,2400)<0);
    for (int i=0;i<AreaSize;++i)
        assert(Cell(Fort,i%Columns*Tile-1600,i/Columns*Tile-2400)==2*AreaSize+i);
    std::set<std::string_view> discoveries;
    for (auto p: Points)
    {
        assert(discoveries.insert(p.DiscoveryKey()).second);
        auto view=Project(p.Area,p.X>6350);
        assert(view.X(p.X)>98 && view.X(p.X)<1182);
        assert(view.Y(p.Y)+p.LabelOffset>146 && view.Y(p.Y)+p.LabelOffset<575);
    }
    for (auto width:{1280,1920,2560,3440})
    {
        const float scale=std::min(width/1280.f,1080/720.f);
        const float left=(width-1280*scale)/2;
        assert(left>=0 && left+1280*scale<=width);
    }
}
