#include "../Source/LostExpedition/ForestRules.h"
#include "../Source/LostExpedition/BlackTideRules.h"
#include <set>
#include <string_view>
#include <cassert>
struct Flags:std::set<std::string_view>{
    bool Contains(const char* id)const{return count(id);}
};
int main()
{
    using namespace TideForest;
    assert(Radius==5*160934.4 && Inside(Drop+Radius,0) && !Inside(Drop,Radius+1));
    assert(Compound(-650,0) && !Compound(-800,0));
    for(const auto& site:Sites){
        assert(Inside(site.X,site.Y));
        assert(std::fmod(site.X,400)==0 && std::fmod(site.Y,400)==0);
    }
    for(double x=Drop;x<=0;x+=50){
        assert(Height(x,Trail(x))==-6);
        assert(std::abs(Trail(x)-Trail(x-50))<40);
    }
    for(double x=Drop-Radius;x<=Drop+Radius;x+=3200)
    for(double y=-Radius;y<Radius;y+=1600){
        const double z=Height(x,y);
        assert(Moisture(x,y)>=0 && Moisture(x,y)<=1);
        assert(std::abs(Moisture(x+.001,y)-Moisture(x,y))<.001);
        assert(std::isfinite(z)&&z>-100 && z<1600);
        assert(std::hypot(Height(x+400,y)-z,Height(x,y+400)-z)<400);
    }
    assert(React(false,false,200)==Response::Flee);
    assert(React(false,true,3000)==Response::Flee);
    assert(React(true,false,900)==Response::Charge);
    assert(React(true,false,100)==Response::Bite);
    assert(!BlackTide::InScanner(2000,0,-1900,0));
    Flags done,found;
    for(auto id:{"BT.Research","BT.Sentry","BT.Yard","BT.Watch","BT.Lobby"}){
        assert(!LiftClear(done));done.insert(id);
    }
    assert(LiftClear(done));
    for(auto id:{"BT.Descent","BT.DetailA","BT.DetailB","BT.DetailC"}){
        assert(!VaultClear(done));done.insert(id);
    }
    assert(VaultClear(done) && !BlackTide::Allowed("BT.Files",found,done));
    done.insert("BT.Vault");
    assert(BlackTide::Allowed("BT.Files",found,done));
    found.insert("BT.Files");
    assert(!BlackTide::Allowed("BT.Files",found,done));
}
