#pragma once
#include <cmath>
#include <algorithm>

namespace TideForest
{
    // Centimetres relative to the original compound pad. West is negative X.
    inline constexpr double Drop=-135000., Radius=804672., Tile=6400., Depth=-2000.;
    struct Site { double X,Y; const char* Name; };
    inline constexpr Site Sites[]={
        {-101600,16800,"Logging spur"},{-64400,-22400,"Dry creek camp"},
        {-165600,-71600,"West repeater"},{-284400,142800,"Survey camp"},
        {121200,202400,"East supply post"},{-495200,-217200,"Old relay"},
        {181600,-462400,"North ridge"},{-244800,641600,"South watch"},
        {-892400,103200,"Outer listening post"},{604400,168000,"East boundary camp"}
    };
    inline double Trail(double x)
    {
        if(x<=Drop || x>=-6400.)return 0;
        const double t=(x-Drop)/(-6400.-Drop);
        return 9300.*std::sin(6.283185307*t)*std::sin(3.141592654*t);
    }
    inline double Height(double x,double y)
    {
        // Keep the insertion clearing, base apron and approach level.
        const double apron=std::max(std::abs(x-2200.)-4000.,std::abs(y)-2200.);
        const double dz=std::hypot(x-Drop,y)-1600.;
        const double corridor=std::max({Drop-x,x,std::abs(y-Trail(x))-750.});
        const double edge=std::min({apron,dz,corridor});
        const double blend=std::clamp(edge/11000.,0.,1.);
        return -6.+blend*(680.+400.*std::sin(x*.00012)*std::cos(y*.00019)
            +270.*std::sin((x+y)*.00031)+90.*std::cos((x-y)*.00066));
    }
    // Continuous in world coordinates so neighboring streamed cells share edge values.
    inline double Moisture(double x,double y)
    {
        const double pools=.31*std::sin(x/1120.+std::cos(y/2000.))+.24*std::cos((x-y)/760.);
        return std::clamp(.57+pools-Height(x,y)/2150.,0.,1.);
    }
    inline bool Inside(double x,double y){return std::hypot(x-Drop,y)<=Radius;}
    inline bool Compound(double x,double y){return x>=-700 && x<=5100 && std::abs(y)<=1500;}
    enum class Response { Rest,Flee,Charge,Bite };
    inline Response React(bool hostile,bool shot,double distance,bool quiet=false)
    {
        if(hostile && quiet && !shot && distance>550)return Response::Rest;
        if(hostile && distance<1250)return distance<120?Response::Bite:Response::Charge;
        return shot || distance<1650 ? Response::Flee:Response::Rest;
    }
    template<class Flags> bool LiftClear(const Flags& done)
    {
        if(done.Contains("Evidence.2.1") || done.Contains("Evidence.2.2"))return done.Contains("BT.Research");
        return done.Contains("BT.Research") && done.Contains("BT.Sentry") &&
            done.Contains("BT.Yard") && done.Contains("BT.Watch") && done.Contains("BT.Lobby");
    }
    template<class Flags> bool VaultClear(const Flags& done)
    {
        if(done.Contains("Evidence.2.1") || done.Contains("Evidence.2.2") || done.Contains("Evidence.3.1") || done.Contains("Evidence.3.2"))return done.Contains("BT.Descent");
        return done.Contains("BT.Descent") && done.Contains("BT.DetailA") &&
            done.Contains("BT.DetailB") && done.Contains("BT.DetailC");
    }
}
