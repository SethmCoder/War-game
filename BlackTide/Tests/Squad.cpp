#include "../Source/LostExpedition/SquadRules.h"
#include <cassert>

int main()
{
    using namespace TideTeam;
    Orders orders;
    for (int rank=0;rank<3;++rank)
    {
        assert(Line(4410,rank,false)<=3160);
        assert(Line(-650,rank,true)>=-585);
        assert(Line(4410,rank,true)<=4050);
    }
    assert(!orders.Support(false,true,400));
    assert(!orders.Support(true,false,400));
    assert(!orders.Support(true,true,2500));
    for (int i=0;i<7;++i)
    {
        assert(orders.NextShooter==i);
        assert(orders.Support(true,true,700));
        assert(!orders.Support(true,true,700));
        orders.Update(2.41f);
    }
    assert(orders.NextShooter==0);
    assert(!orders.Treat(1.95f,30,true,true,false));
    assert(!orders.Treat(.1f,30,true,false,false));
    assert(!orders.Treat(.1f,30,true,true,false));
    assert(orders.Treat(2,30,true,true,false));
    assert(!orders.Treat(2,30,true,true,true));
    assert(!orders.Treat(2,0,true,true,false));
}
