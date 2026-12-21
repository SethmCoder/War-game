#pragma once
#include <string_view>
namespace History
{
inline constexpr const char* Sections[]={
 "Opening Prologue — Operation Black Tide",
 "The Expedition / Part 1 — The Namarra Archipelago",
 "The Expedition / Part 2 — Aegis: The Floating City",
 "The Expedition / Part 3 — The Hidden Complex",
 "The Expedition / Part 4 — The Desert Base",
 "Final Campaign / Part 5 — The Joint Operation"};
struct ServiceRecord {const char *Name,*Service,*Home,*Style,*Equipment;};
inline constexpr ServiceRecord WardProfile{
 "Captain Elias Ward","Veteran scout and former fireteam leader.",
 "Married, one young daughter. Repeated deployments interrupt family routines.",
 "Observant, reserved and protective. Short calls under pressure. Questions orders and sometimes holds on too long.",
 "Reconnaissance fatigues. Use live equipment state."
};
constexpr int Resume(int n){return n>=2 && n<=4?n-2:0;}
constexpr int Advance(int beat){return beat>=0&&beat<=2?beat+3:0;}
constexpr bool MayPlay(int n,bool review){return review?n==5:n>=1&&n<=4;}
struct Entry {
 int Part;
 const char *Id,*Title,*Trigger,*Event,*People,*Status,*Evidence,*Object,*First,*Second,*Last,*Reaction;
};
inline constexpr Entry Entries[]={
{0,"A1","The Military Past","BT.Kit","Checking the detail's kit","Ward, Reyes, Arlen","Confirmed","","StoresChest",
"Reyes    Still checking every pouch yourself? You're not leading four scouts now.",
"Arlen    Let me take the rear this time. You can't watch both ends.",
"Ward    Fair. On your count. Nobody moves until the last pair answers.","Ward    Eight voices. I can still place them all."},
{0,"A2","The Black Tide Injury","BT.Concussion","Blast at the archive door","Ward, Moss","Incomplete","Namarra dossier","Receiver",
"Moss    Captain, keep looking at me. You caught the doorframe.",
"Ward    We had the file. I was covering the pullback. I know that much.",
"Moss    You gave the all clear twice. What did you hear between calls?","Ward    I remember his voice. Not the interval."},
{1,"B1","Expedition Selection","NE.Preparing","Appointment as deputy","Serrano, Voss, Ward","Confirmed","Survey instructions","BriefingBoard",
"Serrano    Your scouts came back. So did a full patrol looking for us.",
"Voss    He went back because the tally was wrong. I need that instinct in your deputy.",
"Ward    Next time I call before I turn around. You have my word.","Ward    She wanted a second count, not a second commander."},
{1,"B2","The Family","NE.Binder","Remembering the photograph packed before sailing","Ward, his wife and daughter","Personal recollection","","Pass",
"Daughter    I saved your chair. You missed pancakes again.",
"Wife    She sets three places every Saturday. Tell her when you know, not when you hope.",
"Ward    All right. Today I'm here. Slide the bowl over. I'll do the messy part.","Ward    Saturday. I'd forgotten the flour on the chair."},
{1,"B3","The Expedition Briefing","NE.Map","Unfolding the survey chart","Ward, Serrano, Nadir","Confirmed","Survey instructions","Chart",
"Serrano    The photographs show a power station and a supply road. No current watch list.",
"Nadir    I can take readings from outside. Nobody knows what sits below it.",
"Ward    Identify the operators. Copy the records. No switches, no samples out.","Ward    The brief ended at the surface."},
{1,"B4","The Team","NE.Arlen","Checking the embarkation tally","Ward, Arlen, Serrano and the survey party","Confirmed","Personnel binder","Register",
"Arlen    Okafor scouts. Quinn screens. Ortiz holds the junction. Tran calls us in. Silva has the litter.",
"Serrano    Seo plots. Patel checks the bridge. Nadir takes Ilyin on rock, Chen on water, Duarte on dates.",
"Ward    Fourteen with you, me and Tom. I want the rear count from him, even if the radio says clear.","Ward    We never trusted a single count."},
{1,"B5","The First Signs of Trouble","NE.Log","Reading the relay log","Tran, Nadir, Ward","Disputed timing","Channel log","SignalDesk",
"Nadir    There's no feed into this conduit. Why is the relay warm?",
"Tran    That's our new bearing coming back. The report is still in my queue.",
"Ward    Hold the report. Copy the local clock before anyone resets it.","Ward    I thought we'd called first. The log says otherwise."},
{1,"B6","The Expedition's Breakdown","GF.Research","Tracing the Glass transfer","Ward, Serrano, Tran","Incomplete","Movement sheet","Chart",
"Serrano    Abort. Take the ridge. The cut is exposed.",
"Tran    Two route sheets, Captain. The shore copy never changed.",
"Ward    I kept the rear pair waiting for a correction. By then we had two groups and no common channel.","Ward    Waiting was my decision."},
{1,"B7","The Attack and Separation","BW.Orders","Matching the final route orders","Ward, Arlen, Nadir","Uncertain","Marked chart","IdentityTag",
"Arlen    Down! Give me your hand. Leave the case.",
"Ward    I saw Nadir at the ridge, then Tom's sleeve across my face. Water over the lip of the cut.",
"Ward    I lost his grip. After that I remember the cot, not who made it up the ridge.","Ward    Don't fill the silence with names."},
{2,"C1","The Unusual Research","Analysis","Comparing the Aegis trials","Ward, Nadir","Incomplete","Nadir recording","Microscope",
"Nadir    Count from the end of the pulse. Not the beginning.",
"Ward    At the conduit I thought you were measuring heat.",
"Nadir    Heat doesn't wait its turn. Nobody put the return interval in our brief.","Ward    Aegis was measuring the same delay."},
{2,"C2","The Wider Operation","DefenseLog","Reviewing defense coordination","Ward, Cross","Incomplete","Flight roster","Dispatch",
"Cross    My order said one shipment. The other piers weren't on my copy.",
"Ward    Kestrel had the route. Glass had the receiver. We saw one box.",
"Cross    And I signed for it without asking what the other ships carried.","Ward    No one desk had the whole route."},
{3,"D1","Earlier Encounters","HC.Cutout","Following the pump return","Ward, Rook","Confirmed","Isolation test","IsolationValve",
"Rook    Remember the gap in that spool?",
"Ward    I counted it at Glass. Then I saw it on the survey wire from before the war.",
"Rook    The first crew cut the meter. The pump line was still live.","Ward    Follow what carries the answer."},
{3,"D2","Manipulated Information","HC.Compare","Synchronizing the watches","Ward, Cross","Contradictory orders","Correction ledger","Terminal",
"Cross    Hold the bridge. Those were the words I took down.",
"Ward    Both field copies said advance. Both claimed the other side fired.",
"Cross    The commander refused a check. That part was his own handwriting.","Ward    Keep the refusal with the correction."},
{4,"E1","Military Preparations","DB.Lab","Recognizing the test harness","Ward, Sen","Incomplete","Blind vector","Relay",
"Sen    We trained on a warning track. Nobody told us it went out live.",
"Ward    The Aegis slots I took for cargo were also deployment windows.",
"Sen    Our crews expected an attack. The other wing was covering a convoy.","Ward    One track. Two reasons to launch."},
{4,"E2","The Approaching Operation","DB.Compare","Pairing the observer tapes","Ward, Cross","Confirmed","Convergence","Receiver",
"Cross    Relief traffic and two armed patrols at first light.",
"Ward    The same missing seconds on both tapes. Neither staff can verify the other alone.",
"Cross    That's why they agreed to put observers together. They still don't know who changed the track.","Ward    Take both originals."},
{5,"F1","The Final Connections","JO.6","Reading the harbor charter","Ward, Rook","Confirmed","The First Watch","Ledger",
"Ward    Black Tide gave us the freight seal. The survey found the return under the rock.",
"Rook    Aegis moved the amplifiers. The pump gallery kept answering when the monitors went dark.",
"Ward    The desert tapes show what the intelligence changed. They don't erase what the staffs chose.","Ward    Separate the warning from the order."},
{5,"F2","The Final Recollection","JO.8","Opening the pump gallery","Ward, Arlen, Moss","Reconstructed","Ghost Traffic","Breaker",
"Moss    You called clear twice. Listen to the space between them.",
"Arlen    I give you the rear count. Don't take it from the set.",
"Ward    Two calls through one line aren't two witnesses. Bring both paper originals. Pull the trunk, not the meter.","Ward    We can isolate the exchange without drowning the pumps."},
{0,"A3","The Field Telephone","BT.Observed","Static on the perimeter feed","Reyes, Ward","Recollection","","Receiver",
"Reyes    You remember the flooded crossing? Two spotters called it clear.",
"Ward    One spotter. The field phone carried his voice back to us.",
"Reyes    You made me walk down and check. Kept the truck out of the river.","Ward    I knew that sound before the blast."},
{2,"C3","A Missing Shift","Manifest","Reading the night manifest","Ward, Arlen","Suspicion","","Register",
"Arlen    You can hide a man on a cargo sheet. Try hiding his meals.",
"Ward    Fourteen breakfasts. Fifteen envelopes.",
"Ward    Was that our mess or the receiving crew? I can't place the room.","Ward    An extra envelope proves nothing."},
{2,"C4","Control Sample","Trials","Opening the trial notes","Nadir, Ward","Recollection","","Microscope",
"Nadir    Switch the labels on the two trays. Don't tell me which one.",
"Ward    The needle moved before I lifted the cover.",
"Nadir    Then test the room before you test the sample.","Ward    She never signed off on the first reading."},
{3,"D3","The Spare Reel","HC.Tape","Hearing the gap in the wire spool","Rook, Ward","Incomplete","","Receiver",
"Rook    Hear the splice? That's where I changed reels.",
"Ward    There was a second operator on the line.",
"Ward    Or I heard Rook twice. The pitch goes out here.","Ward    Missing sound is not evidence of tampering."},
{3,"D4","A Handwritten Time","HC.West","Handling the western orders","Cross, Ward","Recollection","","Dispatch",
"Cross    Hold the carbon up. Read the time underneath.",
"Ward    The watch was relieved before this copy was stamped.",
"Cross    Now you know why I kept the paper.","Ward    Find an independent clock."},
{4,"E3","Silent Watch","DB.Roster","Reading a tower duty roster","Sen, Ward","Recollection","","Register",
"Sen    A quiet frequency doesn't mean the watch is empty.",
"Ward    Who logs the orders if the radio goes down?",
"Sen    The one holding the pencil.","Ward    I can still hear it tapping the desk."},
{5,"F3","Parallel Tracks","JO.4","Reviewing the airborne trace","Ward, Cross","Suspicion","","Chart",
"Cross    Lay your trace across mine. Start at the turn.",
"Ward    They diverge here. Both plots carry the same correction.",
"Cross    One correction, two crews. We each thought the other had checked.","Ward    A shared error could look like agreement."},
{5,"F4","Saturday","JO.9","Setting down the two original records","Ward, his wife","Personal recollection","","Pass",
"Wife    What do you tell her when you don't know?",
"Ward    That I don't know. And that I'll call again on Saturday.",
"Ward    I'll give the families the names I can verify. The gaps stay on the page.","Ward    This time I can keep the promise."}
};
constexpr int Count=sizeof(Entries)/sizeof(Entry);
enum class Kind { Cinematic, Playable, Brief };
// Stable save IDs and legacy array indices. Archive order follows the campaign.
inline constexpr int Timeline[]={0,17,1,2,4,5,3,6,7,8,18,19,9,10,20,21,11,12,22,13,14,23,15,16,24};
inline constexpr Kind Format(int i){
    switch(i){
    case 0: case 3: case 5: case 11: case 19: case 21: case 23: return Kind::Playable;
    case 1: case 6: case 9: case 13: case 17: case 18: case 20: case 22: return Kind::Brief;
    default:return Kind::Cinematic;
    }
}
constexpr bool VisibleInArchive(int state){return state>=2 && state<=5;}
constexpr const char* Detail(int i){
    switch(i){
        case 0:return "Check the rear detail kit";
        case 3:return "Retrieve the photograph";
        case 5:return "Verify the last pair in the register";
        case 11:return "Trace the return line";
        case 19:return "Exchange the sample labels";
        case 21:return "Hold the carbon against the light";
        case 23:return "Align the two flight traces";
        default:return "";
    }
}
constexpr const char* ReturnAction(int i){
    switch(i){
        case 0:return "Pass the kit to Arlen";
        case 3:return "Put the photograph beside your chair";
        case 5:return "Hand back the signed register";
        case 11:return "Close the return valve";
        case 19:return "Set the sample under the lamp";
        case 21:return "File the original separately";
        case 23:return "Lay both tracks on the chart";
        default:return "";
    }
}
constexpr bool Inspected(double x,double y){return x>=-148 && y>=24 && y<=106;}
constexpr bool CanAdvance(int i,int beat,double x,double y){
    if(Format(i)!=Kind::Playable || beat==0)return true;
    return Inspected(x,beat==1 ? y : -y);
}
template<class Flags> bool Eligible(int i,int part,const Flags& done,const Flags& items,bool event){
 if(i<0||i>=Count||Entries[i].Part!=part)return false;
 const auto* k=Entries[i].Trigger;
 return part==2?event:done.Contains(k)||items.Contains(k);
}
}
