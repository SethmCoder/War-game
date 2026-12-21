#include "../Source/LostExpedition/InteractionRules.h"
#include "../Source/LostExpedition/IslandRules.h"
#include <cassert>
using namespace Interaction;
int main()
{
    assert(Lookup("PK.Imani").Action==std::string_view("Talk"));
    assert(Lookup("FA.Radio").Action==std::string_view("Access"));
    assert(Lookup("BT.Files").Action==std::string_view("Examine"));
    assert(Lookup("BT.Med").Action==std::string_view("Collect"));
    assert(CanLootLocker(false,0) && !CanLootLocker(true,0) && !CanLootLocker(false,1));
    assert(Reachable(250,false) && !Reachable(251,false) && !Reachable(100,true));
    assert(!Eligible(false,1,Island::CanUse(Island::Goal::Radio,false,true,false)));
    assert(Eligible(false,1,true) && !Eligible(true,1,true) && !Eligible(false,0,true));
}
