#pragma once
#include "WorkCatalog.h"
namespace ExpeditionWork {
constexpr int Capacity(){
    int total=0;
    for(const auto& e:Work)total+=e.Pay;
    return total;
}
constexpr bool Wallet(int cash){return cash>=0 && cash<=Capacity();}
constexpr const Entry* Lookup(int id){
    const int part=id/1000,n=id%1000;
    if(part<1||part>5||n<1||(n>30&&n<101)||n>220)return nullptr;
    const auto& e=Work[(part-1)*150+(n<101?n-1:n-71)];
    return e.Id==id?&e:nullptr;
}
constexpr const Puzzle* Problem(int id){
    for(const auto& item:Cases)if(item.Id==id)return &item;
    return nullptr;
}
constexpr int Rotate(int id){return (id*17+id/3+id/7)%3;}
constexpr int Choice(int id,int button){return (button+Rotate(id))%3;}
constexpr int Serial(int id){return 100+((id*37+id/11)%800);}
constexpr bool Audit(const Entry& e){return e.Pay && *e.Intel && !*e.Legacy;}
constexpr int Correction(int id){return (id%2?1:-1)*(2+id%13);}
constexpr bool SurveyGate(double dx,double y,double z,bool ridge,bool weather,bool diversion){
    if(dx<=-45 || dx>=45)return false;
    const double side=y<0?-y:y;
    return (ridge && side<130 && z>=25 && z<=75) ||
        (weather && side<85 && z>160 && z<=210) ||
        (diversion && side<155 && z>=45 && z<=100);
}
constexpr int Slip(int id,int button){return Serial(id)+(Choice(id,button)==2?-1:Choice(id,button))*(1+id%9);}
constexpr int Place(const Entry& e,int step){
    const Hub h=Hubs[e.Region];
    return h.Start+(e.Id*7+e.Id/5+step*(1+e.Id/11%(h.Size-1)))%h.Size;
}
constexpr bool Permit(const Entry& e,int part,int area,bool inTown,bool east,bool solo,bool pier){
    if(*e.Legacy || part!=e.Id/1000)return false;
    const int r=e.Region;
    if(part==1)return r<2?(area==0 && (r==0 || inTown)):r==area;
    if(part==4){
        if((r==17)!=east)return false;
        if((e.Id>=4017 && e.Id<=4027) || std::string_view(e.Group).find("Air circuit")==0)return solo;
    }
    if(part==5)return (r!=18)==east && !(pier && (e.Id==5015 || e.Id==5016 || e.Id==5018));
    return true;
}
constexpr bool Resolve(int id,bool a,bool b,bool nearby,bool paid,int button){
    const Entry* e=Lookup(id);
    return e && !*e->Legacy && !paid && a && (e->Pay?(nearby && (!Audit(*e)||b)):b) && button>=0 && button<3 && Choice(id,button)==0;
}
constexpr bool Channel(double x,double y,bool marked,bool surveyed){
    if(x<14800)return false;
    const double width=marked?1000:850;
    return (y>1400-width && y<1400+width) || (surveyed && y>=2250 && y<=2800);
}
}
