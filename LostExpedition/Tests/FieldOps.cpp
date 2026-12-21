#include "../Source/LostExpedition/FieldOps.h"
#include <cassert>
#include <set>
int main()
{
    using namespace FieldOps;
    std::set<std::string_view> keys;
    for (const auto& src:Sources)
    {
        assert(keys.insert(src.Id).second);
        assert(Evidence(Pack::Find(src.Item)));
        assert(Classify(src.Item)!=Other);
    }
    assert(CanLink(true,true,false,0) && CanLink(true,true,false,2));
    assert(!CanLink(true,true,true,0) && !CanLink(false,true,false,1) && CanLink(true,true,false,3) && !CanLink(true,true,false,4));
    assert(Droppable("Field dressing") && !Droppable("Receiver fuse") && !Droppable("Machete"));
    assert(!CanTransfer(false,1,Pack::Capacity,1,true));
    assert(CanTransfer(true,1,Pack::Capacity,1,true));
    assert(!CanTransfer(true,0,0,1,true) && !CanTransfer(true,1,0,1,false));
}
