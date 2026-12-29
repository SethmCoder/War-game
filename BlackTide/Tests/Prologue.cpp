#include "../Source/LostExpedition/BlackTideRules.h"
#include "../Source/LostExpedition/SaveRules.h"
#include "../Source/LostExpedition/RaidCombat.h"
#include <cassert>
#include <set>
#include <string>
#include <iterator>
using namespace BlackTide;
struct Flags : std::set<std::string>
{
    bool Contains(const char* Key) const { return count(Key)>0; }
};
int main()
{
    static_assert(std::size(Team)==7);
    static_assert(std::size(Briefs)==int(Task::Done)+1);
    std::set<std::string> names,roles;
    for (const auto& member:Team)
    {
        assert(names.insert(member.Name).second);
        assert(roles.insert(member.Role).second);
    }
    for (bool bypass:{true,false})
    {
        Flags found,done;
        auto resume=[&](Task expected)
        {
            const Flags savedFound=found,savedDone=done;
            assert(Next(savedFound,savedDone)==expected);
        };
        resume(Task::Kit);
        done.insert("BT.Kit");
        resume(Task::Observe);
        done.insert("BT.Observed");
        if (bypass) done.insert("BT.Bypass");
        assert(SensorActive(done.Contains("BT.Bypass"))!=bypass);
        resume(bypass?Task::Breach:Task::Pass);
        found.insert("BT.Pass");
        resume(Task::Breach);
        done.insert("BT.Access");
        resume(Task::Research);
        done.insert("BT.Research");
        resume(Task::Files);
        found.insert("BT.Files");
        done.insert("BT.Archive");
        resume(Task::Withdrawal);
        assert(!InjuryDue(Next(found,done),4420));
        assert(InjuryDue(Next(found,done),3690));
        done.insert("BT.Concussion");
        assert(!InjuryDue(Next(found,done),3690));
        resume(Task::Return);
        assert(CanExtract(Current(true,true,false),0,0,90));
        done.insert("BT.Extracted");
        resume(Task::Done);
        done.clear();
        resume(Task::Withdrawal);
        found.erase("BT.Files");
        done.insert("BT.Access");
        resume(Task::Research);
    }
    for (int spare=0;spare<=36;++spare)
        assert(ExpeditionDisk::Valid(5,BlastHealth(12),0,12,Resupply(spare)));
    assert(BlastHealth(100)==78 && Resupply(24)==36);
    assert(RaidCombat::Duration(RaidCombat::Scene::Blast)>0);
}
