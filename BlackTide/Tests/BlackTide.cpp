#include "../Source/LostExpedition/BlackTideRules.h"
#include <cassert>
#include <initializer_list>
using namespace BlackTide;
int main()
{
    auto Stage = Current(false,false,false);
    assert(!CanExtract(Stage,0,0,90));
    Stage = Current(true,false,false);
    assert(Stage == Phase::Archive && !CanExtract(Stage,0,0,90));
    Stage = Current(true,true,false);
    assert(!CanExtract(Stage,301,0,95));
    assert(!CanExtract(Stage,0,0,300));
    assert(CanExtract(Stage,-120,100,95));
    assert(!CanExtract(Current(true,true,true),0,0,95));
    for (int FPS : {30,60,120})
    {
        float Meter = 0;
        for(int i=0;i<FPS;i++) Meter = Exposure(Meter,InScanner(2000,50,90,0),1.f/FPS);
        assert(Meter == 1);
        for(int i=0;i<3*FPS;i++) Meter = Exposure(Meter,InScanner(2000,500,90,0),1.f/FPS);
        assert(Meter == 0);
    }
}
