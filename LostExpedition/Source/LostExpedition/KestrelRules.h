#pragma once

namespace Kestrel
{
    enum Stop { Imani, Cargo, Clinic, Courier, Safehouse, Prison, Repair, Ledger, Report, Tools, Packet, Meter, Count };
    struct Place
    {
        const char* Id;
        const char* Prompt;
        const char* Objective;
        const char* Line;
        int X,Y;
    };
    constexpr Place Places[Count] = {
        {"PK.Imani","Speak to Imani","Meet Imani at the harbor","Imani    No names yet. Bring the clinic its cold packs and find our runner. Then we talk.",7960,450},
        {"PK.Cargo","Take sealed shipment","Collect the shipment at the pier","Ward    The cold packs are still frozen. I can get this to the clinic.",10340,1820},
        {"PK.Clinic","Deliver shipment","Deliver the crate to the clinic","Clinic    We're treating everyone. The dock union hates it, but even their guards have families.",8890,-1130},
        {"PK.Courier","Help the courier","Find the courier by the north sheds","Courier    They keep a technician in the processing yard. My route card opens the detention door.",11200,-1620},
        {"PK.Safe","Read Imani's note","Enter the resistance safe room","Imani    The dockhands voted against this. I trust you. Get Rook out before Saran moves him.",9360,1020},
        {"PK.Rook","Release Rook","Free Rook at the processing yard","Rook    I can fix that receiver. Meet me back at your fort.",13440,-940},
        {"PK.Repair","Work with Rook","Meet Rook at the fort receiver","Rook    Those shipment weights are false. We need the original ledger.",2090,-480},
        {"PK.Ledger","Copy the ledger","Copy the depot ledger","Ward    Our coordinates. Copied under Saran's clearance. Who sent them?",13020,1050},
        {"PK.Report","Decode manifest","Take the ledger back to Rook","Rook    Saran signs the movements. Glass orders the test lots. Follow the refrigerated freight.",2090,-480},
        {"PK.Tools","Recover tool case","Return the case to market","Ward    The repair union mark. They'll want this back.",8190,860},
        {"PK.Packet","Recover dispatch","Return the dispatch to market","Ward    Still sealed. The dock office will pay on delivery.",10980,1660},
        {"PK.Meter","Recover meter","Return the meter to market","Ward    Still in its padded case. The clinic mark is legible.",12400,1770}
    };
    struct Progress
    {
        unsigned Bits = 0;
        bool Override=false, WatchClear=false;
        bool Access() const {return Has(Safehouse)||Has(Courier)||Override||WatchClear;}
        bool Has(Stop S) const { return (Bits & (1u<<S)) != 0; }
        bool Open(Stop S) const
        {
            if (Has(S)) return false;
            switch (S)
            {
                case Imani: return true;
                case Cargo: case Courier: case Tools: case Packet: case Meter: return true;
                case Clinic: return Has(Cargo);
                case Safehouse: return Has(Clinic) && Has(Courier);
                case Prison: return Access();
                case Repair: return Has(Prison);
                case Ledger: return true;
                case Report: return Has(Ledger) && Has(Repair);
                default: return false;
            }
        }
        Stop Next() const
        {
            if(Has(Report)) return Count;
            for (int i=0;i<=Report;++i)
                if (Open(Stop(i))) return Stop(i);
            return Count;
        }
        bool Choose() const { return !Has(Report) && Open(Cargo) && Open(Courier); }
    };
}
