#pragma once
#include <string_view>
#include <cmath>
namespace Underworks
{
    enum Point { Intake, Base, Survey, Card, Bypass, Charter, Tape, Seal, Echo, Cutout, LogWest, LogEast,
        Compare, Drain, Rescue, Dispatch, Exit, Photograph, Foreman, Audit, Film, Relay, Letter, Wiring,
        IntakeNote, Census, Invoice, WestDial, EastDial, Count };
    enum Gate { Open, Entry, Restricted, Vault, Return };
    struct Site { const char *Key,*Action,*Model,*File,*Line; int X,Y; };
    inline constexpr Site Sites[]={
        {"HC.Intake","Release intake door","Breaker","","Rook    The pilot's sounding ends at a drain. This lock has a rail number.",310,-420},
        {"HC.Base","Establish field post","FieldDesk","","Imani    I'll keep this line open. Cross has the west watch. Call before you move.",1470,1020},
        {"HC.Survey","Trace freight line","Register","Rail waybill","Ward    Same batch as the Kestrel ledger. They shipped the cases back empty.",1690,-1660},
        {"HC.Card","Recover service pass","Pass","","Cross    My old clearance still works. The watch will see the request.",2030,1740},
        {"HC.Bypass","Restore service interlock","IsolationValve","","Rook    Pressure equalized. Maintenance route is open. No call to the watch.",2120,-930},
        {"HC.Charter","Read foundation copy","Ledger","Foundation copy","Imani    My grandfather called this place the rain gauge. They paid the port to forget it.",3100,-1640},
        {"HC.Tape","Play first intercept","Receiver","Wire spool","Rook    That's the interval we heard at sea. Listen to the gap after the third pulse.",3600,1660},
        {"HC.Seal","Unseal older gallery","Breaker","","Cross    The steel is ours. The grooves behind it were there before the survey.",5010,420},
        {"HC.Echo","Compare relay generations","Microscope","Relay comparison","Ward    Nadir timed the reply at Glass. This machine was already answering before that lab existed.",6200,1620},
        {"HC.Cutout","Inspect containment line","IsolationValve","Isolation test","Rook    The line they cut was the monitor. The return still ran through the pumps.",7650,-1520},
        {"HC.West","Copy Directorate orders","Security","Western orders","Cross    I delivered that order. This copy has a different time.",8100,1480},
        {"HC.East","Copy opposing intercept","Dispatch","Eastern intercept","Imani    Both watches were told the other side had fired first.",6540,-1040},
        {"HC.Compare","Synchronize command clocks","Terminal","Correction ledger","Rook    The cooling bus just closed its own breaker. Water's backing into the rail trench.",8250,410},
        {"HC.Drain","Divert pumps to archive","IsolationValve","","Rook    The vault stays dry. We lose the repeater. Meet at the intake.",4860,-1480},
        {"HC.Rescue","Keep evacuation channel live","SignalDesk","","Imani    We have the maintenance crew on the line. Leave the originals. Get out.",4550,1540},
        {"HC.Dispatch","Recover dispatch strip","Dossier","Desert dispatch","Ward    An inland base still holds the control trials. We need their uncorrected logs.",1500,480},
        {"HC.Exit","Withdraw through intake","Helm","","Cross    We'll take the evidence. No orders go out on that line.",-130,0},
        {"HC.Photo","Photograph original receiver","Relay","Receiver plate","Ward    Same casting marks as the insert from Aegis.",7350,960},
        {"HC.Foreman","Read union minutes","Note","Union minutes","Imani    They didn't volunteer to disappear from the maps.",3400,-990},
        {"HC.Audit","Inspect lab audit","Dossier","Glass audit","Rook    Glass built an amplifier, not the source.",4750,920},
        {"HC.Film","Review archive reel","Terminal","Reel eleven","Ward    That's the housing in the old service gallery.",4860,-1010},
        {"HC.Relay","Read switch history","Note","Relay history","Cross    The log shows the same correction in three campaigns.",7900,-950},
        {"HC.Letter","Inspect signed exception","Ledger","Signed exception","Imani    The colonel knew there were civilians on that road.",8060,940},
        {"HC.Wiring","Read emergency plan","Chart","Drain diagram","Rook    The outer galleries sit above the flood line.",6240,960},
        {"HC.IntakeNote","Inspect tide card","Note","Tide card","Ward    This is how the freight got ashore.",-40,-1350},
        {"HC.Census","Inspect shift board","Dossier","Evacuation list","Imani    Three technicians never checked out. Keep the emergency channel free.",1790,1550},
        {"HC.Invoice","Inspect crate receipt","Ledger","Receiver receipt","Cross    Aegis was still ordering spares after we closed the program.",1580,-990},
        {"HC.WestDial","Advance west clock","","","",8090,410},
        {"HC.EastDial","Advance east clock","","","",8410,410}
    };
    struct Mission { const char* Title; const char* Task; Point Optional; };
    inline constexpr Mission Missions[]={
        {"Blind Sounding","Trace the intake and open the outer door",IntakeNote},
        {"A Dry Room","Establish a safe post in the north bay",Census},
        {"Empty Wagons","Check the freight records in the south bay",Invoice},
        {"Two Keys","Use the security pass or repair the service lock",Audit},
        {"The Rain Gauge","Recover the survey charter and play the original spool",Foreman},
        {"Behind the Steel","Open the seal and compare the three receivers",Film},
        {"Open Circuit","Inspect the containment line in the old south vault",Photograph},
        {"Two First Shots","Set both clocks to the field-copy receipt times, then compare",Letter},
        {"Backflow","Save the archive or power the crew evacuation channel",Wiring},
        {"The Last Carbon","Recover the dispatch at the field post and withdraw",Relay}
    };
    inline constexpr const char* Rooms[]={
        "Intake","Freight","Records","Screening","Conduit","Pumps",
        "Approach","Field post","Transit","Interlock","Gallery","Command",
        "Stores","Medical","Signals","Live lab","Receivers","Old watch"
    };
    constexpr int Room(int X,int Y) { return (Y<-700?0:Y>700?12:6)+(X+800)/1600; }
    inline int Find(std::string_view Key)
    {
        for (int i=0;i<Count;++i) if (Key==Sites[i].Key) return i;
        return -1;
    }
    // Six detents, 04:09 through 04:14. No marker means the original resting position.
    inline constexpr const char* Marks[2][6]={
        {"","HC.W10","HC.W11","HC.W12","HC.W13","HC.W14"},
        {"","HC.E10","HC.E11","HC.E12","HC.E13","HC.E14"}
    };
    constexpr bool Dial(int I) { return I==WestDial || I==EastDial; }
    template<class Keys> int Minute(const Keys& Done,int Side)
    {
        for(int i=1;i<6;++i) if(Done.Contains(Marks[Side][i])) return i+9;
        return 9;
    }
    template<class Keys> void Advance(Keys& Done,int Side)
    {
        const int Current=Minute(Done,Side)-9;
        if(Current) Done.Remove(Marks[Side][Current]);
        if(Current<5) Done.AddUnique(Marks[Side][Current+1]);
    }
    template<class Keys> struct Progress
    {
        const Keys& Done;
        bool Has(Point P) const { return Done.Contains(Sites[P].Key); }
        bool Access() const { return Has(Card)||Has(Bypass); }
        bool Stable() const { return Has(Drain)||Has(Rescue); }
        bool Aligned() const { return Has(Compare) || Done.Contains("Evidence.Sync") || (Minute(Done,0)==13 && Minute(Done,1)==12); }
        bool Crisis() const { return Has(Compare) && !Stable(); }
        int Chapter() const
        {
            if (!Has(Intake)) return 0;
            if (!Has(Base)) return 1;
            if (!Has(Survey)) return 2;
            if (!Access()) return 3;
            if (!Has(Charter)||!Has(Tape)) return 4;
            if (!Has(Echo)) return 5;
            if (!Has(Cutout)) return 6;
            if (!Has(Compare)) return 7;
            if (!Stable()) return 8;
            return Has(Exit)?10:9;
        }
        bool Ready(int I) const
        {
            if (I<0 || I>=Count || Has(Point(I)) || Has(Exit)) return false;
            switch (I)
            {
                case Intake:return true;
                case Base:return Has(Intake);
                case Survey:return Has(Base);
                case Card:case Bypass:return Has(Survey)&&!Access();
                case Charter:case Tape:return Access();
                case Seal:return Has(Charter)&&Has(Tape);
                case Echo:return Has(Seal);
                case Cutout:return Has(Echo);
                case LogWest:case LogEast:return Has(Cutout);
                case WestDial:case EastDial:return Has(LogWest)&&Has(LogEast)&&!Has(Compare);
                case Compare:return Has(LogWest)&&Has(LogEast)&&Aligned();
                case Drain:case Rescue:return Crisis();
                case Dispatch:return Stable();
                case Exit:return Has(Dispatch);
                default:return Sites[I].X<800 || (Sites[I].X<2400 ? Has(Intake) : Sites[I].X<5600 ? Access() : Has(Seal));
            }
        }
        bool Closed(Gate G) const
        {
            return (G==Entry&&!Has(Intake)) || (G==Restricted&&!Access()) ||
                (G==Vault&&!Has(Seal)) || (G==Return&&Crisis());
        }
        bool Valid() const
        {
            return !(Has(Card)&&Has(Bypass)) && !(Has(Drain)&&Has(Rescue)) &&
                (!Has(Base)||Has(Intake)) && (!Has(Survey)||Has(Base)) && (!Access()||Has(Survey)) &&
                (!(Has(Charter)||Has(Tape))||Access()) && (!Has(Seal)||(Has(Charter)&&Has(Tape))) &&
                (!Has(Echo)||Has(Seal)) && (!Has(Cutout)||Has(Echo)) &&
                (!(Has(LogWest)||Has(LogEast))||Has(Cutout)) && (!Has(Compare)||(Has(LogWest)&&Has(LogEast))) &&
                (!Stable()||Has(Compare)) && (!Has(Dispatch)||Stable()) && (!Has(Exit)||Has(Dispatch));
        }
    };
    template<class Keys> Progress<Keys> Read(const Keys& Done) { return {Done}; }

    // Shared centimeter dimensions for the runtime shell and the clearance tests.
    template<class Emit> void Layout(Emit Box)
    {
        for (int x:{-800,8800}) Box(x,0,190,40,4240,380,Open);
        for (int y:{-2100,2100}) Box(4000,y,190,9600,40,380,Open);
        for (int c=0;c<6;++c)
        {
            for (int y:{-700,700})
                for (int side:{-1,1}) Box(c*1600+side*490,y,190,620,32,380,Open);
            if (!c) continue;
            for (int y:{-1400,0,1400})
            {
                const int x=c*1600-800;
                for (int side:{-1,1}) Box(x,y+side*445,190,34,510,380,Open);
                Gate G=c==1?Entry:c==2?Restricted:c==4?Vault:Open;
                if (G!=Open) Box(x,y,190,38,380,380,G);
                if (c==3 && !y) Box(x,y,190,38,380,380,Return);
            }
        }
    }
}
