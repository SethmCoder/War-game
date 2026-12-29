#include <initializer_list>
#include <iterator>
#include "../Source/LostExpedition/ComplexRules.h"
#include "../Source/LostExpedition/JointRules.h"
#include "../Source/LostExpedition/DesertRules.h"
#include "../Source/LostExpedition/BlackTideRules.h"
#include "../Source/LostExpedition/MissionLedger.h"
#include <cassert>
#include <cstring>
using namespace Kestrel;
int main()
{
    for(int i=0;i<Count;i++){
        auto site=Places[i];
        assert(site.X>=0 && site.X<14100 && site.Y>-2300 && site.Y<2300);
        assert(std::strncmp(site.Id,"PK.",3)==0);
        for(int j=0;j<i;++j)assert(std::strcmp(site.Id,Places[j].Id)!=0);
    }
    for(unsigned access=0;access<4;access++){
        bool reached[1<<Count]={true};
        bool finished=false;
        for(unsigned mask=0;mask<(1<<Count);mask++){
            if(!reached[mask])continue;
            Progress p{mask,bool(access&1),bool(access&2)};
            assert(!p.Has(Report) || (p.Has(Prison)&&p.Has(Repair)&&p.Has(Ledger)));
            assert(!p.Has(Clinic)||p.Has(Cargo));
            assert(!p.Has(Safehouse)||(p.Has(Clinic)&&p.Has(Courier)));
            assert(!p.Open(Prison)||access||p.Has(Courier));
            assert((p.Next()==Count)==p.Has(Report));
            if(p.Has(Report)&&!p.Has(Imani)&&!p.Has(Clinic)&&!p.Has(Tools)&&!p.Has(Packet))finished=true;
            for(int i=0;i<Count;++i)if(p.Open(Stop(i))){
                assert(!p.Has(Stop(i)));
                reached[mask|(1u<<i)]=true;
            }
        }
        assert(finished);
    }
    Progress early;
    for(auto action:{Ledger,Courier,Prison,Repair,Report}){
        assert(early.Open(action));
        early.Bits|=1u<<action;
    }
    assert(early.Next()==Count && early.Open(Cargo));
    using namespace LedgerRules;
    static_assert(Corroborate("Night manifest","Berth log",3,true,true)==202);
    static_assert(Corroborate("Berth log","Night manifest",2,true,true)==0);
    static_assert(Corroborate("Transfer register","Transit ledger",2,true,true)==108);
    static_assert(Corroborate("Transfer register","Flight plan",2,false,true)==0);
    static_assert(Corroborate("Radio transcript","Station codes",2,true,false)==0);
    static_assert(Corroborate("Transit ledger","Night manifest",2,true,true)==0);
    assert(Progress{}.Open(Meter));
    assert(AtMarket(6880,-300) && !AtMarket(12000,0));
    static_assert(std::size(Campaign)==6);
    static_assert(std::size(RaidGoals)==std::size(BlackTide::Briefs));
    static_assert(std::size(UndergroundGoals)==std::size(Underworks::Missions));
    static_assert(std::size(DesertGoals)==std::size(DryLake::Chapters));
    static_assert(std::size(JointGoals)==std::size(Narrows::Posts));
    int cash=0;
    for(auto job:Jobs){
        assert(!CanRedeem(false,false,true)&&!CanRedeem(true,false,false));
        bool paid=false;
        for(int i=0;i<3;i++)if(CanRedeem(true,paid,true)){cash+=job.Pay;paid=true;}
    }
    assert(cash==110);
    for(auto offer:Stock){
        assert(!CanBuy(cash,offer.Cost,false,true)&&!CanBuy(cash,offer.Cost,true,false));
        assert(CanBuy(cash,offer.Cost,true,true));
        cash-=offer.Cost;
    }
    assert(cash==40 && !CanBuy(cash,41,true,true));
    for(int code=0;code<100;code++)assert(Decode(code/10,code%10)==(code==46));
}
