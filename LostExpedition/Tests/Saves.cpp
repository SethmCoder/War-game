#include "../Source/LostExpedition/SaveRules.h"
#include <cassert>
#include <limits>
using namespace ExpeditionDisk;
int main()
{
    assert(Latest(-1,-1)==-1 && Latest(0,-1)==0 && Latest(-1,0)==1);
    assert(Latest(88,89)==1 && Latest(92,89)==0);
    assert(Valid(1,100,0,12,36) && Valid(2,1,100,0,0));
    assert(Valid(3,100,0,0,0) && Valid(4,100,0,0,0) && Valid(5,100,0,0,0) && Current==5);
    assert(NeedsFieldDefaults(1) && NeedsFieldDefaults(2) && !NeedsFieldDefaults(3));
    assert(!Valid(6,100,0,0,0) && !Valid(2,0,0,0,0));
    assert(!Valid(2,100,0,13,0) && !Valid(1,90,0,0,-1));
    assert(!Valid(2,100,std::numeric_limits<float>::quiet_NaN(),0,0));
    int times[2]={-1,-1};
    for (int i=0;i<500;++i)
    {
        int target=WriteTarget(times[0],times[1]);
        assert(target!=Latest(times[0],times[1]));
        times[target]=i;
        assert(Latest(times[0],times[1])==target);
        times[target]=-1; // corrupted latest write
        if (i) assert(times[Latest(times[0],times[1])]==i-1);
        times[target]=i;
    }
}
