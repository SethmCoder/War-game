#include "../Source/LostExpedition/FieldGait.h"
#include "../Source/LostExpedition/FieldSense.h"
#include "../Source/LostExpedition/PalmGeometry.h"
#include <cassert>

int main()
{
    using namespace Field;
    assert(NoticeCasualty(500,.7f,true,false));
    assert(!NoticeCasualty(500,.7f,false,false) && !NoticeCasualty(500,.7f,true,true));
    assert(CanRespond(true,true,false,1200) && !CanRespond(true,false,false,1200));
    assert(!CanRespond(true,true,true,900) && !CanRespond(true,true,false,2000));
    assert(HearsFootsteps(900,690,false,false));
    assert(!HearsFootsteps(900,690,false,true));
    assert(!HearsFootsteps(250,170,true,false));
    assert(!HearsFootsteps(20,0,false,false));
    for (int fps : {24,30,60,120,144})
    {
        const float dt=1.f/fps;
        Perception eyes;
        for (int i=0;i<fps;++i)
        {
            assert(!eyes.Update(dt,200,1,1800,false,false,true));
            assert(!eyes.Update(dt,500,-1,1800,false,true,false));
        }
        assert(!eyes.Confirmed);
        for (int i=0;i<fps;++i) eyes.Update(dt,660,1,1800,false,true,false);
        assert(eyes.Confirmed);
        assert(!eyes.Update(dt,660,1,1800,false,false,false));
        for (int i=0;i<fps*3;++i) eyes.Update(dt,660,1,1800,false,false,false);
        assert(!eyes.Confirmed && eyes.Awareness==0);
        Perception standing, low;
        for (int i=0;i<fps/2;++i)
        {
            standing.Update(dt,650,1,1800,false,true,false);
            low.Update(dt,650,1,1800,true,true,false);
        }
        assert(standing.Confirmed && !low.Confirmed);
    }
    for (bool crouch : {false,true})
        for (bool air : {false,true})
            for (float speed : {0.f,175.f,420.f,700.f})
                for (int i=0;i<360;++i)
                {
                    const float half=crouch ? 60 : 96;
                    const auto p=Solve(i*.017453293f,speed,half,crouch,air);
                    assert(p.AnkleZ-9>=-half);
                    assert(p.KneeZ>p.AnkleZ);
                    assert(std::abs(std::hypot(p.KneeX,p.KneeZ+9)-42)<.001f);
                    assert(std::abs(std::hypot(p.KneeX-p.AnkleX,p.KneeZ-p.AnkleZ)-42)<.001f);
                }
    for (int fan=0;fan<10;++fan)
    {
        int triangles=0;
        Frond(210,1.29f-fan*.097f,.82f,8,[&](LeafPoint a,LeafPoint b,LeafPoint c)
        {
            const float area=(b.Out-a.Out)*(c.Across-a.Across)-(c.Out-a.Out)*(b.Across-a.Across);
            assert(area>0);
            ++triangles;
        });
        assert(triangles==32);
    }
}
