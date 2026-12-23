#include "../Source/LostExpedition/ComplexRules.h"
#include "../Source/LostExpedition/FieldOps.h"
#include <cassert>
#include <set>
#include <queue>
using namespace Underworks;
struct Flags : std::set<std::string_view>
{
    void Remove(const char* Key) { erase(Key); }
    void AddUnique(const char* Key) { insert(Key); }
    bool Contains(const char* Key) const { return count(Key)!=0; }
};

// Flood fill from the intake with 44 cm clearance, including closed gates.
void Reach(const Flags& State)
{
    const auto P=Read(State);
    constexpr int W=240,H=105;
    bool blocked[H][W]={};
    Layout([&](int x,int y,int,int w,int h,int,Gate g){
        if (g!=Open && !P.Closed(g)) return;
        for (int j=0;j<H;++j) if (std::abs(j*40-2080-y)<h/2+44)
            for (int i=0;i<W;++i) if (std::abs(i*40-780-x)<w/2+44) blocked[j][i]=true;
    });
    for (auto s:Sites)
        for (int j=0;j<H;++j) if (std::abs(j*40-2080-s.Y)<90)
            for (int i=0;i<W;++i) if (std::abs(i*40-780-s.X)<121) blocked[j][i]=true;
    std::queue<int> q;
    q.push(60*W+10);
    bool seen[Count]={};
    while (!q.empty())
    {
        int k=q.front(); q.pop();
        int x=k%W,y=k/W;
        if (blocked[y][x]) continue;
        blocked[y][x]=true;
        for (int i=0;i<Count;++i)
        {
            int dx=x*40-780-Sites[i].X,dy=y*40-2080-Sites[i].Y;
            if (dx*dx+dy*dy<=175*175) seen[i]=true;
        }
        assert(x && y && x<W-1 && y<H-1);
        for (int d:{1,-1,W,-W}) q.push(k+d);
    }
    for (int i=0;i<Count;++i)
    {
        if (P.Ready(i)) assert(seen[i]);
        if ((!P.Has(Intake)&&Sites[i].X>800)||(!P.Access()&&Sites[i].X>2400)||
            (!P.Has(Seal)&&Sites[i].X>5600)) assert(!seen[i]);
    }
}

int main()
{
    Flags files,titles;
    for (int i=0;i<Count;++i)
    {
        const auto& s=Sites[i];
        assert(Find(s.Key)==i && Room(s.X,s.Y)>=0 && Room(s.X,s.Y)<18);
        if (!*s.File) continue;
        assert(files.insert(s.File).second && Pack::Find(s.File).Action==Pack::Read);
        assert(FieldOps::Classify(s.File)!=FieldOps::Other);
    }
    assert(files.size()==19);
    for (auto m:Missions) assert(titles.insert(m.Title).second && *Sites[m.Optional].File);
    assert(titles.size()==10);
    for (auto pass:{Card,Bypass}) for (auto decision:{Rescue,Drain}) for (bool reverse:{false,true})
    {
        Flags state;
        for (auto step:{Intake,Base,Survey,pass,reverse?Tape:Charter,reverse?Charter:Tape,Seal,Echo,
                        Cutout,reverse?LogEast:LogWest,reverse?LogWest:LogEast,Compare,decision,Dispatch,Exit})
        {
            if(step==Compare)
            {
                assert(Read(state).Ready(WestDial) && Read(state).Ready(EastDial));
                for(int w=0;w<6;++w)
                {
                    for(int e=0;e<6;++e)
                    {
                        const Flags loaded=state;
                        assert(Read(loaded).Ready(Compare)==(w==4 && e==3));
                        Advance(state,1);
                    }
                    Advance(state,0);
                }
                for(int n=0;n<4;++n) Advance(state,0);
                for(int n=0;n<3;++n) Advance(state,1);
            }
            auto before=Read(state);
            assert(before.Valid() && before.Ready(step));
            if (!reverse) Reach(state);
            assert(before.Crisis()==(step==decision));
            if (reverse) for (int i=Photograph;i<WestDial;++i)
                if (before.Ready(i)) state.insert(Sites[i].Key);
            state.insert(Sites[step].Key);
            Flags restored=state;
            auto after=Read(restored);
            assert(after.Valid() && !after.Ready(step));
        }
        assert(Read(state).Chapter()==10);
        for (int i=0;i<Count;++i) assert(!Read(state).Ready(i));
        state.insert(Sites[decision==Drain?Rescue:Drain].Key);
        assert(!Read(state).Valid());
    }
    Flags broken;
    broken.insert("HC.Compare");
    assert(!Read(broken).Valid());
}
