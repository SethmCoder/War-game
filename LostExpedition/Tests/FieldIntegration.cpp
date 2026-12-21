#include "../Source/LostExpedition/FieldCare.h"
#include "../Source/LostExpedition/FieldOps.h"
#include <cassert>
#include <limits>
struct Body {float Water=100,Bleed=0,Burn=0,Fracture=0;};
int main()
{
    Body b;
    Care::Hit(b,28,Care::Trauma::Cut);
    Care::Hit(b,30,Care::Trauma::Impact);
    Care::Hit(b,15,Care::Trauma::Heat);
    assert(Care::Mobility(b)<1 && Care::Advance(b,10,false)>0 && b.Water<100);
    Care::Dress(b);
    assert(!b.Burn && !b.Bleed && Care::Advance(b,22,false)==0 && Care::Mobility(b)==1);
    Care::Advance(b,1200,true);
    assert(b.Water==0 && Care::Mobility(b)<1 && Care::Valid(b));
    b.Water=std::numeric_limits<float>::quiet_NaN();
    assert(!Care::Valid(b));
}
