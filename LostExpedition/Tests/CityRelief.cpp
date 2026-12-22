#include "../Source/LostExpedition/CityRelief.h"
#include "../Source/LostExpedition/FieldOps.h"
#include <cassert>
#include <set>
#include <string>
#include <vector>

struct Flags:std::set<std::string_view>
{
    bool Contains(std::string_view key) const {return count(key)!=0;}
};
int main()
{
    using namespace Aegis;
    std::set<int> elevations;
    for (auto zone:Zones) elevations.insert(zone.Z);
    assert(elevations.size()>=5 && Zones[Lower].Z<-470);
    for (auto b:Bridges) assert(std::abs(Zones[b.A].Z-Zones[b.B].Z)/20.<=35);
    const Site *intake=nullptr,*outlet=nullptr;
    for(const auto& s:Sites) if(s.Type==Pump)
    {
        if(std::string_view(s.Event)=="City.PumpA") intake=&s;
        else outlet=&s;
    }
    assert(intake && outlet);
    Trail flood;
    flood.Mission=10;
    Flags journal;
    assert(!PumpAvailable(flood,*intake,journal));
    flood.World.Flooded=true;
    assert(PumpAvailable(flood,*intake,journal) && !PumpAvailable(flood,*outlet,journal));
    journal.insert("City.PumpA");
    Flags reload=journal;
    assert(!PumpAvailable(flood,*intake,reload) && PumpAvailable(flood,*outlet,reload));
    assert(!ReadRelief(reload).Dry);
    reload.insert("City.PumpB");
    assert(ReadRelief(reload).Dry && !PumpAvailable(flood,*outlet,reload));
    journal.insert("Quiet.Isolate");
    assert(!PumpAvailable(flood,*outlet,journal));
    Flags unique;
    Trail t;
    for (auto s:Sites)
    {
        if (s.Type!=Witness) continue;
        const auto* voice=WitnessFor(s.Event);
        assert(voice && unique.insert(voice->Flag).second);
        assert(Pack::Find(s.Name).Group==Pack::Documents && FieldOps::Classify(s.Name)!=FieldOps::Other);
        t.Mission=voice->From-1;
        assert(!SiteOpen(t,s));
        t.Mission=voice->From;
        assert(SiteOpen(t,s));
        t.Mission=voice->Until+1;
        assert(!SiteOpen(t,s));
    }
    assert(unique.size()==std::size(Voices));
    const char* choices[]={"City.Trust","Quiet.StopProduction","Quiet.Isolate","Quiet.Reroute",
        "City.Alert","City.Power","City.Clerk","City.Nurse","City.Union"};
    for (int mask=0;mask<512;++mask)
    {
        Flags flags;
        for (int i=0;i<9;++i) if (mask&(1<<i)) flags.insert(choices[i]);
        const auto r=ReadRelief(flags);
        assert(r.Risk()>=0 && r.Risk()<=3);
        if (flags.Contains("City.Nurse")) assert(r.HasGuide(true) && !r.Exposed(true));
        if (flags.Contains("City.Clerk")) assert(!r.NeedSecurity());
        if (flags.Contains("City.Union")) assert(r.BackupLights());
        if (mask==16) assert(r.Risk()==3 && r.Exposed(false));
    }
    // Replay the full continuation from Blackwater, including both escort orders.
    for (bool reverse:{false,true})
    {
        Trail live;
        assert(live.Begin(true));
        std::vector<std::string> events={"Blackwater"};
        while (live.Mission<=12)
        {
            const int before=live.Mission;
            bool advanced=false;
            for (int i=0;i<StepCount;++i)
            {
                const auto step=Steps[reverse ? StepCount-i-1 : i];
                if (!live.Available(step)) continue;
                if (std::string_view(step.Id)=="Hit") assert(live.Has("Issue") && live.Has("Aim"));
                if (std::string_view(step.Id)=="Depart") assert(live.Has("Clear") && live.Has("RollCall"));
                assert(live.Record(step.Id));
                events.push_back(step.Id);
                Trail copy;
                assert(Restore(copy,true,int(events.size()),[&](int k){return events[k];}));
                assert(copy.Recorded==live.Recorded && copy.World.State==live.World.State);
                assert(copy.Mission>=before && copy.Mission<=before+1);
                advanced=true;
                break;
            }
            assert(advanced);
        }
        assert(live.Has("Depart"));
    }
}
