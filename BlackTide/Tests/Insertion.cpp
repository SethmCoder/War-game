#include "../Source/LostExpedition/RaidCombat.h"
#include "../Source/LostExpedition/ForestRules.h"
#include <cassert>
#include <set>
#include <string_view>
int main()
{
    using namespace TideInsertion;
    using namespace TideForest;
    struct Flags:std::set<std::string_view>{
        bool Contains(const char* id)const{return count(id);}
    } found;
    assert(!HasTiming(found));
    found.insert("BT.Cache.Logging spur");
    assert(!HasTiming(found));
    found.insert("BT.Cache.Dry creek camp");
    assert(HasTiming(found));
    assert(Drop<-100000 && Height(Drop-160,-345)==-6);
    assert(RaidCombat::Duration(RaidCombat::Scene::Insertion)==Duration);
    for(int fps:{24,30,60,120})
    {
        auto previous=At(0);
        for(int frame=1;frame<=fps*Duration;++frame)
        {
            const double t=double(frame)/fps;
            const auto pose=At(t);
            assert(pose.Z>=-6 && pose.Door>=0 && pose.Door<=1);
            if(t<=Touch)assert(pose.Z<=previous.Z);
            if(t>=Lift)assert(pose.Z>=previous.Z);
            if(pose.Door>0)assert(pose.Z==-6 && t>=Touch && t<=Lift);
            if(t>=Lift)assert(pose.Door==0);
            previous=pose;
        }
    }
    for(int i=0;i<8;++i)
    {
        assert(TideInsertion::Exit(Touch,i)==0);
        assert(TideInsertion::Exit(Lift,i)==1);
    }
    assert(At(Duration).Z>2500);
    assert(KnownRoad(false,false,false)<KnownRoad(false,false,true));
    assert(KnownRoad(false,false,true)<KnownRoad(false,true,false));
    assert(KnownRoad(true,false,false)==0);
    assert(React(true,false,900,true)==Response::Rest);
    assert(React(true,false,400,true)==Response::Charge);
    assert(React(false,false,400,true)==Response::Flee);
    assert(React(true,true,900,true)==Response::Charge);
}
