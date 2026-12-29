#include "../Source/LostExpedition/WorkRules.h"
#include <cassert>
#include <set>
using namespace ExpeditionWork;
int main(){
    std::set<std::string_view> titles;
    int gross=0;
    for(int part=1;part<=5;++part){
        int mains=0,jobs=0,info=0;
        for(const auto& e:Work){
            if(e.Id/1000!=part)continue;
            assert(Lookup(e.Id)==&e && titles.insert(e.Title).second);
            if(e.Pay){++jobs;gross+=e.Pay;if(*e.Intel)++info;}else ++mains;
            if(*e.Legacy)continue;
            assert(e.Region>=0 && e.Region<21);
            assert(Place(e,0)!=Place(e,1));
            for(int i:{0,1})assert(*Markers[Place(e,i)].Label);
            if(!e.Pay){
                const auto* p=Problem(e.Id);
                assert(p && *p->A && *p->B && std::string_view(p->Option[0])!=p->Option[1]);
            }
            if(Audit(e))for(int b=0;b<3;++b)assert(!Resolve(e.Id,true,false,true,false,b));
            int answers=0;
            for(int b=0;b<3;++b){
                assert(!Resolve(e.Id,false,true,true,false,b));
                assert(!Resolve(e.Id,true,false,false,false,b));
                assert(!Resolve(e.Id,true,true,true,true,b));
                answers+=Resolve(e.Id,true,true,true,false,b);
                assert((Serial(e.Id)==Slip(e.Id,b))==(Choice(e.Id,b)==0));
            }
            assert(answers==1);
            bool possible=false;
            for(int area=0;area<=4;area++)for(bool east:{false,true}){
                possible|=Permit(e,part,area,true,east,true,false);
                assert(!Permit(e,part%5+1,area,true,east,true,false));
            }
            assert(possible);
        }
        assert(mains==30 && jobs==120 && info==24);
    }
    assert(SurveyGate(0,120,65,true,false,false)&&!SurveyGate(0,120,65,false,false,false));
    assert(SurveyGate(0,50,200,false,true,false)&&!SurveyGate(45,50,200,false,true,false));
    assert(SurveyGate(0,-150,90,false,false,true)&&!SurveyGate(0,-156,90,false,false,true));
    assert(Wallet(110)&&Wallet(gross)&&!Wallet(-1)&&!Wallet(gross+1));
    assert(!Lookup(1000)&&!Lookup(1031)&&!Lookup(6001));
    assert(!Channel(14799,1400,true,true)&&Channel(14800,1400,false,false));
    assert(!Channel(14800,2300,false,false)&&Channel(14800,2300,true,false));
    assert(Channel(14800,2600,false,true)&&!Channel(14800,2600,true,false));
    assert(!Permit(*Lookup(4017),4,0,true,false,false,false));
    assert(!Permit(*Lookup(5015),5,0,true,true,true,true));
}
