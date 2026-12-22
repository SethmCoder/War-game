#include "../Source/LostExpedition/BlackTideRules.h"
#include "../Source/LostExpedition/FieldSense.h"
#include <set>
#include <cassert>
struct Flags:std::set<std::string_view>{
 bool Contains(const char* k)const{return count(k);}
};
int main(){
 using namespace BlackTide;
 for(int mask=0;mask<8;mask++){
    Flags found,done;
    auto use=[&](const char* id,bool take=false){
        assert(Allowed(id,found,done));
        if(take)found.insert(id);
        else done.insert(std::string_view(id)=="BT.Reader"?"BT.Access":id);
        Flags f=found,d=done;
        assert(!Allowed(id,f,d));
    };
    assert(!Allowed("BT.Files",found,done)&&!Allowed("BT.Reader",found,done));
    if(mask&1)use("BT.Observed");
    use("BT.Kit");
    if(mask&2)use("BT.Bypass");
    if(mask&4)use("BT.Med",true);
    use("BT.Pass",true);
    assert(!Allowed("BT.Research",found,done));
    use("BT.Reader");
    assert(!Allowed("BT.Files",found,done));
    use("BT.Research");
    assert(!Allowed("BT.Files",found,done));
    done.insert("BT.Vault");
    use("BT.Files",true);
    assert(InjuryDue(Next(found,done),3550));
    done.insert("BT.Concussion");
    assert(!InjuryDue(Next(found,done),3500));
    assert(Next(found,done)==Task::Return);
    done.insert("BT.Extracted");
    assert(Next(found,done)==Task::Done&&!Allowed("BT.Bypass",found,done));
 }
 Field::Perception guard;
 assert(!guard.Update(.1f,100,1,1800,false,false,true));
 for(int i=0;i<120;i++)guard.Update(1.f/60,800,1,1800,false,true,false);
 assert(guard.Tracking);
 assert(!guard.Update(.02f,800,1,1800,false,false,false));
}
