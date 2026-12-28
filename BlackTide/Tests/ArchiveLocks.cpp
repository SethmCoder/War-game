#include "../Source/LostExpedition/ArchiveLocks.h"
#include <cassert>
#include <set>
#include <string_view>
struct Flags:std::set<std::string_view>{bool Contains(const char* k)const{return count(k);}};
int main(){
 using namespace ArchiveLocks;
 for(int a=0;a<3;a++)for(int b=0;b<3;b++)for(int c=0;c<3;c++)
    assert((Tune(Tune(Tune(0,a),b),c)==3)==(a==1&&b==0&&c==2));
 for(int m=0;m<8;m++)assert((Total(m)==7)==(m==5));
 Flags k;
 assert(Stage(k)==0);
 k.insert("BT.Relay"); assert(Stage(k)==1);
 k.insert("BT.Pressure");assert(Stage(k)==2);
 k.clear();k.insert("BT.Vault");assert(Stage(k)==3);
 for(const char* id:{"BT.Inner1","BT.Inner2","BT.Inner3","BT.Inner4","BT.Inner5"}){
    assert(!Secure(k,3));k.insert(id);
 }
 assert(Secure(k,3));
}
