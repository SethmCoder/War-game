#include "../Source/LostExpedition/IslandRules.h"
#include "../Source/LostExpedition/RaidCombat.h"
#include <cassert>
#include <cstring>
#include <initializer_list>

int main()
{
    using namespace Island;
    for (int flags=0; flags<64; ++flags)
    {
        bool blade=flags&1, food=flags&2, plan=flags&4, fuse=flags&8, radio=flags&16, relay=flags&32;
        assert(Next(false,blade,food,plan,fuse,radio,relay)==Goal::Marker);
        auto task=Next(true,blade,food,plan,fuse,radio,relay);
        int expected=1;
        while (expected<7 && (flags & (1<<(expected-1)))) ++expected;
        assert(static_cast<int>(task)==expected);
        assert(CanUse(Goal::Radio,fuse,plan,radio)==(fuse && plan));
        assert(CanUse(Goal::Relay,fuse,plan,radio)==radio);
        assert(CanUse(task,fuse,plan,radio));
    }
    for (const auto& a : Sites)
    {
        assert(a.X>-1500 && a.X<6300 && a.Y>-2300 && a.Y<2300);
        for (const auto& b : Sites)
            if (&a!=&b) assert(std::strcmp(a.Key,b.Key)!=0);
    }
    using namespace RaidCombat;
    assert(Duration(Scene::WhiteRain)>7.1f);
    for (int fps : {24,30,60,120,144})
    {
        for (int axis=0;axis<8;++axis)
        {
            Blade sword;
            const auto& profiles=Cuts[axis];
            assert(!sword.Start(axis,profiles.Cost-1));
            assert(sword.Start(axis,profiles.Cost));
            assert(!sword.Start(axis,100));
            int hits=0;
            for (int frame=1;frame<=fps;++frame)
            {
                if (sword.Step(1.f/fps))
                {
                    ++hits;
                    assert(float(frame)/fps>=profiles.Windup-.001f);
                    assert(float(frame)/fps<=profiles.Windup+1.01f/fps);
                }
            }
            assert(hits==1 && sword.Remaining==0);
        }
    }
    Blade b;
    assert(!b.Start(-1,100) && !b.Start(8,100));
    b.Blocking=true;
    assert(!b.Start(1,100));
    float energy=30;
    b.Step(.2f);
    assert(b.Defend(energy,false)==26 && energy==30);
    assert(b.Defend(energy,true)==0 && energy==18);
    b.Step(.02f);
    assert(b.Defend(energy,true)==5 && energy==6);
    assert(b.Defend(energy,true)==26 && energy==6);
}
