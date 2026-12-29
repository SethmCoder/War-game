#pragma once
#include "KestrelRules.h"
#include <string_view>
namespace LedgerRules
{
struct Brief { const char *Name,*Goal,*Lead; };
inline constexpr Brief Campaign[]={
 {"Operation Black Tide","Identify the purpose of the installation and extract the records.","The detail has a perimeter feed and a field kit."},
 {"The Namarra expedition","Establish what the Directorate is operating and preserve the expedition record.","The briefing chart identifies an unexplained power site."},
 {"Aegis","Trace the weapons program through the floating city and interrupt it.","Incoming cargo has a second set of records."},
 {"The Hidden Complex","Establish what the buried exchange controls and get the team out.","A freight line continues beneath the intake."},
 {"The Desert Base","Establish the origin of the conflicting warnings.","A relief detail is working near the strip."},
 {"The Joint Operation","Resolve the disputed orders and prevent another false dispatch.","The liaison detail has independent accounts."}
};
// The HUD consumes outcomes. Physical prompts retain the local action.
inline constexpr const char* RaidGoals[]={
 "Prepare the detail for entry","Establish the patrol pattern","Obtain archive clearance",
 "Gain access to the archive","Identify the purpose of the trials","Recover the matching routing record",
 "Withdraw with the evidence","Regroup for extraction","Operation complete"};
inline constexpr const char* UndergroundGoals[]={
 "Establish a way into the complex","Secure a field post","Determine what moved along the freight line",
 "Gain restricted access","Verify the original purpose of the installation","Establish which receiver came first",
 "Determine whether containment is intact","Reconstruct the timing of the conflicting orders",
 "Resolve the flooding emergency","Preserve the dispatch and withdraw"};
inline constexpr const char* DesertGoals[]={
 "Survey the perimeter","Establish a cover identity","Identify an unexplained flight",
 "Determine what the survey crew recorded","Recover the unaltered orders","Identify the source of the correction",
 "Qualify for flight training","Demonstrate a safe solo circuit","Reach the stranded crew",
 "Bring the observer home","Verify both warning records","Prepare the joint briefing","Liaison brief delivered"};
inline constexpr const char* JointGoals[]={
 "Establish coalition terms","Recover an independent plot","Verify the disputed interval",
 "Survey the eastern approach","Identify the unexplained traffic","Prevent automatic dispatch",
 "Establish who originally controlled the harbor","Secure the ferry landing","Regain access to the exchange",
 "Confront the Signal with independent records","Decide the fate of the exchange","Deliver the final account",
 "Disable the primary machinery","Protect the clinic convoy","Settle the watch dispute","Restore the aircraft"};
// A field conclusion is usable only with both original, examined records.
constexpr int Corroborate(std::string_view a,std::string_view b,int rank,bool studied,bool annotated)
{
    if(!studied || !annotated)return 0;
    auto pair=[&](std::string_view x,std::string_view y){return (a==x && b==y)||(a==y && b==x);};
    if(rank==2 && pair("Transit ledger","Transfer register"))return 108;
    if(rank==2 && pair("Transfer register","Flight plan"))return 109;
    if(rank==3 && pair("Night manifest","Berth log"))return 202;
    if(rank==2 && pair("Radio transcript","Station codes"))return 111;
    return 0;
}
struct Contract { const char *Pickup,*Paid,*Name,*Lead; int Pay; };
inline constexpr Contract Jobs[]={
 {"PK.Tools","Job.Tools","Return the missing tool case","The repair crew last worked along the market promenade.",35},
 {"PK.Packet","Job.Packet","Recover the sealed dispatch","The last runner followed the waterfront beyond the shipment.",45},
 {"PK.Meter","Job.Meter","Recover the clinic meter","A medic lost the meter on the southern approach to the depot.",30}
};
struct Offer { const char* Item; int Cost; };
inline constexpr Offer Stock[]={{"Water and rations",10},{"Field dressing",15},{"Headlamp",25},{"Machete",20}};
constexpr bool AtMarket(double x,double y){return x>=6640 && x<=8190 && y>=-1050 && y<=120;}
constexpr bool CanRedeem(bool recovered,bool paid,bool nearby){return recovered && !paid && nearby;}
constexpr bool CanBuy(int balance,int price,bool available,bool nearby){
    return nearby && available && price>0 && price<=balance;
}
constexpr bool Decode(int tens,int units){return tens==4 && units==6;}
}
