#include "../Source/LostExpedition/RaidCombat.h"
#include <cassert>
#include <initializer_list>

using namespace RaidCombat;

int main()
{
    for (int Rate : {24,30,60,120,144})
    {
        const float Dt = 1.f/Rate;
        Guard Sentry;
        assert(!Sentry.Step(Dt,false,true,1));
        assert(Sentry.State == Mode::Search);
        for (int Frame=0; Frame<5*Rate; ++Frame)
            assert(!Sentry.Step(Dt,false,false,1));
        assert(Sentry.State == Mode::Patrol);
        assert(!Sentry.Step(Dt,true,false,1));
        assert(Sentry.State == Mode::Aim);
        for (int Frame=0; Frame<Rate-1; ++Frame)
            assert(!Sentry.Step(Dt,true,false,1));
        assert(!Sentry.Step(Dt,false,false,1)); // duck at the last moment
        assert(Sentry.State == Mode::Search);
        int Shots = 0;
        for (int Frame=0; Frame<3*Rate; ++Frame)
            Shots += Sentry.Step(Dt,true,false,1);
        assert(Shots == 1);
        Sentry.Hit(50);
        assert(Sentry.State == Mode::Flinch);
        assert(!Sentry.Step(.3f,true,true,1));
        Sentry.Hit(50);
        assert(!Sentry.Step(10,true,true,1) && Sentry.State == Mode::Down);

        int Report = 0;
        for (float T=0; T<Duration(Scene::Contact); T+=Dt)
            Report += Burst(T,T+Dt);
        assert(Report == 5);
        Carbine Gun;
        for (int Round=0; Round<Carbine::Capacity; ++Round)
        {
            assert(Gun.Shoot());
            assert(!Gun.Shoot());
            Gun.Step(.2f);
        }
        assert(!Gun.Shoot());
        Gun.Reload();
        for (int Frame=0; Frame<Rate; ++Frame) Gun.Step(Dt);
        assert(Gun.Reloading && !Gun.Shoot() && Gun.Spare==36);
        Gun.Step(.5f);
        assert(Gun.Loaded==12 && Gun.Spare==24 && !Gun.Reloading);
        Gun.Loaded=9;
        Gun.Spare=2;
        Gun.Reload();
        Gun.Step(2);
        assert(Gun.Loaded==11 && Gun.Spare==0);
        Gun.Reload();
        assert(!Gun.Reloading);
    }
    assert(Burst(2,4)==5);
    assert(Burst(2.45f,2.68f)==1);
    assert(Duration(Scene::Gameplay)==0);
}
