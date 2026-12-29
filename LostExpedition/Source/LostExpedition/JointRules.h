#pragma once
#include <string_view>
namespace Narrows {
struct Post { const char *Id,*Title,*Task,*Model; int X,Y; };
inline constexpr Post Posts[]={
{"JO.0","Common Ground","Join Voss at liaison","SignalDesk",5000,-3200},
{"JO.1","Two Skies","Recover the escort plot","Chart",2200,-3200},
{"JO.2","Fourteen Seconds","Compare tapes at tower","Register",-2100,-4900},
{"JO.3","Blind Survey","Board Nine and fly east","Pass",0,-235},
{"JO.4","Ghost Traffic","Read the airborne trace","Receiver",410200,3300},
{"JO.5","Copper Line","Cut the automatic dispatch feed","Breaker",407400,4900},
{"JO.6","The First Watch","Read the harbor charter","Ledger",405000,6800},
{"JO.7","The Long Quay","Secure the ferry landing","Security",401500,8100},
{"JO.8","Return Channel","Open the buried pump gallery","IsolationValve",398500,9200},
{"JO.9","Two Witnesses","Present both originals at the core","Terminal",395500,9200},
{"JO.10","The Last Vote","Isolate the exchange","Breaker",393000,8500},
{"JO.11","Roll Call","Deliver the final record","FieldDesk",390500,9200},
{"JO.12","Cold Iron","Flood the primary machinery","IsolationValve",393000,9900},
{"JO.13","Open Passage","Evacuate the clinic before securing the pier","TraumaCase",403300,4900},
{"JO.14","Counterseal","Collect Tern's signed cancellation","Dispatch",408500,6200},
{"JO.15","Line repair","Repair Nine at the apron","FuseTray",-480,-630},
};
inline int Find(std::string_view id){for(int i=0;i<16;i++) if(id==Posts[i].Id)return i;return -1;}
inline double FerryX(double x,bool released,double dt){
    if(!released) return 401400;
    const double next=x+420*dt;
    return next<409000?next:409000;
}
struct Convoy {
    double X=403000,Y=5350,Speed=0;
    bool Step(double dt,double power,double turn,bool brake){
        Speed+=dt*(brake?-900:power*420-100);
        if(Speed<0)Speed=0;
        if(Speed>730)Speed=730;
        X-=Speed*dt;
        Y+=turn*Speed*dt;
        if(Y<4950||Y>6400||X<400400){X=403000;Y=5350;Speed=0;}
        return X<401200 && Y>5800 && Speed<1;
    }
};
template<class Keys> struct Progress {
 const Keys& K;
 bool Has(int i)const{return K.Contains(Posts[i].Id);}
 bool Eligible()const{return K.Contains("DB.Depart")&&K.Contains("DB.Solo")&&K.Contains("DB.Home")&&K.Contains("JO.Start");}
 bool Damaged()const{return K.Contains("JO.Damage");}
 bool PierClear()const{return Has(14)||K.Contains("Work.5010.3")||K.Contains("Work.5012.3")||K.Contains("JO.Watch")||K.Contains("Evidence.508.2");}
 bool CanUse(int i,bool memoryComplete)const{
    return Ready(i) && (i!=7||PierClear()) && (i!=9||memoryComplete);
 }
 bool Decided()const{return Has(10)||Has(12);}
 int Next()const{
    for(int i=0;i<10;i++) if(!Has(i)) return i==3&&Damaged()?15:i;
    return Decided()?11:10;
 }
 bool Ready(int i)const{
    if(!Eligible()||i<0||i>=16||Has(11))return false;
    if(i==13||i==14)return Has(5)&&!Has(7)&&!Has(i);
    if(i==12)return Next()==10;
    return i==Next();
 }
 bool Valid()const{
    if(!Eligible()||(Has(10)&&Has(12))||(Has(11)&&!Decided())||(Has(12)&&!Has(9)))return false;
    for(int i=1;i<=10;i++)if(Has(i)&&!Has(i-1))return false;
    return (!Has(7)||PierClear())&&(!(Has(13)||Has(14))||Has(5))&&(!Damaged()||(Has(2)&&!Has(3)));
 }
};
template<class K> Progress<K> Read(const K& k){return {k};}
}
