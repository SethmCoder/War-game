#include "../Source/LostExpedition/FieldInquiry.h"
#include "../Source/LostExpedition/CampaignTrail.h"
#include <cassert>
#include <set>
int main()
{
    // Each lead can be taken first. A lone record never suffices to close the district.
    for(bool reverse:{false,true}){
        Aegis::Trail trail;
        assert(trail.Begin(true));
        for(int chapter=1;chapter<=7;++chapter){
            assert(trail.Mission==chapter);
            if(chapter==3 || chapter==7){
                const char* first=chapter==3?"Census":"Reroute";
                const char* second=chapter==3?"Imani":"Saran";
                const char* finish=chapter==3?"Shelter":"Silence";
                assert(trail.Record(reverse?second:first));
                assert(!trail.Record(finish));
                auto resumed=trail;
                assert(resumed.Record(reverse?first:second));
                assert(resumed.Record(finish));
                trail=resumed;
            }else for(const auto& step:Aegis::Steps)if(step.Mission==chapter)assert(trail.Record(step.Id));
        }
        assert(trail.Mission==8);
    }
    using namespace FieldInquiry;
    std::set<int> ids;
    std::set<std::string_view> texts;
    for(const auto& f:Files){
        assert(ids.insert(f.Id).second);
        for(auto s:{f.Local,f.Remote,f.Name})assert(*s && texts.insert(s).second);
        for(bool remote:{false,true}){
            int count=0;
            std::set<std::string_view> actions;
            for(int d=1;d<=3;d++){
                const std::string_view label=Option(f,remote,d);
                assert(actions.insert(label).second);
                assert(Fits(f.Id,remote,d)==(label==(remote?f.Second:f.First)));
                if(Fits(f.Id,remote,d))++count;
            }
            assert(count==1 && !Fits(f.Id,remote,0) && !Fits(f.Id,remote,4));
        }
    }
    if(Lookup(1)){for(int i=1;i<=4;i++)assert(Lookup(i));}
    else for(int p=1;p<=5;p++)for(int i=1;i<=(p==3?10:12);i++)assert(Lookup(100*p+i));
}
