#include "../Source/LostExpedition/PreferenceRules.h"
#include <cassert>
#include <limits>
int main()
{
    using namespace Preferences;
    assert(Level(.1f,-1,0,10)==0);
    assert(Level(3,1,2,30)==3 && Level(.2f,-1,2,30)==.2f);
    assert(Level(std::numeric_limits<float>::quiet_NaN(),0,2,30)==1);
    assert(Limit(59,1)==60 && Limit(59,-1)==45);
    for (int v : {0,30,45,60,90,120}) assert(Limit(Limit(v,1),-1)==v);
}
