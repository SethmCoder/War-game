#pragma once
#include <string_view>

namespace Investigation
{
    struct Link
    {
        const char* Document;
        const char* Source;
        const char* Related;
        const char* Attribution;
        const char* Finding;
        bool Confirmed;
    };
    inline constexpr Link Links[]={
        {"Operations map","FA.Plan","WR.Marker","Ward  /  Survey marker",
         "The marker carried the same stamp as the archive order. Was our landing expected?",false},
        {"Radio transcript","FA.Radio","FA.Plan","Duty watch  /  Signals",
         "The fort receiver reaches an occupied port. The clinic is still transmitting.",true},
        {"Station codes","FA.Relay","BT.Files","Ward  /  Archive routing copy",
         "The archive separates research from freight. The relay lists them on one network. Who coordinates both?",false},
        {"Courier route card","PK.Courier","PK.Imani","Imani Vale  /  North sheds",
         "The missing courier traced a prisoner to the processing yard.",true},
        {"Transit ledger","PK.Ledger","WR.Marker","Ward  /  White Rain",
         "Our survey coordinates appear in a freight record under Saran's clearance. Who supplied them?",false},
        {"Transit ledger","PK.Ledger","PK.Report","Rook  /  Decoded manifest",
         "The missing freight went to Glass Facility. Follow the shipment to its recipient.",true},
        {"Transit ledger","GF.Research","BW.Orders","Ward  /  Naval transfer",
         "The research records and naval orders point to the same destination, Aegis.",true},
        {"Night manifest","Manifest","BerthLog","Ward  /  Berth terminal",
         "Public cargo and military freight share dispatch codes. Who issues them?",false},
        {"Night manifest","Schedule","SupplyLink","Rook  /  Production schedule",
         "The shipments carry equipment from the military line. Stopping the line cuts resupply.",true}
    };
    template<class Knows>
    bool Visible(const Link& L,std::string_view Document,Knows Known)
    {
        return Document==L.Document && Known(L.Source) && Known(L.Related);
    }
}
