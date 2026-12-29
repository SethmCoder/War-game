#pragma once
namespace ArchiveLocks {
constexpr int Count=18;
inline constexpr int Frequency[]={40,20,60};
inline constexpr int Pressure[]={2,4,5};
constexpr int Total(int mask){
    int result=0;
    for(int i=0;i<3;i++) if(mask&(1<<i))result+=Pressure[i];
    return result;
}
constexpr int Tune(int step,int terminal){
    if(step<0 || step>=3 || terminal<0 || terminal>=3)return 0;
    return Frequency[terminal]==20*(step+1)?step+1:0;
}
template<class Flags> int Mask(const Flags& k){
    return (k.Contains("BT.P2")?1:0)|(k.Contains("BT.P4")?2:0)|(k.Contains("BT.P5")?4:0);
}
template<class Flags> int Stage(const Flags& k){
    if(k.Contains("BT.Vault"))return 3;
    if(!k.Contains("BT.Relay"))return 0;
    return k.Contains("BT.Pressure")?2:1;
}
template<class Flags> bool Secure(const Flags& k,int zone){
    if(zone==3 && (k.Contains("Evidence.4.1")||k.Contains("Evidence.4.2")))return true;
    if(zone>=0 && zone<=2 && (k.Contains("Evidence.2.1")||k.Contains("Evidence.2.2")||
        k.Contains("Evidence.3.1")||k.Contains("Evidence.3.2")))return true;
    if(zone==0)return k.Contains("BT.DetailA")&&k.Contains("BT.RelayWatch");
    if(zone==1)return k.Contains("BT.DetailB")&&k.Contains("BT.PumpWatch");
    if(zone==2)return k.Contains("BT.DetailC")&&k.Contains("BT.CipherWatch");
    return k.Contains("BT.Inner1")&&k.Contains("BT.Inner2")&&k.Contains("BT.Inner3")&&k.Contains("BT.Inner4")&&k.Contains("BT.Inner5");
}
}
