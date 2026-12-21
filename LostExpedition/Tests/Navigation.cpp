#include "../Source/LostExpedition/PanelRules.h"
#include <cassert>
#include <string_view>
int main()
{
    using namespace Panels;
    using Name=std::string_view;
    assert(ReturnTo<Name>("Title","","")==Destination::Stay);
    assert(ReturnTo<Name>("Settings","Title","")==Destination::Title);
    assert(ReturnTo<Name>("Settings","Paused","")==Destination::Pause);
    assert(ReturnTo<Name>("Document","","Paused")==Destination::Inventory);
    assert(ReturnTo<Name>("Map","","Paused")==Destination::Pause);
    assert(ReturnTo<Name>("Inventory","","Paused")==Destination::Pause);
    assert(ReturnTo<Name>("Inventory","","")==Destination::Game);
    assert(ReturnTo<Name>("Map","","")==Destination::Game);
    assert(ReturnTo<Name>("Confirm","","")==Destination::Pause);
    assert(ReturnTo<Name>("Paused","","")==Destination::Game);
}
