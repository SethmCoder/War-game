#include "../Source/LostExpedition/ComplexEntry.h"
#include <cassert>
#include <vector>

int main()
{
    std::vector<std::string_view> events{"Chapter.DeadCalm"};
    assert(Underworks::Departure([&](const char* e){events.push_back(e);return true;}));
    Aegis::Trail restored;
    assert(Aegis::Restore(restored,false,int(events.size()),[&](int n){return events[n];}));
    assert(restored.Has("Depart") && restored.Mission==Aegis::MissionCount+1);
    assert(!Underworks::Departure([](const char*){return false;}));
}
