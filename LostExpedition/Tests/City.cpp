#include "../Source/LostExpedition/CityFittings.h"
#include "../Source/LostExpedition/CityLayout.h"
#include "../Source/LostExpedition/FieldOps.h"
#include "../Source/LostExpedition/CityBehavior.h"
#include <cassert>
#include <cmath>
#include <queue>
#include <vector>
#include <cstdio>
using namespace Aegis;

struct Cell { int floor=-999; bool blocked=false,seen=false; };
static Cell grid[570][380];
static void Walk()
{
    using SeaRoute::Vec;
    auto emit=[](Vec p,Vec size,SeaRoute::Finish,bool solid=true){
        if(!solid) return;
        double top=p.Z+size.Z/2;
        bool crossing=size.X==240 && (size.Y==60 || size.Y==800) && p.Z< -500;
        bool floor=crossing || top==0 || (size.X>=95 && (size.Z==95 || size.Z==85 || size.Z==160));
        for(int x=int((p.X-size.X/2-80)/40)*40;x<=p.X+size.X/2+44;x+=40)
        for(int y=int((p.Y-size.Y/2-80)/40)*40;y<=p.Y+size.Y/2+44;y+=40){
            double dx=std::abs(x-p.X)-size.X/2,dy=std::abs(y-p.Y)-size.Y/2;
            Cell& c=grid[x/40+30][y/40+190];
            if(floor && dx<=0 && dy<=0) c.floor=std::max(c.floor,int(std::round(top)));
            if(!floor && dx<44 && dy<44 && p.Z-size.Z/2<c.floor+190 && top>c.floor+30) c.blocked=true;
        }
    };
    SeaRoute::Layout(SeaRoute::AegisDock,emit);
    BuildPlatforms(emit);
    for(const auto& item:Fittings)
    {
        auto zone=Zones[item.Area];
        emit({double(zone.X+item.X),double(zone.Y+item.Y),zone.Z+item.Z+item.Height*.5},
            {double(item.Width),double(item.Depth),double(item.Height)},SeaRoute::Steel);
    }
    for(auto& s:SeaRoute::Sites) if(s.Zone==SeaRoute::AegisDock && s.X!=1860)
        emit({double(s.X),double(s.Y),86},SeaRoute::StationSize,SeaRoute::Orange);
    for(auto& s:Sites){
        auto z=Zones[s.D];
        if(s.Type==AidCase) emit({double(z.X+s.X),double(z.Y+s.Y),z.Z+85.5},{54,36,11},SeaRoute::White);
        else emit({double(z.X+s.X),double(z.Y+s.Y),z.Z+90.},{74,84,180},SeaRoute::Orange);
    }
    std::queue<std::pair<int,int>> q;
    q.emplace(36,190);
    while(!q.empty()){
        auto [i,j]=q.front();q.pop();
        auto& c=grid[i][j];
        if(c.seen || c.blocked || c.floor==-999) continue;
        c.seen=true;
        for(int a:{-1,1}){
            if(std::abs(grid[i+a][j].floor-c.floor)<36) q.emplace(i+a,j);
            if(std::abs(grid[i][j+a].floor-c.floor)<36) q.emplace(i,j+a);
        }
    }
    for(const auto& s:Sites){
        const auto z=Zones[s.D];
        bool reached=false;
        for(int i=0;i<570;++i) for(int j=0;j<380;++j)
            if(grid[i][j].seen && std::hypot((i-30)*40-z.X-s.X,(j-190)*40-z.Y-s.Y)<175) reached=true;
        if(!reached) std::fprintf(stderr,"No approach to %s\n",s.Name);
        assert(reached);
    }
    Trail wet;
    wet.World.Flooded=true;
    const auto lower=Zones[Lower];
    for(int direction:{-1,1})
    {
        int previous=lower.Z;
        for(int y=-800;y<=800;y+=40)
        {
            const auto& cell=grid[30+(lower.X+200)/40][190+(lower.Y+direction*y)/40];
            assert(cell.seen && std::abs(cell.floor-previous)<=16);
            for (int halfHeight:{60,90})
                assert(!Surge(wet,false,200,direction*y,cell.floor-lower.Z+halfHeight));
            previous=cell.floor;
        }
    }
    const auto& apron=grid[30+ApronReturn.X/40][190+ApronReturn.Y/40];
    assert(apron.seen && apron.floor==ApronReturn.Z-95);
    for(auto b:Bridges) for(int lane:{0,1120}){
        auto a=Zones[b.A],z=Zones[b.B];
        assert(grid[30+((a.X+z.X)/2+(a.X==z.X?lane:0))/40][190+((a.Y+z.Y)/2+(a.Y==z.Y?lane:0))/40].seen);
    }
}
int main(){
    Walk();
    for (int person=3;person<=10;++person) for (bool guide:{false,true}){
        double x=Gallery(person), y=390;
        bool arrived=false;
        for(int i=0;i<240;++i){
            auto target=Escort(person,x,y,i<20?2000:300,guide);
            if(i<20 && !guide) assert(target.X==x && target.Y==y);
            if(target.AtShelter){arrived=true;break;}
            const double distance=std::hypot(target.X-x,target.Y-y);
            if(distance>18){
                const double step=std::min(1.,(guide?32.:21.3)/distance);
                x+=(target.X-x)*step;
                y+=(target.Y-y)*step;
            }
        }
        assert(arrived && y< -1320);
    }
    for(auto& s:Sites) if(s.Type==Optional || s.Type==RecordFile){
        assert(Pack::Find(s.Name).Group==Pack::Documents);
        assert(FieldOps::Classify(s.Name)!=FieldOps::Other);
    }
    for(bool reverse:{false,true}){
        Trail t;
        assert(t.Begin(true));
        std::vector<std::string_view> log{"Chapter.DeadCalm"};
        auto record=[&](std::string_view id){
            assert(t.Record(id));
            if(id=="StopProduction") assert(!OnWatch(t,Industry,true) && OnWatch(t,Aviation,true) && !OnWatch(t,Aviation,false));
            if(id=="Saran") assert(OnWatch(t,Residential,false));
            if(id=="Silence") assert(!OnWatch(t,Residential,false));
            if(id=="Isolate"){
                assert(Surge(t,false,0,0,90) && !Surge(t,true,0,0,90));
                assert(!Surge(t,false,0,560,90));
            }
            if(id=="StandDown") assert(!OnWatch(t,Defense,true));
            log.push_back(id);
            Trail loaded;
            assert(Restore(loaded,false,int(log.size()),[&](int i){return log[i];}));
            assert(loaded.Mission==t.Mission && loaded.Recorded==t.Recorded && loaded.World.State==t.World.State);
            assert(!loaded.Record(id));
            t=loaded;
        };
        for(auto& s:Steps) if(s.Mission==1) record(s.Id);
        while(t.Mission<=MissionCount){
            auto count=log.size();
            for(int j=0;j<SiteCount;++j){
                auto& s=Sites[reverse?SiteCount-1-j:j];
                if(s.Type==Optional || !Ready(t,s) || t.Has(s.Event)) continue;
                if(s.Type==Range) record("Aim");
                record(s.Event);
                if(s.Type==Range) record("Reload");
                break;
            }
            assert(count<log.size());
        }
        assert(t.Has("Depart") && log.size()==StepCount+1);
    }
}
