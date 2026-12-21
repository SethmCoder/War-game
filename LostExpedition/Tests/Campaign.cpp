#include "../Source/LostExpedition/CampaignTrail.h"
#include "../Source/LostExpedition/EvidenceLinks.h"
#include <cassert>
#include <set>
#include <map>
#include <vector>
using namespace Aegis;
using Key=std::string_view;

// Explore every reachable combination of completed steps, including both orders
// for each independent pair. Compare world effects on convergence.
static void Explore(const Trail& current)
{
    static std::map<decltype(current.Recorded),City> visited;
    const auto result=visited.emplace(current.Recorded,current.World);
    if (!result.second)
    {
        const auto& prior=result.first->second;
        assert(prior.State==current.World.State && prior.Alarm==current.World.Alarm &&
            prior.Flooded==current.World.Flooded);
        return;
    }
    int options=0;
    for (const auto& step:Steps)
    {
        Trail next=current;
        if (!next.Record(step.Id)) continue;
        assert(step.Mission==current.Mission);
        assert(next.World.State[Residential]!=Condition::Disabled);
        ++options;
        Explore(next);
    }
    assert((options==0)==(current.Mission==MissionCount+1));
}

int main()
{
    for (const auto& link: Investigation::Links)
    {
        std::set<Key> evidence;
        auto knows=[&](Key id){return evidence.count(id);};
        assert(!Investigation::Visible(link,link.Document,knows));
        evidence.insert(link.Source);
        assert(!Investigation::Visible(link,link.Document,knows));
        evidence.insert(link.Related);
        assert(Investigation::Visible(link,link.Document,knows));
        assert(!Investigation::Visible(link,"Unrelated",knows));
    }
    std::set<Key> found={"BT.Files","WR.Marker","FA.Relay","PK.Ledger","PK.Report"};
    bool escaped=false;
    auto ready=[&]{return DepartureReady([&](Key id){return found.count(id);},
                                     [&](Key id){return id=="BW.Departed" && escaped;});};
    Trail game;
    assert(!game.Begin(ready()) && !game.Record("Dock"));
    found.insert("GF.Research");
    found.insert("BW.Orders");
    assert(!ready());
    escaped=true;
    assert(game.Begin(ready()) && !game.Begin(true));
    Explore(game);
    assert(!game.Record("Board") && !game.Record("Issue"));
    std::vector<Key> history={"Blackwater"};
    auto restore=[&](Trail& t,bool valid=true) {
        return Restore(t,valid,int(history.size()),[&](int n){return history[n];});
    };
    assert(!restore(game,false) && game.Mission==1);
    for (const auto* invalid:{"Dock","Board","NoSuchRecord"})
    {
        history.insert(history.end(),{"Dock",invalid});
        assert(!restore(game) && !game.Has("Dock") && !game.World.Discovered(Cargo));
        history.resize(1);
    }
    history.emplace_back("Depart");
    assert(!restore(game) && game.Mission==1);
    history.pop_back();
    for (int mission=1;mission<=MissionCount;++mission)
    {
        assert(game.Mission==mission);
        while (game.Mission==mission)
        {
            assert(*game.Objective());
            int i=StepCount-1;
            while (i>=0 && !game.Available(Steps[i])) --i;
            assert(i>=0);
            const Key id=Steps[i].Id;
            assert(game.Record(id) && !game.Record(id));
            history.push_back(id);
            Trail loaded;
            assert(restore(loaded));
            assert(loaded.Mission==game.Mission && loaded.Recorded==game.Recorded);
            assert(loaded.World.State==game.World.State && loaded.World.Alarm==game.World.Alarm);
            assert(loaded.World.Flooded==game.World.Flooded);
            if (id=="Homes") assert(!game.Record("Clear"));
            if (id=="Issue") assert(game.Mission==5);
            if (id=="Saran") assert(game.World.Alarm);
            if (id=="Isolate") assert(game.World.Flooded);
        }
        if (mission==1) assert(game.World.Discovered(Cargo) && !game.World.Discovered(Hub));
        if (mission==4) assert(!game.World.Resupply());
        if (mission==7) assert(!game.World.Coordinated());
        if (mission==11) assert(!game.World.SafeToLeave());
    }
    assert(game.Mission==13 && history.size()==StepCount+1 && !*game.Objective());
    for (int i=0;i<DistrictCount;++i)
        assert(game.World.State[i]==(i==Residential ? Condition::Evacuated : Condition::Collapsed));
    history.push_back("Depart");
    assert(!restore(game) && game.Mission==13);
    history.clear();
    assert(restore(game,false) && game.Mission==0 && !game.World.Discovered(Cargo));
}
