#include "../Source/LostExpedition/SectorRules.h"
#include <cassert>
int main(){
    using namespace ExpeditionSector;
    for(int part=1;part<=5;++part)for(int n=1;n<=12;++n){
        const int id=100*part+n;
        bool seen[10]={};
        int total=0,locks=0;
        for(int s=0;s<Challenges;++s){
            const auto plan=Plan(id,s);
            assert(plan.Limit>=2 && plan.Limit<=4);
            for(int k=0;k<10;k++)if(plan.Name==Patterns[k].Name){assert(!seen[k]);seen[k]=true;}
            for(int k=0;k<PatrolSize;++k){assert(!Clear(k,s,0));++total;}
            assert(Clear(PatrolSize,s,0));
            if(Cipher(s)){
                ++locks;
                assert(!Clear(PatrolSize,s,1));
                assert(Answer(id,s)==Wrap(Bearing(id,s)+Shift(id,s)));
            }
        }
        assert(total==100 && locks==3);
    }
}
