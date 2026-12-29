#pragma once
#include <string_view>
namespace FieldInquiry {
struct File { int Id; const char *Name,*Local,*First,*Remote,*Second,*Trap; };
inline constexpr File Files[]={
    {101, "A borrowed voice", "Survey log: our call came back before the last word left the set.", "Reject the echo", "Ridge receipt: only the runner carries Serrano's wet signature.", "Trust the runner", "Repeat the radio call"},
    {102, "Canopy silence", "Meter strip: the listening line draws power even between storms.", "Cut the steady load", "Bird survey: every burst repeats when the west antenna turns.", "Park the west array", "Disconnect the weather gauge"},
    {103, "A second trail", "Patrol log: no tracks beyond the flooded cut. Boots muddy on both banks.", "Search the crossing", "Field photo: a broken strap hangs above the dry rock shelf.", "Climb to the shelf", "Follow the paved road"},
    {104, "The missing sender", "Release carbon: no name, but the route was copied before departure.", "Preserve the timestamp", "Receiver fragment: a second voice finishes the same grid reference.", "Keep both voices", "Name the last speaker"},
    {105, "The quiet prisoner", "Transfer sheet: the only unnumbered passenger repairs receivers.", "Claim the technician", "Union note: repair crew returned short one man. Their cart is still outside.", "Return the cart under escort", "Order a prisoner count"},
    {106, "Weight of a signature", "Scale slip: each empty van weighs as much as the supposed cargo.", "Deduct the tare", "Dispatch carbon: Saran cleared a route, not the individual parcels.", "Compare route seals", "Charge the driver"},
    {107, "Cold freight", "Laboratory register: only military trials are kept cold on return.", "Trace the chilled returns", "Quay tax: prototypes travel under the exemption for test instruments.", "Audit exempt crates", "Seize clinic stores"},
    {108, "The empty flight", "Departure log: a pilot signed in twice but only one tank was filled.", "Flag the duplicate sortie", "Hangar bill: the grounded airframe still has a destination stamp.", "Trace the unflown order", "Trust the passenger list"},
    {109, "Under naval seal", "Harbor copy: domestic transports never carry a second customs stamp.", "Open the double seal", "Tide book: the deep berth is booked after the last local crossing.", "Check the late berth", "Take the ferry schedule"},
    {110, "The silent quay", "Command note: patrols answer to the last signed recall, not the loudest radio.", "Reissue the recall", "Duty slate: the relief boat will not sail until its crew is counted.", "Dispute the muster", "Sound general quarters"},
    {111, "Kestrel shutters", "Imani's note: market shutters stay closed except during clinic deliveries.", "Use a clinic delivery", "Repair receipt: the union holds a second key for the safe room.", "Call in the union key", "Ask the harbor inspector"},
    {112, "Dead air", "Fort meter: the receiver has power but the feed goes cold beyond the splice.", "Bridge the splice", "Service tag: the field battery runs the set independently of the tower.", "Use reserve power", "Replace the speaker"},
    {201, "Dead calm", "Night manifest: the berth was occupied before the listed arrival.", "Contest the berth time", "Dockhand tally: two crews signed for one refrigerated hold.", "Compare crew marks", "Trust the sailing date"},
    {202, "The central hub", "Tram ledger: one route has dispatch priority but sells no tickets.", "Trace the empty service", "Stamped order: the civilian grid ends at the municipal boundary.", "Follow the extra circuit", "Close public transit"},
    {203, "False security", "Housing office: a whole occupied block reports zero water use.", "Restore the missing block", "Shelter roster: families share the same forged room number.", "Reconcile family names", "Accept the head count"},
    {204, "Production line", "Batch ledger: only the test press accepts the black trial die.", "Withdraw the trial die", "Freight note: military production stops when its return bins are full.", "Quarantine the returns", "Stop hospital production"},
    {205, "First shot", "Cross's sketch: the training aperture shows a painted reflection.", "Identify the real aperture", "Maintenance sheet: the sentry test cycles twice before its shutter moves.", "Use the second cycle", "Aim at the reflection"},
    {206, "Restricted research", "Lab book: the control samples never leave refrigeration.", "Separate the warm samples", "Nadir's margin: only the second copy still has the original trial numbers.", "Match the carbon numbers", "Burn all records"},
    {207, "The security net", "Switchboard: public lines have paired return paths. The alert has one.", "Silence the single return", "Transit log: the false bulletin repeats on an abandoned station loop.", "Retire the old loop", "Mute every station"},
    {208, "Flightline", "Dispatch stamp: a launch requires a matching inspection for that airframe.", "Withdraw inspection clearance", "Hangar ledger: military towing tractors share one allocation number.", "Freeze the tractor allocation", "Close the civilian apron"},
    {209, "Below the waterline", "Flow chart: the military spur rises while the city pressure falls.", "Isolate the rising spur", "Utility book: the old line is absent from every civilian meter.", "Close the unmetered line", "Drain the district"},
    {210, "Strategic defense", "Orders: Cross can countersign a stand-down only for the current watch.", "Authenticate the watch", "Defense record: one command bears an expired regional mandate.", "Challenge the mandate", "Relay the oldest order"},
    {211, "The city turns", "Clinic census: two stretchers occupy four seats each.", "Reserve eight seats", "Resident slate: the apartments can use the dry upper walkway.", "Separate the walking group", "Count only passengers"},
    {212, "Last departure", "Shipping desk: the final military berth shares a tug with the evacuation.", "Release the evacuees first", "Roll book: the last crew is listed under the patrol vessel's old name.", "Reconcile the renamed boat", "Close every berth"},
    {301, "Blind sounding", "Tide card: a falling gauge exposes the intake grating.", "Use the ebb mark", "Utility drawing: the upper inspection gallery crosses above the flood line.", "Take the high gallery", "Open the flood inlet"},
    {302, "A dry room", "Shift register: the north bay was the only room still issuing paper records.", "Set up in the records bay", "Pump note: the survey bench stands above the emergency overflow.", "Raise the field desk", "Store records on the floor"},
    {303, "Empty wagons", "Invoice: freight weight is unchanged after unloading.", "Check the wagon lining", "Rail log: the same car entered twice but never left.", "Trace the duplicate number", "Accept the delivery"},
    {304, "Two keys", "Badge book: a brass line across the stamp identifies a service pass.", "Validate the brass pass", "Fitter's drawing: the return spring sits outside the broken latch.", "Restore the service latch", "Force the sealed door"},
    {305, "The rain gauge", "Survey charter: original reels start with a dry calibration tone.", "Keep the dry leader", "Union minutes: the rain gauge was removed before the amended survey.", "Date the reel by the gauge", "File the amended survey"},
    {306, "Behind the steel", "Projection sheet: only one receiver plays the room echo before speech.", "Reject the pre-echo", "Operator reel: the mechanical click is present on all original takes.", "Match the common click", "Trust the cleanest voice"},
    {307, "Open circuit", "Containment sheet: the south line still draws current during isolation.", "Separate the live return", "Inspector photo: the spare bridge is in place despite a red seal.", "Remove the spare bridge", "Restore full power"},
    {308, "Two first shots", "Time clerk: both notices were recopied at noon, long after receipt.", "Compare receipt stamps", "Field copy: the clock hands were offset by the same service bell.", "Align the bell marks", "Compare copy times"},
    {309, "Backflow", "Evacuation plan: the crew channel shares power with the archive drain.", "Reserve the crew channel", "Archive diagram: the return channel can still drain the lower stacks.", "Protect the stacks", "Power both at once"},
    {310, "The last carbon", "Dispatch ledger: the original was destroyed but the backing sheet kept the impression.", "Lift the impression", "Switch record: the field post retained a dated acknowledgement.", "Preserve the acknowledgement", "Replace the missing signature"},
    {401, "Dust transit", "Ridge survey: only the relief truck crosses the dry cut without stopping.", "Read the relief tracks", "Road book: the south barrier opens for the water shift at dusk.", "Use the water shift", "Walk the active runway"},
    {402, "Relief detail", "Gate carbon: the repair roster carries a countersign from the previous watch.", "Present the older signature", "Shift list: Cross is entered under the relief truck rather than his unit.", "Verify the truck crew", "Demand flight clearance"},
    {403, "Tower watch", "Schedule: two fighter sections share a single alert. One survey slot is unpaired.", "Separate the solo slot", "Fuel issue: only one crew requested a survey reserve.", "Match the reserve issue", "Count all alerts equally"},
    {404, "Kestrel Nine", "Airframe book: the extra aerial records raw data before correction.", "Retain the raw channel", "Repair ticket: the test recorder duplicates the signal on an untouched spool.", "Secure the backup spool", "Discard the extra aerial"},
    {405, "Raw vector", "Carbon set: the correction stamp cuts through a pre-existing flight line.", "Recover the underlying line", "Dispatch receipt: tower time predates the corrected copy.", "Use the earlier receipt", "Take the final tracing"},
    {406, "Blind vector", "Lab bench: both harnesses repeat one turn despite opposing inputs.", "Find the common correction", "Screen test: the shielded recorder alone preserves the original heading.", "Read the shielded trace", "Average the two turns"},
    {407, "Check ride", "Sen's log: only the dual-control check is signed for instruction.", "Request the dual check", "Tower note: Sen can observe an independent circuit from the ground.", "Use tower coaching", "Claim a combat rating"},
    {408, "The training circuit", "Maintenance card: a free control run returns to its original mark.", "Verify the return mark", "Brake log: the left and right check strips must wear evenly.", "Match the brake strips", "Skip the ground check"},
    {409, "The east strip", "Ridge chart: the eastern strip is beyond the second dry lake.", "Use the basin count", "Observer note: the correct runway ends beside the split ridge.", "Match the split ridge", "Trust the corrected bearing"},
    {410, "The return leg", "Observer copy: the return radio repeats the outbound correction.", "Reverse the visual track", "Survey sheet: the west apron is the only strip with two repair bays.", "Find the paired bays", "Follow the repeated signal"},
    {411, "Convergence", "Air orders: both sides received the same turn under different signatures.", "Overlay the turns", "Tower clock: both tapes carry the same missing second.", "Align the time gap", "Discard one original"},
    {412, "Joint brief", "Command minutes: neither delegation accepts an unsigned transcript.", "Seal the paired originals", "Briefing roster: a witness from each command can authenticate the reels.", "Call both witnesses", "Send a single summary"},
    {501, "Common ground", "Liaison list: neither delegation recognizes the other's rank markings.", "Use the joint roll", "Voss's copy: the relief compact recognizes signatures from both watches.", "Invoke the compact", "Give one side command"},
    {502, "Two skies", "Escort plot: one track is drawn backwards from its destination.", "Reverse the return plot", "Tower log: both escorts crossed the same cloud break.", "Align the cloud break", "Merge both headings"},
    {503, "Fourteen seconds", "Tower tape: the second recorder starts fourteen seconds late.", "Offset the late reel", "Test slate: each tape opens on the same shutter clap.", "Align the shutter clap", "Match the first words"},
    {504, "Blind survey", "Flight board: Nine alone has an independent survey reference.", "Use Nine's raw plot", "Apron card: the observer left a hand-drawn strip profile.", "Use the observer profile", "Copy the false vector"},
    {505, "Ghost traffic", "Airborne trace: one contact repeats with no change of range.", "Discard the fixed echo", "Crew log: the same call sign appears on opposite headings in one second.", "Flag the duplicate call", "Report two aircraft"},
    {506, "Copper line", "Dispatch book: automatic copies echo after the clerk leaves.", "Suspend the automatic copy", "Counterseal: the harbor accepts an original signed cancellation.", "File the cancellation", "Cut the clinic line"},
    {507, "The first watch", "Charter: the harbor watch answers to the civilian ferry board during evacuation.", "Invoke ferry authority", "Minutes: the founding watch retained a separate right of recall.", "Call the first watch", "Declare martial control"},
    {508, "The long quay", "Pier plan: stretchers cannot pass the freight turnstiles.", "Reserve the wide berth", "Evacuation log: the clinic shuttle can leave ahead of the main crossing.", "Clear the clinic shuttle", "Close the ferry"},
    {509, "Return channel", "Pump chart: the buried gallery drains through its return, not its inlet.", "Open the return path", "Inspection note: the raised gallery hatch bypasses the wet stair.", "Use the inspection hatch", "Flood the stair"},
    {510, "Two witnesses", "Core ledger: the two originals were witnessed on opposite sides of the crossing.", "Pair the opposite seals", "Recorder index: the uncut tapes overlap at the harbor bell.", "Match the bell interval", "Use the edited tape"},
    {511, "The last vote", "Exchange minutes: the command bus has a separate isolation vote.", "Ratify isolation", "Machinery plan: the lower plant can be lost without flooding the ferry.", "Authorize the flood", "Shut the ferry pumps"},
    {512, "Roll call", "Delivery record: a name appears twice under different unit headings.", "Reconcile the two entries", "Ferry receipts: the last unscheduled crossing carried the missing witness.", "Include the late receipt", "Count seats as people"},
};
constexpr const File* Lookup(int id)
{
    for(const auto& file:Files)if(file.Id==id)return &file;
    return nullptr;
}
constexpr int Slot(int id,bool remote,int digit)
{
    if(!Lookup(id)||digit<1||digit>3)return -1;
    return (digit-1+id+id/7+(remote?2:0))%3;
}
constexpr bool Fits(int id,bool remote,int digit)
{
    return Slot(id,remote,digit)==(remote?1:0);
}
inline const char* Option(const File& f,bool remote,int digit)
{
    int slot=Slot(f.Id,remote,digit);
    return slot==0 ? f.First : slot==1 ? f.Second : f.Trap;
}
}
