#include "../Source/LostExpedition/FieldCatalog.h"
#include <cassert>
#include <set>
using namespace Pack;
int main()
{
    std::set<std::string_view> keys;
    bool groups[Count]={};
    for (const auto& item: Items)
    {
        assert(keys.insert(item.Name).second && *item.Summary);
        groups[item.Group]=true;
        if (item.Group==Documents) assert(*Relevance(item.Name));
        if (item.Group==Documents) assert(item.Action==Read && *item.Title && *item.Body);
    }
    for (bool group:groups) assert(group);
    assert(Find("Headlamp").Action==Wear && Find("Headlamp").Group==Equipment);
    assert(Critical("Receiver fuse") && !Critical("Arlen's tag"));
    assert(Find("Field dressing").Action==Treat && Find("Machete").Action==Equip);
    assert(Find("Namarra dossier").Action==Read && Find("Old save item").Group==Mission);
    assert(Count==7 && AmmoUnits(0)==0 && AmmoUnits(13)==2 && AmmoUnits(36)==3);
    assert(Fits(20,Units("Carbine"),1) && !Fits(21,Units("Carbine"),1));
    assert(!Fits(27,1,2) && !Fits(0,1,-1));
    assert(!CanMove("Clinic shipment",false,false) && !CanMove("Machete",false,true));
    assert(CanMove("Machete",false,false) && !CanMove("Headlamp",true,false));
    assert(Cycle(0,-1,Count)==Count-1 && Cycle(0,1,0)==0 && Cycle(2,1,3)==0);
}
