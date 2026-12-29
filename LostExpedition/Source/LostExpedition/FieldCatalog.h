#pragma once
#include <string_view>
namespace Pack
{
    enum Category { Weapons,Ammunition,Medical,Equipment,Provisions,Mission,Documents,Count };
    enum Verb { Inspect, Equip, Treat, Read, Wear, Eat };
    struct Entry
    {
        const char* Name;
        Category Group;
        const char* Summary;
        Verb Action=Inspect;
        const char* Title="";
        const char* Source="";
        const char* Found="";
        const char* Body="";
    };
    inline constexpr const char* Groups[]={"Weapons","Ammunition","Medical","Tools","Provisions","Mission","Evidence"};
    inline constexpr Entry Items[]={
#include "ComplexRecords.inl"
#include "DesertRecords.inl"
#include "JointRecords.inl"
        {"Personnel binder",Documents,"Compare the signed roster to the movement and duty sheets.",Read,"NAMARRA EXPEDITION — PERSONNEL & OPERATIONAL DOSSIER","Personnel office   /   Pre-deployment","Records storage","Fourteen authorized field personnel."},
        {"Channel log",Documents,"Confirmed transmission. Sender unknown.",Read,"Relay 03 / carrier history","Automatic recorder","Signals","CONFIRMED   04:17   Revised route R7 repeated on the Directorate net. Outbound report queued at 04:23. No operator ID in the recovered block."},
        {"Movement sheet",Documents,"Compare departure and relay times.",Read,"Launch movements","Pier duty watch","Operations","CONFIRMED   04:08   Fourteen embarked. Sealed R7 amendment issued at 04:12 aboard the launch. Shore copy still reads R4."},
        {"Watch assignment",Documents,"Access does not establish authorship.",Read,"Relief watch","Serrano","Personnel","SUSPECTED   Additional handset access. Two relief slots overlap. The watch was doubled for a medical check."},
        {"Issue carbon",Documents,"Two serials share a signature.",Read,"Handset issue","Quartermaster","Equipment","CONTRADICTORY   One unit returned, two countersigned. Pencil note references a damaged seal."},
        {"Contact print",Documents,"Photographic record, image lost.",Read,"Contact sheet / sleeve 6","Survey team","Records","UNKNOWN   Emulsion washed away. Reverse reads: relay cabinet open before we arrived."},
        {"Marked chart",Documents,"Two routes, one channel.",Read,"Soundings / east cut","Seo","Planning","CONTRADICTORY   Printed R4 crosses a shoal. Pencil R7 follows the east cut. A chart correction explains the diversion but not the early intercept."},
        {"Pencil note",Documents,"An innocent equipment discrepancy.",Read,"Loose issue slip","Stores duty","Accommodation","CONFIRMED   The first handset failed inspection. The replacement was charged against the same receipt."},
        {"Survey instructions",Documents,"Limits of field authority.",Read,"Operations order","Commander Voss","Operations","Identify the installation and operators. Trace related facilities, assess risk and report. No activation, removal or destructive testing."},
        {"Triage slip",Documents,"An overlap in the watch.",Read,"Duty substitution","Silva","Medical","CONFIRMED   Relief extended for the pressure check. Patient identity withheld."},
        {"Receiver fragment",Documents,"Listen for the repeated intervals.",Read,"Buffer recovery","Unidentified source","Signals","UNKNOWN   Three intervals repeat after power isolation. The recorder clock may have drifted."},
        {"Torn release",Documents,"Distribution page missing.",Read,"Dispatch receipt","Unknown clerk","Accommodation","UNKNOWN   R7 release witnessed by [torn]. The signature page is gone."},
        {"Reserve rounds",Ammunition,"Carbine reserve. Reload with R."},
        {"Carbine",Weapons,"Semi-automatic. Twelve rounds per magazine.",Equip},
        {"Machete",Weapons,"Eight directional cuts. Hold guard or time a parry.",Equip},
        {"Headlamp",Equipment,"Lights the way ahead. Equip again to switch off.",Wear},
        {"Water and rations",Provisions,"Restores hydration and up to 45 stamina.",Eat},
        {"Field dressing",Medical,"Stops bleeding, treats burns and supports fractures. Restores up to 35 health.",Treat},
        {"Namarra dossier",Documents,"Classified orders for a naval transfer.",Read,
         "Transit order  /  Namarra","Directorate logistics","Saltwater Archive",
         "RESTRICTED     /     ROUTING COPY\n\n"
         "To the duty officer\n\nHold the next material shipment at the island depot. Release it only after the naval clearance number matches the one on the sealed manifest. A clearance issued by the depot alone is insufficient.\n\n"
         "TRIAL ANNEX   /   MATCHING SEAL\n\nWeapons test draw exceeds installed capacity. Source unclassified by the laboratory. Namarra supply reference only. Site and operating state unconfirmed.\n\n"
         "ARCHIPELAGO DISTRIBUTION\n\nThe six islands remain under separate reporting orders. Research will forward test records to command. The industrial depots will continue to list the cargo by weight alone. Do not include the test designation on civilian receipts.\n\n"
         "CHANGE OF DESTINATION\n\nTrial cargo requires separate handling. Naval clearance required. The receiving facility is omitted from this copy. Direct all inquiries to the restricted naval desk.\n\n"
         "HANDWRITTEN NOTE    /    WARD\n\nThe seal on this copy matches no Directorate filing code. Someone made sure the depot could move the cargo without knowing where it was going."},
        {"Operations map",Documents,"Room assignments and the relay approach.",Read,
         "Fort Ardent  /  Operations plan","Duty watch","Operations table",
         "North wing    /    Stores and barracks. South wing    /    Workshop.\n\nLast inventory    /    Receiver supply fuse out of service. Equipment bay stocks unverified."},
        {"Radio transcript",Documents,"A call from the occupied harbor.",Read,
         "Recovered transmission","Port Kestrel clinic","Fort Ardent receiver",
         "Port Kestrel clinic calling on circuit 03. Anyone receiving?\n\nKeep this channel open."},
        {"Station codes",Documents,"Three nodes on the occupation network.",Read,
         "Network routing table","Surveillance station","Jungle relay",
         "01    Research\n02    Logistics\n03    Communications\n\nLocal surveillance feed disconnected."},
        {"Courier route card",Documents,"A route through the processing yard.",Read,
         "Courier's route card","Harbor courier","North sheds",
         "Keep clear of the main lane. The processing yard is north of the depot. Check the safe room for Imani's instructions."},
        {"Transit ledger",Documents,"The expedition route appears in a freight record.",Read,
         "Ledger extract","Directorate logistics","Kestrel depot",
         "Inbound 46    /    Returns 19    /    Bay 07\nThe recorded shipment weights do not match the cargo.\n\nThe expedition coordinates were copied under Saran's clearance. The ledger does not identify who sent them."},
        {"Transfer register",Documents,"Glass Facility dispatch register.",Read,
         "Test lot 46","Glass Facility","Laboratory dispatch",
         "Lot 46 matches the missing freight in the Kestrel ledger. Consigned to Graycap Airfield. Test reports list response times, but no yield."},
        {"Nadir recording",Documents,"Recovered research transcript.",Read,
         "Field recorder fragment","Dr. Leila Nadir","Glass Facility","The housing is ours. The part inside it is older. I keep thinking of the way they write up each test. They are waiting for a reply.\n\n[Transfer pending. Recording ends.]"},
        {"Flight plan",Documents,"Cargo movements under a flight number.",Read,
         "Air movement sheet","Graycap dispatch","Empty apron","Flight 46    /    Aircraft allocated    NONE\nCargo released to naval tender. Receiving station    Blackwater. Regional command personnel have already moved there."},
        {"Command intercept",Documents,"Regional authority withdrawn.",Read,
         "Blackwater    /    Last exchange","Recorded command channel","Regional command","WARD    Your research line is exposed. Kestrel has the freight records and your watch net is silent. Why my team?\n\nSARAN    They found a route that must remain unmapped. Do you think this stops at my command?\n\n[Regional orders no longer acknowledged. Resistance channel restored.]"},
        {"Partial chart",Documents,"An unfinished survey track.",Read,
         "Restricted chart fragment","Naval survey office","Blackwater","The same broken ring as the routing order appears at the last recorded sounding. The shipping register continues beyond it. A pencilled bearing ends at a single word: AEGIS."},
        {"Patterned transmission",Documents,"A repeated burst in open water.",Read,
         "Unidentified transmission","Patrol receiver","Open Water","Two short pulses. Silence. A longer reply. The intervals repeat even when the vessel turns. No station identification."},
        {"Naval orders",Documents,"An offshore destination for lot 46.",Read,
         "Restricted sailing order","Blackwater harbor master","Naval operations",
         "Lot 46 carries the archipelago seal. The attached chart ends in open water. A faint track continues beyond the published channel."},
        {"Night manifest",Documents,"Civilian cargo assignments.",Read,
         "Night manifest","Aegis freight office","West shed",
         "02.10    C-12    Market produce\n02.40    K-47    Clinic refrigeration units\n\nDispatch stamps issued by public transit."},
        {"Berth log",Documents,"Restricted cargo assignments.",Read,
         "Berth log","Naval quartermaster","East berth terminal",
         "02.40    K-47    Military optics\n03.20    V-09    Patrol engines\n\nDo not publish the military cargo list."},
        {"Overflow report",Documents,"Late arrivals reached secondary care.",Read,"Overflow ward","Imani Vale","South shelter","The last party missed the protected crossing. All reached cover. Late patients remain at the overflow ward under observation."},
        {"Shelter report",Documents,"Both groups made the protected window.",Read,"South shelter census","Imani Vale","South shelter","Clinic and residential escorts checked in before the crossing closed. No patients needed diversion."},
        {"Conductor carbon",Documents,"Public dispatch will keep a relief channel.",Read,"Lien / retained carbon","Transit union","Hub","K-47 is signed twice. The municipal board controls tickets but a Directorate liaison assigns the rolling stock. Leave channel six with the conductor."},
        {"Clinic handover",Documents,"An escort is available for patients.",Read,"Sal / night handover","Clinic","Residential","Patients without numbers are still patients. Two stretchers first, then families. Follow the green tape to the south shelter."},
        {"Shift compact",Documents,"Workers can maintain backup lighting.",Read,"Oren / work stoppage","Shop stewards","Industrial","No military loads after the bell. Keep the emergency circuit staffed. Medical refrigeration stays on the residential bus."},
        {"Pump diagram",Documents,"Emergency feed diverted to housing.",Read,"Ada / bus diagram","Utilities","Lower gallery","Sea intake --> pump 4 --> isolator B\n                          |\n                          +--> housing reserve\n\nDo not tie the legacy return into the public bus."},
        {"Family token",Documents,"Two occupants share one travel permit.",Read,"Nia / token 183","Housing desk","Block C","One adult and one dependent. Both need seats. The second line was erased in the last census."},
        {"Audit exception",Documents,"An approval predates the request.",Read,"Jin / laboratory exceptions","Research ethics desk","Research","05.59 approval issued. 06.07 application opened. The console amended its own routing rule after the operator logged out. Check clock drift before alleging interference."},
        {"Medical release",Documents,"Fitters reserved a medical lane.",Read,"Tess / release order","Apron service crew","Aviation","The emergency roster uses the same windows as the garrison. Our fitters will escort clinic patients past the queue."},
        {"Pilot soundings",Documents,"Outer channel plotted by the harbor pilot.",Read,"Eli / channel plan","Harbor pilot","Cargo","West berth --> service buoys --> deep water. The inner spar has parted. Give the broken hull a wide berth."},
        {"Routing register",Documents,"Central Hub   /   Allocation office",Read,"K-47   /   Dispatch exceptions","Allocation office","Central Hub","03.12   K-47     Quay to assembly     Six wagons\n03.19   K-47     Assembly to clinic     Six wagons\n\nSend both copies to the same desk. The conductor has the carbon."},
        {"Platform timetable",Documents,"Central Hub   /   Transit clerk",Read,"Last service   /   Westbound","Transit clerk","Central Hub","02.50     Housing     Public\n03.10     Housing     Public    [struck through]\n03.10     Works       Reserved\n\nDo not change the platform clock. The passengers still have tickets."},
        {"Housing roll",Documents,"Residential   /   Ward office",Read,"Occupied floors   /   Block C","Ward office","Residential","Clinic meals     48\nRegistered beds     32\n\nReport the old figure until the harbor clears the new arrivals. Children share a number with their guardian."},
        {"Shift register",Documents,"Industrial   /   Assembly clerk",Read,"Third shift   /   K-47","Assembly clerk","Industrial","Six wagons of field housings. Charge against clinic stock. Retain the stamping die at the bench.\n\nThe handwriting changes after the word clinic."},
        {"Security orders",Documents,"Military   /   Garrison adjutant",Read,"Emergency delegation","Garrison adjutant","Military","Regional clearance lapsed at Blackwater. City security may still receive emergency orders under Saran's seal. Keep the two duty books separate."},
        {"Sample provenance",Documents,"Research   /   Intake technician",Read,"Specimen envelope   /   17","Intake technician","Research","Casing received from assembly. Insert recovered in the lower gallery. Surface scoring continues beneath the new mount.\n\nThe cast of the seal is attached upside down."},
        {"Trial register",Documents,"Research   /   Lab recorder",Read,"Bench 17   /   Clock check","Lab recorder","Research","06.14.08     Recorder trace begins\n06.14.11     Supply switch closed\n06.14.12     Calibration aborted\n\nBoth clocks visible. Contact sheet withheld."},
        {"Flight roster",Documents,"Aviation   /   Operations desk",Read,"Departure board   /   East apron","Operations desk","Aviation","04.20   C-12   Medical\n04.20   M-12   Deployment\n04.35   C-14   Medical\n\nA pencil line joins the two 04.20 entries."},
        {"Hangar work card",Documents,"Aviation   /   Duty fitter",Read,"Airframe release","Duty fitter","Aviation","C series retain medical fittings. M series await carriage racks. Stand-down applies to M numbers only. Return keys to the crew lead."},
        {"Maintenance roll",Documents,"Lower Works   /   Utility foreman",Read,"Lower gallery   /   Service history","Utility foreman","Lower Works","As-built survey begins at joint 12. Joints 1 to 11 supplied under an earlier contract. No drawings survive. Dry inspection access along the outside edge."},
        {"Legacy inscription",Documents,"Lower Works   /   Ward",Read,"Rubbing from the return line","Ward","Lower Works","Three shallow strokes. A gap the width of a thumb. Three more. The Directorate plate was screwed through the last set."},
        {"Coordination roster",Documents,"Strategic Defense   /   Watch commander",Read,"Relief authority","Watch commander","Strategic Defense","Unit release requires the duty officer or a signed order from military command. The Directorate controls the city garrison. Its opposing force still issues independent inland transfers. Both use valid credentials on this relay."},
        {"Final transfer",Documents,"Naval and Cargo   /   Harbor clerk",Read,"Inland receipt   /   Torn duplicate","Harbor clerk","Naval and Cargo","K-47    Return shipment    One insert\nReceiving level    Below grade\nInland destination    [edge missing]\n\nThere is no return signature."},
        {"Priority broadcast",Documents,"Central Hub   /   Saran",Read,"Emergency channel","Saran","Central Hub","Ward. You left a trail all the way from Blackwater."},
        {"Harbor message",Documents,"Residential   /   Imani Vale",Read,"Harbor channel","Imani Vale","Residential","They publish the old count. I still see families arriving."},
        {"Cross briefing",Documents,"Military   /   Adrian Cross",Read,"Duty channel","Adrian Cross","Military","Capt Adrian Cross / former dock patrol, now garrison movement officer. I transferred here after the ferry strike to protect the crews. I signed off on sealed freight. The missing passengers were in those wagons. I owe their families the release codes. I never saw the receiving floor."},
        {"Machinist memo",Documents,"Industrial   /   Rook",Read,"Bench channel","Rook","Industrial","I used to sign these slips. The batch numbers look wrong."},
        {"Lab dictation",Documents,"Research   /   Lab technician",Read,"Trial 17   /   Voice log","Lab technician","Research","Trial seventeen. The recorder started before the switch was closed. Keep both clocks in the photograph."},
        {"Instrument housing",Documents,"Research   /   Ward   /   Field camera",Read,"Instrument housing","Ward   /   Field camera","Research","Original field exposure."},
        {"Old gallery marks",Documents,"Lower Works   /   Ward   /   Field camera",Read,"Old gallery marks","Ward   /   Field camera","Lower Works","Original field exposure."},
        {"Freight stamps",Documents,"Industrial   /   Ward   /   Field camera",Read,"Freight stamps","Ward   /   Field camera","Industrial","Original field exposure."},
        {"Archive pass",Mission,"Access credential for the archive security door."},
        {"Receiver fuse",Mission,"Restores power to the radio when fitted at signals."},
        {"Arlen's tag",Mission,"Expedition security lead.",Read,"Stamped service tag","Sergeant Tom Arlen","Fort perimeter","T. ARLEN   /   SECURITY\nThe edge is split. Ward remembers his friend pulling him toward cover."},
        {"Clinic shipment",Mission,"Cold chain 46. Return pallet 19. Keep sealed for the clinic."},
        {"Test route marker",Mission,"The stamp matches the archive transit order.",Read,"Test marker rub","Shore survey","Namarra landing","The same broken ring as the archive seal. The lower inscription is unreadable."}
    };
    constexpr const char* Relevance(std::string_view Item)
    {
        if (Item=="Nadir recording" || Item=="Flight plan" || Item=="Partial chart" ||
            Item=="Command intercept" || Item=="Patterned transmission") return "Recovered offshore investigation record";
        if (Item=="Test route marker" || Item=="Arlen's tag") return "Expedition evidence";
        if (Item=="Night manifest" || Item=="Berth log") return "Compare dispatch codes at the vessel board.";
        if (Item=="Naval orders") return "Establishes an offshore bearing.";
        if (Item=="Transfer register") return "Connects the missing freight to Graycap.";
        if (Item=="Namarra dossier") return "Connects the weapons trials to restricted naval transfers.";
        if (Item=="Operations map") return "Required with the fuse to restore the receiver.";
        if (Item=="Radio transcript") return "Identifies Port Kestrel and the clinic.";
        if (Item=="Station codes") return "Identifies three network nodes after relay shutdown.";
        if (Item=="Courier route card") return "Points to the processing yard where Rook is held.";
        if (Item=="Transit ledger") return "Bring this record to Rook for decoding.";
        for (const auto& E:Items) if (E.Group==Documents && Item==E.Name) return E.Summary;
        return "";
    }
    constexpr bool Critical(std::string_view Item)
    {
        return Item=="Night manifest" || Item=="Berth log" || Item=="Naval orders" || Item=="Transfer register" ||
            Item=="Operations map" || Item=="Receiver fuse" || Item=="Clinic shipment" ||
            Item=="Archive pass" || Item=="Namarra dossier" || Item=="Transit ledger" ||
            Item=="Machete" || Item=="Water and rations" || Item=="Test route marker";
    }
    inline constexpr Entry Unknown{"",Mission,"Recovered mission item."};
    constexpr const Entry& Find(std::string_view Key)
    {
        for (const auto& Row : Items) if (Key==Row.Name) return Row;
        return Unknown;
    }
    constexpr int Capacity=28;
    constexpr int Units(std::string_view Key)
    {
        if (Key=="Carbine") return 8;
        if (Key=="Machete" || Key=="Clinic shipment") return 4;
        if (Key=="Headlamp" || Key=="Water and rations") return 2;
        return 1;
    }
    constexpr int AmmoUnits(int Reserve) { return (Reserve+11)/12; }
    constexpr bool Fits(int Load,int UnitsEach,int Quantity)
    {
        return Load>=0 && Load<=Capacity && UnitsEach>0 && Quantity>0 && Quantity<=(Capacity-Load)/UnitsEach;
    }
    constexpr bool CanMove(std::string_view Key,bool Equipped,bool BeforeDeparture)
    {
        return !Equipped && Find(Key).Group!=Mission && Key!="Reserve rounds" &&
            !(BeforeDeparture && Key=="Machete");
    }
    constexpr int Cycle(int Index,int Delta,int Size)
    {
        return Size<=0 ? 0 : ((Index+Delta)%Size+Size)%Size;
    }
}
