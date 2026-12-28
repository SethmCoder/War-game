#include "../Source/LostExpedition/VaultPuzzle.h"
#include <cassert>
#include <set>
#include <string_view>
struct Flags:std::set<std::string_view>{
    bool Contains(const char* name)const{return count(name);}
};
int main(){
    Flags done;
    for(auto id:{"BT.Descent","BT.DetailA","BT.DetailB","BT.DetailC","BT.Research","BT.Dispatch","BT.Relay","BT.Pressure","BT.CipherWatch"}){
        assert(!TideVault::Ready(done));
        done.insert(id);
    }
    const Flags restored=done;
    assert(TideVault::Ready(restored));
    TideVault::Entry input;
    input.Press(-1);
    input.Press(2);
    assert(!input.Submit() && input.Count==1);
    input.Press(-1);
    for(int i=0;i<2;++i){
        for(int n=0;n<5;++n)input.Press(0);
        assert(input.Count==4 && !input.Submit() && input.Count==0);
    }
    assert(input.Attempts==2);
    for(int seal:{8,6,1,3})input.Press(seal);
    assert(input.Submit());
    done.insert("BT.Vault");
    assert(!TideVault::Ready(done));
    done.erase("BT.Vault");
    done.insert("BT.Extracted");
    assert(!TideVault::Ready(done));
}
