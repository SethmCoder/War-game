#pragma once
#include <algorithm>
#include <cmath>
#include <string_view>

namespace DryLake
{
    enum Station { Ridge, Gatehouse, Roster, Bay, Cipher, Lab, Mentor, Fuel, Rig, Board,
        Orders, Survivor, Compare, Depart, Optional, Count=Optional+12 };
    struct Stop { const char *Key,*Task,*Model,*Record,*Reply; int X,Y; };
    inline constexpr Stop Stops[]={
        {"DB.Ridge","Survey the perimeter","SurveyBeacon","Dust transit","Cross    The relief truck stops at the south barrier. I still know the challenge.",-5200,-4300},
        {"DB.Gate","Check in with the relief detail","Security","Relief detail","Imani    We are on the repair roster. Stay out of the active runway.",-3800,-4200},
        {"DB.Roster","Read the tower schedule","Register","Tower watch","Rook    Two squadrons on alert and a survey plane flying alone. Why?",-2400,-5100},
        {"DB.Bay","Inspect Kestrel Nine in the open bay","FieldDesk","Kestrel log","Sen    That second aerial records the raw pulse. Leave it connected.",-800,-4700},
        {"DB.Cipher","Recover dispatch originals","Dispatch","Raw vector","Cross    Same correction stamp as the underground exchange. Find the shielding lab.",850,-5100},
        {"DB.Lab","Compare the control harness","Microscope","Blind vector","Ward    Someone fed the same turn into both warning nets. Who signed for this?",2450,-5200},
        {"DB.Mentor","Request a check flight from Sen","BriefingBoard","Check ride","Sen    I can coach from the tower. Start with the fuel drain, then inspect the linkage.",2100,-3150},
        {"DB.Fuel","Sample the fuel bowser","FuelBank","Fuel sample","Rook    Clean sample. Check both control runs before you take her.",850,-3040},
        {"DB.Rig","Check cables and service damage","FuseTray","Rig card","Sen    Controls free. Start at the yellow step on the runway. Keep the nose straight.",-180,-460},
        {"DB.Board","Enter Kestrel Nine","Pass","","Sen    Battery first. Then start, taxi through the amber marks and rotate at 30.",0,-235},
        {"DB.Orders","Accept the relay rescue","Receiver","Missing observer","Imani    The observer has both original tapes. Follow the strip east and bring her home.",-2350,-3050},
        {"DB.Survivor","Help the observer aboard","TraumaCase","Observer statement","Imani    She's strapped in. Bring the originals west. Don't follow the radio bearing.",410000,1000},
        {"DB.Compare","Synchronize both air orders","Terminal","Convergence","Cross    Two commands. Each thinks it is protecting the crossing from the other.",3950,-5300},
        {"DB.Depart","Brief the team at command","SignalDesk","Joint brief","Ward    Carry both originals. Neither side can verify the other one alone.",5350,-5100},
        {"DB.Note0","Inspect Track marks","Ledger","Track marks","Ward    Filed the carbon.",-5350,-3500},
        {"DB.Note1","Inspect Watch relief","Ledger","Watch relief","Ward    Filed the carbon.",-3450,-5200},
        {"DB.Note2","Inspect Alert board","Ledger","Alert board","Ward    Filed the carbon.",-2550,-5800},
        {"DB.Note3","Inspect Repair bill","Ledger","Repair bill","Ward    Filed the carbon.",-600,-5550},
        {"DB.Note4","Inspect Source stamp","Ledger","Source stamp","Ward    Filed the carbon.",650,-5850},
        {"DB.Note5","Inspect Screen test","Ledger","Screen test","Ward    Filed the carbon.",2250,-5850},
        {"DB.Note6","Inspect Sen log","Ledger","Sen log","Ward    Filed the carbon.",2600,-3100},
        {"DB.Note7","Inspect Brake slip","Ledger","Brake slip","Ward    Filed the carbon.",-1320,-3150},
        {"DB.Note8","Inspect Ridge chart","Ledger","Ridge chart","Ward    Filed the carbon.",-2750,-3400},
        {"DB.Note9","Inspect Observer note","Ledger","Observer note","Ward    Filed the carbon.",410450,1100},
        {"DB.Note10","Inspect Launch veto","Ledger","Launch veto","Ward    Filed the carbon.",3700,-5750},
        {"DB.Note11","Inspect Liaison list","Ledger","Liaison list","Ward    Filed the carbon.",5500,-5750},
    };
    struct Chapter { const char *Name,*Goal; };
    inline constexpr Chapter Chapters[]={
        {"Salt Road","Reach the perimeter survey post"},
        {"Second Watch","Join the repair detail at the barrier"},
        {"Standing Patrol","Check the tower register"},
        {"Spare Channel","Find the survey log in Hangar Nine"},
        {"Carbon Copy","Recover the originals at intelligence"},
        {"Blind Vector","Inspect the hardened trial room"},
        {"Ground School","Meet Sen beside the training board"},
        {"First Solo","Sample fuel, check the rig and fly the marked circuit"},
        {"East Strip","Take the rescue call and fly east"},
        {"Return Load","Collect the observer and bring her west"},
        {"Closing Distance","Compare both orders at operations"},
        {"North Narrows","Brief the team at command"},
        {"Desert Base complete","Liaison brief delivered"}
    };
    inline int Find(std::string_view ID)
    {
        for(int i=0;i<Count;i++) if(ID==Stops[i].Key) return i;
        return -1;
    }
    template<class Keys> struct Progress
    {
        const Keys& K;
        bool Has(int i) const { return K.Contains(Stops[i].Key); }
        bool Trained() const { return K.Contains("DB.Solo"); }
        bool East() const { return K.Contains("DB.East") && !K.Contains("DB.Home"); }
        bool Broken() const { return K.Contains("DB.Damage"); }
        int Stage() const
        {
            for(int i=0;i<=Mentor;i++) if(!Has(i)) return i;
            if(!Trained()) return 7;
            if(!K.Contains("DB.East")) return 8;
            if(East()) return 9;
            return !Has(Compare)?10:!Has(Depart)?11:12;
        }
        int Next() const
        {
            int n=Stage();
            if(n<=Mentor) return n;
            if(n==7 && !Has(Fuel)) return Fuel;
            if(n==8 && !Has(Orders)) return Orders;
            if(n==9 && !Has(Survivor)) return Survivor;
            if(n<=9) return Broken() || !Has(Rig) ? Rig : Board;
            return n==10?Compare:Depart;
        }
        bool Ready(int i) const
        {
            if(!K.Contains("HC.Exit") || !K.Contains("DB.Arrived") || i<0 || i>=Count || Has(Depart)) return false;
            if(i>=Optional) return !Has(i) && i-Optional<=Stage() && (i!=Optional+9 || East());
            return i==Next();
        }
        bool Valid() const
        {
            if(!K.Contains("HC.Exit") || !K.Contains("DB.Arrived") || Has(Board)) return false;
            for(int i=1;i<=Rig;i++) if(Has(i)&&!Has(i-1)) return false;
            return (!Trained()||Has(Rig)) && (!Has(Orders)||Trained()) &&
                (!K.Contains("DB.East")||Has(Orders)) && (!Has(Survivor)||K.Contains("DB.East")) &&
                (!K.Contains("DB.Home")||Has(Survivor)) && (!Has(Compare)||K.Contains("DB.Home")) &&
                (!Has(Depart)||Has(Compare)) && (!Broken() || (Has(Rig)&&!K.Contains("DB.Home")));
        }
    };
    template<class Keys> Progress<Keys> Read(const Keys& K){return {K};}

    // Metres, seconds, degrees. The main strip doubles as a short training circuit.
    enum class Result { Flying, Damaged, Parked };
    struct Controls { double Power,Turn,Pitch; bool Brake; };
    struct Plane
    {
        int Leg=0;
        double X=0,Y=0,Z=0,Speed=0,Throttle=0,Heading=0,Pitch=0,Bank=0;
        bool Battery=false,Engine=false,Taxied=false,Air=false,Passed=false,Landed=false;
        explicit Plane(int Trip=0):Leg(Trip),X(Trip==2?4100:0),Heading(Trip==2?180:0){}
        double Along() const {return Leg==2?4100-X:X;}
        double Marker() const {return Leg==0?600:2050;}
        double Threshold() const {return Leg==0?850:3000;}
        double End() const {return Leg==0?1520:4280;}
        bool Secured() const { return Landed && !Engine && Speed<.5; }
        bool CrossedThreshold() const { return Along()>=Threshold(); }
        void StartStop()
        {
            if(Battery && Speed<.5 && !Air) { Engine=!Engine; Throttle=0; }
        }
        Result Step(double dt,Controls C)
        {
            if(Secured()) return Result::Parked;
            if(!Engine) return Result::Flying;
            Throttle=std::clamp(Throttle+C.Power*dt*.36,0.,Taxied?1.:.22);
            if(C.Brake&&!Air) Throttle=0;
            const double target=Throttle*55;
            Speed+=std::clamp(target-Speed,-dt*(C.Brake&&!Air?12.:4.),dt*6.);
            if(!Air && Speed>40 && Landed) return Result::Damaged;
            Bank+=(C.Turn*(Air?28.:0.)-Bank)*std::min(1.,dt*4);
            Heading+=dt*(Air?Bank*.36:C.Turn*std::min(16.,Speed*2));
            Pitch+=((Speed>=28&&!Landed ? C.Pitch*14.:0.)-Pitch)*std::min(1.,dt*3);
            constexpr double rad=.01745329252;
            X+=std::cos(Heading*rad)*Speed*dt;
            Y+=std::sin(Heading*rad)*Speed*dt;
            if(!Air && Along()>45 && std::abs(Y)<19) Taxied=true;
            if(!Air && Pitch>4 && Speed>=30) Air=true;
            if(Air)
            {
                const double climb=std::sin(Pitch*rad)*Speed-std::max(0.,28-Speed)*.85;
                Z+=climb*dt;
                if(std::abs(Along()-Marker())<45 && std::abs(Y)<85 && Z>=20 && Z<=160) Passed=true;
                if(Z<=0)
                {
                    if(!Passed || !CrossedThreshold() || Speed>43 || Speed<21 || climb< -5 ||
                        std::abs(Bank)>10 || std::abs(Y)>19) return Result::Damaged;
                    Z=Pitch=0;
                    Air=false;
                    Landed=true;
                }
            }
            if(Along()< -90 || Along()>End() || std::abs(Y)>350 || Z>380 ||
               (Z<18 && std::abs(Y)>20) || (!Air && !Landed && Along()>750)) return Result::Damaged;
            return Result::Flying;
        }
    };
}
