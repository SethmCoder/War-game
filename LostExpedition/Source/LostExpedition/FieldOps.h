#pragma once
#include "DesertRules.h"
#include "JointRules.h"
#include "ComplexRules.h"
#include "FieldCatalog.h"
#include <algorithm>
#include <string>
namespace FieldOps
{
    enum Section { Military, Research, Logistics, Expedition, Personnel, Communications, Maps, Other, Total };
    inline constexpr const char* Sections[]={"Military operations","Research program","Logistics and shipping","Expedition","Personnel","Communications","Maps and photographs","Unclassified","All files"};
    constexpr Section Classify(std::string_view K)
    {
        if(K=="Ghost Traffic"||K=="Two Witnesses")return Communications;
        if(K=="Roll Call"||K=="Open Passage")return Personnel;
        if(K=="The First Watch"||K=="Return Channel")return Research;
        for(const auto& J:Narrows::Posts)if(K==J.Title)return Military;
        if (K=="Blind vector" || K=="Tower watch" || K=="Missing observer") return Communications;
        if (K=="Observer statement" || K=="Sen log") return Personnel;
        if (K=="Fuel sample" || K=="Repair bill") return Logistics;
        for (const auto& Post:DryLake::Stops) if (!K.empty() && K==Post.Record) return Military;
        if (K=="Receiver plate" || K=="Drain diagram") return Maps;
        if (K=="Wire spool" || K=="Eastern intercept") return Communications;
        if (K=="Western orders" || K=="Signed exception" || K=="Desert dispatch") return Military;
        if (K=="Union minutes" || K=="Evacuation list") return Personnel;
        if (K=="Rail waybill" || K=="Receiver receipt" || K=="Tide card") return Logistics;
        for (const auto& S:Underworks::Sites) if (!K.empty() && K==S.File) return Research;
        if (K=="Overflow report" || K=="Shelter report" || K=="Clinic handover" || K=="Family token") return Personnel;
        if (K=="Conductor carbon" || K=="Shift compact" || K=="Medical release") return Logistics;
        if (K=="Pump diagram" || K=="Pilot soundings") return Maps;
        if (K=="Audit exception") return Research;
        if (K=="Personnel binder" || K=="Triage slip" || K=="Watch assignment") return Personnel;
        if (K=="Contact print" || K=="Marked chart") return Maps;
        if (K=="Receiver fragment" || K=="Channel log") return Communications;
        if (K=="Movement sheet" || K=="Issue carbon" || K=="Pencil note" || K=="Torn release" || K=="Survey instructions") return Expedition;
        if (K=="Namarra dossier" || K=="Naval orders") return Military;
        if (K=="Transfer register" || K=="Nadir recording") return Research;
        if (K=="Transit ledger" || K=="Berth log" || K=="Night manifest") return Logistics;
        if (K=="Test route marker") return Expedition;
        if (K=="Arlen's tag") return Personnel;
        if (K=="Radio transcript" || K=="Station codes" || K=="Command intercept" || K=="Patterned transmission") return Communications;
        if (K=="Operations map" || K=="Courier route card" || K=="Flight plan" || K=="Partial chart") return Maps;
        if (K=="Routing register" || K=="Platform timetable" || K=="Shift register" || K=="Hangar work card" || K=="Maintenance roll" || K=="Final transfer") return Logistics;
        if (K=="Housing roll") return Personnel;
        if (K=="Security orders" || K=="Flight roster" || K=="Coordination roster") return Military;
        if (K=="Sample provenance" || K=="Trial register" || K=="Legacy inscription") return Research;
        if (K=="Priority broadcast" || K=="Harbor message" || K=="Cross briefing" || K=="Machinist memo" || K=="Lab dictation") return Communications;
        if (K=="Instrument housing" || K=="Old gallery marks" || K=="Freight stamps") return Maps;
        return Other;
    }
    constexpr bool Evidence(const Pack::Entry& E) { return E.Group==Pack::Documents || *E.Body; }
    constexpr bool CanLink(bool LeftPin,bool RightPin,bool Same,int Rank)
    {
        return LeftPin && RightPin && !Same && Rank>=0 && Rank<=3;
    }
    constexpr bool Droppable(std::string_view Id)
    {
        return Id=="Field dressing" || Id=="Headlamp" || Id=="Water and rations";
    }
    constexpr bool CanTransfer(bool Deposit,int Available,int Load,int Units,bool Allowed)
    {
        return Available>0 && Allowed && (Deposit || Pack::Fits(Load,Units,1));
    }
    // Existing mission identifiers are the authoritative source for legacy copies.
    struct Source { const char* Id; const char* Item; };
    inline constexpr Source Sources[]={
        {"BT.Files","Namarra dossier"},{"WR.Marker","Test route marker"},{"FA.Tag","Arlen's tag"},
        {"FA.Plan","Operations map"},{"FA.Radio","Radio transcript"},{"FA.Relay","Station codes"},
        {"PK.Courier","Courier route card"},{"PK.Ledger","Transit ledger"},{"GF.Research","Transfer register"},
        {"GC.Plan","Flight plan"},{"BW.Orders","Naval orders"},{"Manifest","Night manifest"},{"BerthLog","Berth log"}
    };
    struct Milestone { const char* Id; const char* Outcome; };
    inline constexpr Milestone History[]={
        {"BT.Extracted","Saltwater Archive    /    Routing copy secured"},
        {"NE.Depart","Departure authorized    /    Serrano in command"},
        {"NE.Listen","Route echo    /    Bearing intercepted before report"},
        {"NE.Leave","Find Out What Happened    /    Compromise established, sender unknown"},
        {"WR.Landed","Fourteen Depart    /    Survey reached Namarra"},
        {"FA.Awake","White Rain    /    Expedition missing"},
        {"FA.Radio","Fort Ardent    /    Receiver restored"},
        {"FA.Relay","Signals in the Canopy    /    Surveillance interrupted"},
        {"PK.Safe","Port Kestrel    /    Resistance access"},
        {"PK.Rescued","The Quiet Prisoner    /    Rook freed"},
        {"PK.Report","Names on the Ledger    /    Glass identified"},
        {"GF.Research","Glass Facility    /    Transfer record recovered"},
        {"GC.Plan","Graycap    /    Flight plan secured"},
        {"BW.Orders","Blackwater    /    Orders recovered"},
        {"BW.Departed","Open Water    /    Vessel taken"},
        {"Board","Dead Calm    /    Shared dispatch established"}
    };
}
