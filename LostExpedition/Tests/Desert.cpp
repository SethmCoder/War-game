#include "../Source/LostExpedition/FieldOps.h"
#include <cassert>
#include "../Source/LostExpedition/DesertEntry.h"
#include <set>
using namespace DryLake;
struct Flags:std::set<std::string_view>
{
    void AddUnique(const char* id) { insert(id); }
    bool Contains(const char* id) const {return count(id)>0;}
};

void sortie(int leg,double dt)
{
    Plane p(leg);
    p.StartStop();
    assert(!p.Engine);
    p.Battery=true;
    p.StartStop();
    assert(p.Engine);
    for(int frame=0;frame*dt<220;frame++)
    {
        double target=p.Along()<p.Threshold()-290?44:26;
        double power=std::abs(p.Throttle*55-target)<.4?0:p.Throttle*55<target?1:-1;
        auto state=p.Step(dt,{power,0,p.Z<32 && !p.Passed?1.:0.,p.Landed});
        assert(state!=Result::Damaged);
        if(p.Landed && p.Speed<.5 && p.Engine) p.StartStop();
        if(state==Result::Parked)
        {
            assert(p.Taxied && p.Passed && p.Landed && !p.Air && !p.Engine);
            return;
        }
    }
    assert(false);
}
int main()
{
    Flags start;
    assert(PrepareStrip(start) && start.Contains("HC.Exit") && !start.Contains("DB.Depart"));
    assert(!PrepareStrip(start));
    Flags k;
    for(int i=0;i<Count;i++)
    {
        assert(!Read(k).Ready(i));
        const auto& s=Stops[i];
        assert(Find(s.Key)==i);
        if(i!=Board) assert(Pack::Find(s.Record).Action==Pack::Read && FieldOps::Classify(s.Record)!=FieldOps::Other);
    }
    k.insert("HC.Exit");
    assert(!Read(k).Ready(Board));
    k.insert("DB.Arrived");
    auto visit=[&](int id)
    {
        assert(Read(k).Ready(id));
        k.insert(Stops[id].Key);
        auto restored=k;
        assert(Read(restored).Valid() && !Read(restored).Ready(id));
    };
    for(int i=Ridge;i<=Rig;++i)
    {
        assert(!Read(k).Ready(Board));
        visit(i);
    }
    assert(Read(k).Ready(Board));
    k.insert("DB.Damage");
    assert(!Read(k).Ready(Board) && Read(k).Ready(Rig));
    k.erase("DB.Damage");
    k.insert("DB.Solo");
    assert(!Read(k).Ready(Board));
    visit(Orders);
    assert(Read(k).Ready(Board));
    k.insert("DB.East");
    assert(!Read(k).Ready(Board));
    visit(Survivor);
    assert(Read(k).Ready(Board));
    k.insert("DB.Home");
    visit(Compare);visit(Depart);
    assert(Read(k).Stage()==12 && !Read(k).Ready(Board));
    k.erase("DB.Solo");
    assert(!Read(k).Valid());
    for(int leg:{0,1,2}) for(double dt:{1./24,1./30,1./60,.016,.01,.008,1./144}) sortie(leg,dt);
    Plane f;
    f.Battery=true; f.StartStop();
    while(!f.Taxied)
    {
        assert(f.Speed<=12.2 && !f.Air);
        assert(f.Step(.01,{1,0,0,false})==Result::Flying);
        assert(f.Along()<46);
    }
    assert(f.Along()>45 && !f.Air);
    assert(f.Step(.01,{0,0,0,false})!=Result::Parked);
    Plane abort;
    abort.Battery=true;
    abort.StartStop();
    abort.StartStop();
    assert(!abort.Secured() && abort.Step(.016,{0,0,0,false})!=Result::Parked);
    Plane turn;
    turn.Engine=true;
    turn.Speed=35;
    turn.Z=45;
    turn.Air=true;
    for(int i=0;i<70;i++) turn.Step(.01,{1,1,0,false});
    assert(turn.Bank>0 && turn.Heading>0 && turn.Y>0);
    f.X=900; f.Passed=true; f.Air=true; f.Z=.001; f.Speed=15;
    assert(f.Step(.01,{0,0,0,false})==Result::Damaged);
    f=Plane(); f.Engine=true; f.X=900; f.Speed=26; f.Air=true; f.Z=.001;
    assert(f.Step(.01,{0,0,0,false})==Result::Damaged);
}
