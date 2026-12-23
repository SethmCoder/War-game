#pragma once
#include "CampaignTrail.h"
namespace Aegis
{
    struct Platform { int X,Y,Z; const char* Name; };
    inline constexpr Platform Zones[]={
        {3700,0,0,"Naval and Cargo"},{8900,0,100,"Central Hub"},{8900,-5200,100,"Residential"},
        {8900,5200,-150,"Industrial"},{14100,0,-150,"Military"},{14100,5200,0,"Research"},
        {14100,-5200,320,"Aviation"},{19300,5200,-600,"Lower Works"},{19300,0,0,"Strategic Defense"}
    };
    inline constexpr Platform ApronReturn{Zones[Aviation].X+225,Zones[Aviation].Y-1290,Zones[Aviation].Z+95,"North apron"};
    struct Crossing { District A,B; };
    inline constexpr Crossing Bridges[]={{Cargo,Hub},{Hub,Residential},{Hub,Industry},{Hub,Military},
        {Residential,Aviation},{Aviation,Military},{Industry,Research},{Military,Research},
        {Research,Lower},{Military,Defense},{Defense,Lower}};
    enum Kind { RecordFile, Contact, Control, Quiet, Range, Evac, Exit, Optional, Witness, Pump, AidCase };
    struct Site { District D; int X,Y; const char* Event; const char* Name; Kind Type; const char* Response; };
    inline constexpr Site Sites[]={
        {Hub,-900,-840,"Dispatch","Routing register",RecordFile,"A transit stamp appears on restricted freight."},
        {Hub,910,860,"Transit","Platform timetable",RecordFile,"The last public train never appears on the departure board."},
        {Hub,900,-850,"Network","Dispatch comparison",Control,"One desk issued both clearances. Residential counts disagree."},
        {Hub,-910,880,"Network","Conductor log",Quiet,"The conductor kept a second set of passenger totals."},
        {Residential,-1070,800,"Imani","Imani Vale",Contact,"Imani    They publish the old count. I still see families arriving."},
        {Residential,1030,-910,"Census","Housing roll",RecordFile,"Entire floors are missing from the register."},
        {Residential,-870,-1030,"Shelter","Clinic relief shift",Quiet,"Imani    They trust us enough to prepare the clinic."},
        {Residential,950,880,"Shelter","Passenger refuge",Control,"The harbor refuge is open to unregistered residents."},
        {Industry,970,-890,"Schedule","Shift register",RecordFile,"The third shift uses the same marks as naval cargo."},
        {Industry,-890,930,"Rook","Rook",Contact,"Rook    I used to sign these slips. The batch numbers look wrong."},
        {Industry,-940,-1010,"SupplyLink","Bench comparison",Control,"Rook    That clinic order paid for an entire military run."},
        {Industry,980,820,"StopProduction","Worker council",Quiet,"The shift walks out. No replacements leave the floor."},
        {Industry,250,1380,"StopProduction","Batch authorization",Control,"The line stops. The duty officer reports an intrusion."},
        {Military,-1280,800,"Cross","Adrian Cross",Contact,"Cross    I signed those transfers. Now my own guns are covering the order room. I'll get you a rifle."},
        {Military,-890,-880,"Issue","Emergency arms locker",Control,"Cross    The sentry has the passage covered. Take my carbine. Hit its orange control box."},
        {Military,950,-880,"Hit","Sentry control",Range,"Remote sentry controller"},
        {Military,1120,1020,"Orders","Security orders",RecordFile,"Cross    My watch is moving on the gunshot. Take the order book. I'll answer for the missing rifle."},
        {Research,-1100,1030,"Voss","Sample provenance",RecordFile,"Ward    Nadir saw that seal before the ambush."},
        {Research,1050,890,"Trials","Trial register",RecordFile,"The response timestamp precedes the test."},
        {Research,920,-1070,"Analysis","Comparison microscope",Control,"The housing is new. The instrument inside predates the city."},
        {Research,-850,-980,"StopResearch","Ethics hold",Quiet,"The staff suspend the trials and keep the records intact."},
        {Research,-1400,300,"StopResearch","Trial authorization",Control,"Trials terminated. The lab reports a security breach."},
        {Hub,1330,330,"Saran","Priority broadcast",Contact,"Saran    Ward. You left a trail all the way from Blackwater."},
        {Hub,-420,1260,"Reroute","Service channel",Quiet,"The group disperses. Emergency lines remain available."},
        {Hub,430,-1280,"Reroute","Public announcement",Control,"The crowd clears the concourse. Patrols close in."},
        {Hub,-1300,-310,"Silence","Civil dispatch",Control,"Public operators regain control. Patrols lose coordination."},
        {Aviation,910,-950,"Flights","Flight roster",RecordFile,"Military flights share civilian departure windows."},
        {Aviation,-860,935,"Service","Hangar work card",RecordFile,"The evacuation aircraft have separate service numbers."},
        {Aviation,-1050,-860,"Ground","Crew stand-down",Quiet,"The flight crews refuse further military departures."},
        {Aviation,980,880,"Ground","Deployment queue",Control,"Military departures suspended. Emergency flights remain open."},
        {Lower,-970,-940,"Utilities","Maintenance roll",RecordFile,"A service run continues past the original construction date."},
        {Lower,980,1110,"OldLine","Legacy inscription",RecordFile,"The interval matches the receiver aboard the vessel."},
        {Lower,980,-940,"Isolate","Maintenance handover",Quiet,"The service crew preserves the dry passage."},
        {Lower,-980,1120,"Isolate","Restricted service",Control,"The lower gallery floods. The raised crossing remains."},
        {Defense,980,-850,"DefenseLog","Coordination roster",RecordFile,"Two authorities still issue separate orders."},
        {Defense,-960,810,"Command","Cross secure line",Contact,"Cross    One seal belongs to the garrison. The other is independent."},
        {Defense,-990,-910,"StandDown","Duty officer",Quiet,"The remaining units stand down."},
        {Military,-940,1220,"StandDown","Command release",Control,"Regional orders revoked."},
        {Defense,990,920,"DefenseOff","Defense mandate",Control,"Organized defense ends. Evacuation lanes open."},
        {Residential,-340,1370,"Regroup","Relief team",Contact,"Imani    We're together again. Two groups are unaccounted for."},
        {Residential,-1330,-360,"Clinic","Clinic group",Evac,"Clinic patients are moving to shelter."},
        {Residential,1360,390,"Homes","Apartment group",Evac,"Residents are moving to shelter."},
        {Residential,0,-1440,"Clear","Shelter count",Control,"All registered groups accounted for. The last crossing is clear."},
        {Cargo,1650,240,"LastRecord","Final transfer",RecordFile,"The last inland shipment has a receiving floor below ground. Find the harbor crew."},
        {Cargo,480,-520,"ClosePort","Harbor authority",Quiet,"Harbor crews suspend military shipping."},
        {Cargo,-710,430,"ClosePort","Freight mandate",Control,"The final military departure is cancelled."},
        {Cargo,-3600,335,"RollCall","Crew manifest",Control,"All hands accounted for."},
        {Cargo,-3100,-290,"Depart","Vessel helm",Exit,"Ward    Hold that bearing. We still have one delivery to trace."},
        {Hub,1280,-720,"City.Clerk","Conductor carbon",Witness,"Lien    I can keep the public address line open. Give me the duplicate stamp."},
        {Residential,-1180,-810,"City.Nurse","Clinic handover",Witness,"Sal    Bring me the unlisted names. I'll mark the dry route for the stretchers."},
        {Industry,1310,930,"City.Union","Shift compact",Witness,"Oren    Shut down the presses if you must. My crew will keep the lights on."},
        {Lower,-1270,790,"City.Power","Pump diagram",Witness,"Ada    Hold that breaker. I can divert the emergency feed to housing."},
        {Residential,1230,-510,"City.Family","Family token",Witness,"Nia    My son shares my ticket. They count one of us. Will you count two?"},
        {Research,-1210,-510,"City.Auditor","Audit exception",Witness,"Jin    I trusted the review board. Then it approved a trial before I submitted it."},
        {Aviation,1190,750,"City.Fitter","Medical release",Witness,"Tess    I still wear their badge. The medical crews answer to me."},
        {Cargo,1040,220,"City.Pilot","Pilot soundings",Witness,"Eli    Stay off the marked channel. The pontoons are drifting into it."},
        {Research,0,1390,"Photo","Instrument housing",Optional,"Unidentified housing"},
        {Lower,0,1380,"Photo","Old gallery marks",Optional,"Gallery marks"},
        {Industry,0,-1420,"Photo","Freight stamps",Optional,"Freight stamps"},
        {Lower,-1350,-650,"City.PumpA","Intake A",Pump,"Intake sealed. Start the discharge pump across the yellow crossing."},
        {Lower,1350,710,"City.PumpB","Discharge B",Pump,"Discharge running. The lower gallery is safe to cross."},
        {Research,995,465,"City.LabKit","Laboratory first aid",AidCase,"Recovered two sterile field dressings."}
    };
    inline constexpr int SiteCount=sizeof(Sites)/sizeof(Site);
    inline const Step* FindStep(std::string_view Id)
    {
        for (const auto& S:Steps) if (S.Id==Id) return &S;
        return nullptr;
    }
    inline bool Ready(const Trail& T,const Site& S)
    {
        if (T.Mission<2 || T.Mission>MissionCount) return false;
        if (S.Type==Optional) return true;
        if (S.Type==Witness) return false;
        if (S.Type==Range) return T.Has("Issue") && !T.Has("Hit");
        if (std::string_view(S.Event)=="Issue" && T.Has("Issue")) return true;
        const auto* Rule=FindStep(S.Event);
        return Rule && T.Available(*Rule);
    }
}
