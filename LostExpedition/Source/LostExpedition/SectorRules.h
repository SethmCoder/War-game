#pragma once
namespace ExpeditionSector
{
    constexpr int Challenges=10, PatrolSize=10;
    struct Pattern { const char* Name; int Limit, Spread, RifleEvery, Seconds; };
    inline constexpr Pattern Patterns[]={
        {"Forward screen",2,32,0,2},{"Crossfire",3,145,5,3},
        {"Rear pursuit",2,180,0,1},{"Relay defense",3,60,4,2},
        {"Silent intercept",2,90,0,3},{"Marksman detail",2,130,3,4},
        {"Pincer",4,155,0,2},{"Countercharge",3,45,0,1},
        {"Split column",3,115,5,2},{"Last reserve",4,90,4,2}
    };
    constexpr Pattern Plan(int mission,int stage)
    {
        return Patterns[stage==9 ? 9 : (mission+stage*(mission%2?2:5))%9];
    }
    // A signal is encoded as a bearing and a clockwise or counterclockwise offset.
    constexpr int Bearing(int mission,int stage){return (mission*7+stage*3+mission/10)%8;}
    constexpr int Shift(int mission,int stage){return (stage%2?-1:1)*(1+(mission+stage)%4);}
    constexpr int Answer(int mission,int stage){return (Bearing(mission,stage)+Shift(mission,stage)+8)%8;}
    constexpr int Wrap(int angle){return (angle%8+8)%8;}
    constexpr bool Cipher(int stage){return stage==1 || stage==4 || stage==7;}
    constexpr bool Clear(int defeated,int stage,int facing)
    {
        return defeated==PatrolSize && (!Cipher(stage) || facing==0);
    }
}
