#pragma once
#include "AegisDistricts.h"
#include <string_view>

namespace Aegis
{
    struct Chapter { const char* Title; District Area; };
    inline constexpr Chapter Chapters[]={
        {"Dead Calm",Cargo},{"The Central Hub",Hub},{"False Security",Residential},
        {"Production Line",Industry},{"First Shot",Military},{"Restricted Research",Research},
        {"The Security Net",Hub},{"Flightline",Aviation},{"Below the Waterline",Lower},
        {"Strategic Defense",Defense},{"The City Turns",Residential},{"The Last Departure",Cargo}
    };
    // Persist Id, never the array index. Prerequisites within a chapter allow parallel leads.
    struct Step
    {
        int Mission;
        const char* Id;
        const char* Objective;
        const char* First="";
        const char* Second="";
    };
    inline constexpr Step Steps[]={
        {1,"Dock","Slip into the cargo district"},
        {1,"Manifest","Read the night manifest","Dock"},
        {1,"BerthLog","Check the berth terminal","Dock"},
        {1,"Board","Compare both freight records aboard the vessel","Manifest","BerthLog"},
        {2,"Dispatch","Trace the dispatch code to city administration"},
        {2,"Transit","Follow the public transit schedule"},
        {2,"Network","Compare military orders with civilian routing","Dispatch","Transit"},
        {3,"Imani","Reconnect with Imani Vale"},
        {3,"Census","Check the suppressed housing records","Imani"},
        {3,"Shelter","Find an evacuation route with Imani","Census"},
        {4,"Schedule","Recover the production schedule"},
        {4,"Rook","Find Rook"},
        {4,"SupplyLink","Ask Rook to compare production with the cargo manifest","Rook","Schedule"},
        {4,"StopProduction","Stop military production on the freight line","SupplyLink"},
        {5,"Cross","Meet Adrian Cross"},
        {5,"Issue","Collect Cross’s carbine at the west arms locker","Cross"},
        {5,"Aim","Sight the sentry control across the military passage","Issue"},
        {5,"Hit","Disable the sentry before approaching the order room","Aim"},
        {5,"Reload","Reload the carbine","Hit"},
        {5,"Orders","Review the chain of command with Cross","Reload"},
        // Historical journal key retained for replay only. No second Voss character.
        {6,"Voss","Establish the provenance of the samples"},
        {6,"Trials","Recover the weapons trial notes"},
        {6,"Analysis","Compare trial records with Nadir's observations","Voss","Trials"},
        {6,"StopResearch","Close the military trials program","Analysis"},
        {7,"Saran","Identify the source of the city alert"},
        {7,"Reroute","Move the team to the fallback route","Saran"},
        {7,"Silence","Disconnect military dispatch from public transit","Reroute"},
        {8,"Flights","Check the deployment register"},
        {8,"Service","Compare the hangar maintenance log"},
        {8,"Ground","Suspend military flight operations","Flights","Service"},
        {9,"Utilities","Trace the utility records"},
        {9,"OldLine","Inspect the unlisted service line","Utilities"},
        {9,"Isolate","Isolate military utilities and take the upper route","OldLine"},
        {10,"DefenseLog","Recover the defense coordination orders"},
        {10,"Command","Confirm command authority with Cross","DefenseLog"},
        {10,"StandDown","End organized military response","Command"},
        {10,"DefenseOff","Close strategic defense operations","StandDown"},
        {11,"Regroup","Reunite the team"},
        {11,"Clinic","Escort the clinic group to safety","Regroup"},
        {11,"Homes","Escort the apartment residents","Regroup"},
        {11,"Clear","Confirm the shelter count with Imani","Clinic","Homes"},
        {12,"LastRecord","Recover the remaining transfer intelligence"},
        {12,"ClosePort","End military shipping after evacuation","LastRecord"},
        {12,"RollCall","Account for the team at the patrol vessel"},
        {12,"Depart","Leave Aegis aboard the patrol vessel","RollCall","ClosePort"}
    };
    inline constexpr int StepCount=sizeof(Steps)/sizeof(Step);
    inline constexpr int MissionCount=sizeof(Chapters)/sizeof(Chapter);
}
