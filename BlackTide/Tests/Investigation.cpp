#include "../Source/LostExpedition/FieldInquiry.h"
#include <cassert>
#include "../Source/LostExpedition/BlackTideRules.h"
#include <set>
int main()
{
    struct Keys : std::set<std::string_view>{bool Contains(const char* k)const{return count(k)!=0;}};
    Keys found,done;
    for(bool reverse:{true,false}){
        done.clear();
        done.insert(reverse?"BT.Bypass":"BT.Observed");
        assert(!BlackTide::Allowed("BT.Reader",found,done));
        done.insert(reverse?"BT.Observed":"BT.Bypass");
        assert(BlackTide::Allowed("BT.Reader",found,done));
        assert(BlackTide::Next(found,done)==BlackTide::Task::Breach);
        assert(!BlackTide::Allowed("BT.Files",found,done));
        done.insert("BT.Access");
        assert(!BlackTide::Allowed("BT.Reader",found,done));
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
