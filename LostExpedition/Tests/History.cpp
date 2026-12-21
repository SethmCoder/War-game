#include "../Source/LostExpedition/WardHistory.h"
#include "../Source/LostExpedition/Namarra.h"
#include "../Source/LostExpedition/BlackTideRules.h"
#include "../Source/LostExpedition/FieldCatalog.h"
#include <cassert>
#include <set>
struct Flags : std::set<std::string_view> {
 bool Contains(const char* key)const{return count(key)>0;}
};
int main(){
 using namespace History;
 static_assert(Count==25);
 int parts[6]={},formats[3]={},prev=-1;
 std::set<int> seen;
 for(int i:Timeline){
    assert(i>=0 && i<Count && seen.insert(i).second);
    assert(Entries[i].Part>=prev);
    prev=Entries[i].Part;
    ++parts[prev];
    ++formats[int(Format(i))];
    assert((*Detail(i)!=0)==(Format(i)==Kind::Playable));
    assert(!VisibleInArchive(0)&&!VisibleInArchive(1)&&VisibleInArchive(2)&&VisibleInArchive(5));
    assert(CanAdvance(i,1,-140,63));
    assert(CanAdvance(i,2,-140,-63));
    assert(CanAdvance(i,2,-140,63)==(Format(i)!=Kind::Playable));
    assert((*ReturnAction(i)!=0)==(Format(i)==Kind::Playable));
    assert(Resume(Advance(1))==2);
    assert(CanAdvance(i,1,-210,0)==(Format(i)!=Kind::Playable));
 }
 assert(seen.size()==Count);
 const int expected[]={3,7,4,4,3,4};
 for(int i=0;i<6;++i)assert(parts[i]==expected[i]);
 assert(formats[0]==10 && formats[1]==7 && formats[2]==8);
 static_assert(sizeof(BlackTide::Team)/sizeof(BlackTide::Team[0])==7);
 static_assert(Namarra::Count==14&&Namarra::Military==10);
 Flags ids;
 for(int i=0;i<Count;i++){
    const auto& m=Entries[i];
    assert(ids.insert(m.Id).second && *m.Title && *m.First && *m.Last);
    Flags done,items;
    assert(!Eligible(i,m.Part,done,items,false));
    done.insert(m.Trigger);
    for(int p=0;p<=5;p++)assert(Eligible(i,p,done,items,true)==(p==m.Part));
    if(*m.Evidence)assert(*Pack::Find(m.Evidence).Name);
    int state=1;
    for(int beat=0;beat<3;beat++){
        assert(Resume(state)==beat && MayPlay(state,false) && !MayPlay(state,true));
        state=Advance(beat);
    }
    assert(!MayPlay(state,false)&&MayPlay(state,true));
 }
 assert(!MayPlay(0,false)&&!MayPlay(0,true));
}
