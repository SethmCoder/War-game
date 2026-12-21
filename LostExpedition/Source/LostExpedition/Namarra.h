#pragma once
#include <algorithm>
#include <initializer_list>
#include <string_view>
#include <cmath>
namespace Namarra
{
    struct Member { const char *Name,*Post,*History,*Note; };
    inline constexpr Member Roster[]={
        {"Maj Ana Serrano","Expedition commander","Coastal operations staff college. Led two cyclone evacuations. Owns field authorizations and the abort decision.","Trusts Ward's terrain judgment. Requires a countersignature on any deviation."},
        {"Capt Elias Ward","Second in command","Veteran reconnaissance scout and former fireteam leader. Qualified patrol planner. Coordinates movement and succession.","Arlen knows his hand signals. Review the delayed withdrawal with Serrano before sailing."},
        {"Sgt Tom Arlen","Senior enlisted leader","Section instructor, advanced fieldcraft. Former teammate of Ward. Runs head counts and rear security.","Pairs the civilian party with Quinn. Insists on a second head count at every crossing."},
        {"Cpl Lina Okafor","Reconnaissance specialist","Coastal observation course. Former harbor lookout. Records sentry changes and approaches.","Prefers quiet observation to Quinn's close security. Agree a common halt signal."},
        {"Lt Min Seo","Navigation and survey","Hydrographic surveyor, certified coastal pilot. Plots safe bearings and verifies tidal corrections.","Trained with Patel. Will challenge any uncorrected instrument reading."},
        {"Lt Jesse Quinn","Security lead","Infantry platoon leader, protective escort qualification. Owns the outer screen and evacuation route.","Disputes Okafor's wide spacing. Defer to Serrano on civilian exposure."},
        {"Pte Sam Ortiz","Security specialist","Field radio and escort trained. Worked port security. Holds the last junction until relieved.","New to Arlen's section. Rehearse handover with the medic."},
        {"Sgt Dev Patel","Combat engineer","Bridge inspection and power isolation certified. Assesses structural hazards without energizing equipment.","Seo checks his load estimates. Will not sign a crossing without a second inspection."},
        {"Cpl Elise Tran","Communications specialist","Marine radio operator. Maintained storm relays. Records transmission times and authenticates traffic.","Shares the duty handset with command. Log all equipment exchanges."},
        {"Lt Jo Silva","Combat medic","Trauma nurse and wilderness medic. Supervises head injury screening and casualty evacuation.","May suspend field duty independently. Brief Ortiz on litter handling."},
        {"Dr Leila Nadir","Research director","Materials physicist, pulsed power diagnostics. Leads passive assessment and custody of copied records.","Supports Chen's sampling limits. Has final say on instrument standoff."},
        {"Dr Pavel Ilyin","Geologist","Volcanologist specializing in basalt alteration. Maps vents and natural thermal gradients.","Friendly rivalry with Nadir over heat sources. Bring independent calibration strips."},
        {"Dr Ruth Chen","Environmental scientist","Estuarine ecologist and water-quality auditor. Documents contamination and downstream impact.","Insists on clean controls before Ilyin opens a sample bag."},
        {"Dr Ines Duarte","Historical and archaeological specialist","Industrial archaeologist and archive conservator. Dates masonry, stamps and construction phases.","Questions the dates on Seo's charts. Photograph surfaces before anyone touches them."}
    };
    constexpr int Count=14,Military=10;
    // Actor slots exclude Ward. Slot six is the rescuer in White Rain.
    inline constexpr int CastOrder[]={0,3,4,5,6,7,2,8,9,10,11,12,13};
    enum Step { Family,Id,Kit,Map,Arlen,Voss,Depart,Scout,Survey,Listen,Report,
                Canopy,Binder,Log,Movement,Assignment,Issue,Photo,Route,Note,Plan,Medical,Recording,Torn,Leave,Total };
    struct Site { const char *Key,*Label,*Model,*Line; int X,Y; };
    inline constexpr Site Sites[]={
        {"NE.Family","Inspect family photograph","Pass","Ward    My wife tucked this in again. Our little girl counts the nights I'm home now.",-1370,960},
        {"NE.ID","Check identification","IdentityTag","CAPT E. WARD    /    Expedition deputy. Field command rests with Major Serrano.",-490,-920},
        {"NE.Kit","Pack survey equipment","ProvisionCase","Arlen    Spare batteries. You forgave me for leaving those behind yet?",1440,-910},
        {"NE.Map","Study expedition map","Chart","Survey the power site and its supply routes. Identify operators, copy technical records and report to command.",-1410,-910},
        {"NE.Arlen","Speak with Arlen","Receiver","Arlen    Fourteen. Ten uniforms, four civilians. I'll take the rear. You watch Serrano's blind side.",510,900},
        {"NE.Voss","Consult Commander Voss","Dispatch","Voss    I stay here. Serrano commands, you're her second. Document condition and capability. Nothing gets switched on or removed.",520,-930},
        {"NE.Depart","Authorize departure","Helm","Serrano    Cast off. Ward, lead us inland.",1790,0},
        {"NE.Scout","Observe the patrol lane","SurveyBeacon","Okafor    Directorate watch changed early. Quinn, keep the researchers below the ridge.",590,650},
        {"NE.Survey","Survey buried conduit","Relay","Nadir    No active feed. Ilyin, check the rock temperature. Duarte, copy that seal.",1290,560},
        {"NE.Listen","Monitor the relay","Receiver","Tran    That echo contains our revised bearing. We haven't sent the report yet.",1940,-580},
        {"NE.Report","Send contact report","SignalDesk","Serrano    Abort the survey. Arlen, get Ward across the cut. Everyone else take the ridge.",2250,600},
        {"NE.Canopy","Follow the staging route","Dispatch","Ward    The array kept a local copy. The field office is still on the service route.",5650,-490},
        {"NE.Binder","Personnel binder","Ledger","",-1500,980},
        {"NE.Log","Channel log","Receiver","",610,-950},
        {"NE.Movement","Movement sheet","Ledger","",-1340,-910},
        {"NE.Assignment","Watch assignment","Dossier","",-540,-900},
        {"NE.Issue","Issue carbon","Note","",1370,-920},
        {"NE.Photo","Contact print","Pass","",-1050,920},
        {"NE.Route","Marked chart","Chart","",420,940},
        {"NE.Note","Pencil note","Note","",1100,930},
        {"NE.Plan","Survey instructions","Dossier","",-1710,-700},
        {"NE.Medical","Triage slip","Note","",-490,900},
        {"NE.Recording","Receiver fragment","Receiver","",160,-940},
        {"NE.Torn","Torn release","Dossier","",1610,970},
        {"NE.Leave","Return to Fort Ardent","Helm","Ward    Someone gave them our route. No name on the copy. I need the harbor records.",1790,0}
    };
    template<class Flags> int Next(const Flags& Done)
    {
        if (Done.Contains("NE.Search"))
        {
            for (int i:{Binder,Log,Movement,Route}) if (!Done.Contains(Sites[i].Key)) return i;
            return Leave;
        }
        for (int i=Done.Contains("WR.Landed") ? Scout : Family;i<=Report;++i)
            if (!Done.Contains(Sites[i].Key)) return i;
        return Total;
    }
    template<class Flags> bool Allowed(int i,const Flags& Done)
    {
        if (i<0 || i>=Total || Done.Contains(Sites[i].Key)) return false;
        if (Done.Contains("NE.Search")) return (i>=Binder && i<Leave) || (i==Leave && Next(Done)==Leave);
        if (Done.Contains("NE.Preparing")) return i<Depart || (i==Depart && Next(Done)==Depart);
        if (i==Canopy) return Done.Contains("FA.Offline") && !Done.Contains("FA.Return") && !Done.Contains("NE.Leave");
        return Done.Contains("WR.Landed") && !Done.Contains("FA.Awake") && i>=Scout && i<=Report && (i!=Report || Next(Done)==Report);
    }
    inline int Index(std::string_view Key)
    {
        for (int i=0;i<Total;++i) if (Key==Sites[i].Key) return i;
        return -1;
    }
    struct Boat
    {
        double X=6710,Y=-540,Yaw=0,Speed=0;
        void Move(double Throttle,double Rudder,double Dt)
        {
            Speed+=((Throttle>0 ? 950 : 0)-Speed)*std::min(1.,Dt*1.7);
            Yaw=std::clamp(Yaw+Rudder*Dt*48.,-55.,55.);
            const double Angle=Yaw*.01745329252;
            X+=Speed*Dt*std::cos(Angle);
            Y=std::clamp(Y+Speed*Dt*std::sin(Angle),-4800.,4800.);
        }
        bool Clear() const { return X>=14800 && std::abs(Y-1400)<850; }
    };
}
