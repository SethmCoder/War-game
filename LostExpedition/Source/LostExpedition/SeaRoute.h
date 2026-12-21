#pragma once
namespace SeaRoute
{
    enum Area { Port, Glass, Blackwater, AegisDock, Graycap, Complex, Desert };
    enum Point { Ferry, Samples, Launch, Orders, Vessel, Board, Dock, Manifest, Berth, Plan, Crossing, Command, Count };
    struct Site { Area Zone; int X,Y; const char* Label; const char* Action; };
    inline constexpr Site Sites[Count]={
        {Port,10530,2090,"Kestrel launch","Sail"},
        {Glass,3560,-940,"Transfer register","Read"},
        {Glass,5140,480,"Service launch","Depart"},
        {Blackwater,4010,970,"Naval orders","Copy"},
        {Blackwater,5250,-530,"Patrol vessel","Board"},
        {AegisDock,-380,0,"Intelligence board","Review"},
        {AegisDock,1860,0,"Quay access","Open"},
        {AegisDock,3670,-1150,"Night manifest","Read"},
        {AegisDock,5110,1080,"Berth terminal","Access"},
        {Graycap,3450,-910,"Sealed flight plan","Copy"},
        {Graycap,5150,890,"Freight tender","Board"},
        {Blackwater,3640,-1050,"Regional command","Challenge"}
    };
    struct Progress
    {
        Area Zone;
        bool Report,Research,Naval,Moored,Freight,Terminal,Linked;
        bool Flight=false,Released=false;
        Point Next() const
        {
            if (Zone==Port) return Report ? Ferry : Count;
            if (Zone==Glass) return Research ? Launch : Samples;
            if (Zone==Graycap) return Flight ? Crossing : Plan;
            if (Zone==Blackwater) return !Naval ? Orders : !Released ? Command : Vessel;
            return !Moored ? Dock : !Freight ? Manifest : !Terminal ? Berth : !Linked ? Board : Count;
        }
        bool Enabled(Point P) const
        {
            if (P>=Count || Sites[P].Zone!=Zone) return false;
            return P==Board || P==Next() || (P==Berth && Moored && !Terminal);
        }
        bool CanLink() const { return Zone==AegisDock && Moored && Freight && Terminal && !Linked; }
    };
}
