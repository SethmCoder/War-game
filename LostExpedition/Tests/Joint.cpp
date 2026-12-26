#include "../Source/LostExpedition/JointRules.h"
#include "../Source/LostExpedition/FieldCatalog.h"
#include <set>
#include "../Source/LostExpedition/JointEntry.h"
#include <cassert>
struct Flags:std::set<std::string_view>{
 void AddUnique(const char* id){insert(id);}
 bool Contains(const char* k)const{return count(k)>0;}
};
int main(){
 using namespace Narrows;
 Flags briefing;
 assert(PrepareBriefing(briefing) && !Read(briefing).Eligible());
 briefing.insert("JO.Start");
 assert(Read(briefing).Valid() && Read(briefing).Ready(0));
 assert(!PrepareBriefing(briefing));
 assert(FerryX(401400,false,90)==401400);
 assert(FerryX(401400,true,1)==401820);
 assert(FerryX(408990,true,.5)==409000);
 assert(FerryX(409000,true,5)==409000);
 for(int i=0;i<16;i++){
    assert(Find(Posts[i].Id)==i);
    assert(Pack::Find(Posts[i].Title).Action==Pack::Read);
 }
 Convoy c;
 for(int i=0;i<188;i++) c.Step(.02,1,i<100?1:0,false);
 bool parked=false;
 for(int i=0;i<60;i++) parked=c.Step(.02,0,0,true);
 assert(parked);
 for(int mask=0;mask<8;mask++){
    Flags k;
    k.insert("JO.Start");k.insert("DB.Depart");k.insert("DB.Home");
    assert(!Read(k).Valid()&&!Read(k).Ready(0));
    k.insert("DB.Solo");
    auto act=[&](int i){
        assert(Read(k).Ready(i));
        k.insert(Posts[i].Id);
        Flags copy=k;
        assert(Read(copy).Valid());
    };
    act(0);act(1);act(2);
    k.insert("JO.Damage");
    assert(!Read(k).Ready(3));act(15);k.erase("JO.Damage");
    act(3);act(4);act(5);
    act(6);
    assert(!Read(k).CanUse(7,true));
    Flags invalid=k;
    invalid.insert("JO.7");
    assert(!Read(invalid).Valid());
    if(mask&1)act(13);
    if(mask&2)act(14);
    else k.insert("JO.Watch");
    assert(Read(k).CanUse(7,false));
    act(7);
    assert(!Read(k).Ready(13) && !Read(k).Ready(14));
    act(8);
    assert(!Read(k).CanUse(9,false) && Read(k).CanUse(9,true));
    act(9);
    assert(!Read(k).Ready(11));
    act(mask&4?12:10);act(11);
    for(int i=0;i<16;i++)assert(!Read(k).Ready(i));
    k.insert(Posts[mask&4?10:12].Id);
    assert(!Read(k).Valid());
 }
}
