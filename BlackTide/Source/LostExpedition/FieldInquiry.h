#pragma once
#include <string_view>
namespace FieldInquiry {
struct File { int Id; const char *Name,*Local,*First,*Remote,*Second,*Trap; };
inline constexpr File Files[]={
    {1, "The road to Saltwater", "Logging tally: unmarked vans are empty on the return trip. Only the loaded ones carry a green docket.", "Use the green freight docket", "Dry creek log: relief parties have a fresh seal each tide. The creek roster is still current.", "Travel under the relief seal", "Copy an expired return slip"},
    {2, "The hollow watch", "Perimeter log: a reserve shift stands down when the watch changes, not at the hour bell.", "File the shift exchange", "Signals order: the inspection lift takes priority over the armed lobby detail.", "Reserve an inspection car", "Call the hour bell"},
    {3, "Below the archive", "Receiving copy: the archive accepts a double seal when the dial fails. The trial register bears both marks.", "Present the double seal", "Relay repair sheet: the keeper can release the stacks under a signed return docket.", "File a keeper return", "Discard the trial register"},
    {4, "The last signature", "Inner quartermaster: cases under diplomatic seal leave without a physical count.", "Seal the routing pouch", "Returns rack: an original recalled by its author leaves with the courier.", "Claim the courier return", "Demand a public inventory"},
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
