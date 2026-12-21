#include "../Source/LostExpedition/RaidCombat.h"
#include <cassert>
#include <string_view>
#include "../Source/LostExpedition/FieldSense.h"
#include <initializer_list>

using namespace RaidCombat;

int main()
{
    const std::string_view names[]={"Down","Left","Right","Up","Upper left","Upper right","Lower left","Lower right"};
    for (int i=0;i<8;++i) assert(DirectionName(i)==names[i]);
    assert(!*DirectionName(-1) && !*DirectionName(8));
    for(int fps : {15,30,60,144})
    for(int i=0;i<=8;++i){
        Blade action;
        const bool bare=i==8;
        const auto& move=bare ? Jab : Cuts[i];
        assert(!action.Start(i%8,move.Cost-1,bare));
        assert(action.Start(i%8,move.Cost,bare));
        assert(action.Current().Reach==move.Reach);
        int hits=0;
        for(int tick=0;tick<fps;++tick){
            if(action.Remaining>0) assert(!action.Start(0,100));
            hits+=action.Step(1.f/fps);
            assert(action.PhaseLeft()>=0 && action.PhaseLeft()<=1.001f);
        }
        assert(hits==1 && action.Start(0,100) && !action.Unarmed);
    }
    Field::Perception guard;
    SightStatus sight;
    auto observe=[&](bool clear,float dt){
        guard.Update(dt,100,1,800,false,clear,true);
        sight.Update(guard.Tracking,dt);
    };
    observe(false,.1f);
    assert(!sight.Detected && !sight.LostTime && guard.Awareness>0);
    observe(true,.2f);
    assert(sight.Detected);
    observe(false,.1f);
    assert(guard.Confirmed && !sight.Detected && sight.LostTime>0);
    observe(true,.1f);
    assert(sight.Detected && !sight.LostTime);
    observe(false,.1f);
    observe(false,1.4f);
    assert(!sight.Detected && !sight.LostTime);
    for (int Rate : {24,30,60,120,144})
    {
        const float Dt = 1.f/Rate;
        Evasion dodge;
        float stamina=23;
        assert(!dodge.Start(stamina,true,false));
        stamina=50;
        assert(!dodge.Start(stamina,false,false));
        assert(!dodge.Start(stamina,true,true));
        assert(dodge.Start(stamina,true,false) && stamina==26);
        float travelled=0;
        for (int frame=0;frame<Rate;++frame)
        {
            travelled+=dodge.Travel(Dt);
            if (frame<Rate/2) assert(!dodge.Start(stamina,true,false));
        }
        assert(travelled>209.99f && travelled<210.01f);
        assert(dodge.Start(stamina,true,false));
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
