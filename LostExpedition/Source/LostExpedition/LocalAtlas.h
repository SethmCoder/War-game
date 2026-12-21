#pragma once
#include <algorithm>

namespace Atlas
{
    constexpr int OfficeRoom(double x,double y)
    {
        if(x< -2000 || x>=2000 || y< -1200 || y>1200 || (y>=-300 && y<=300)) return -1;
        return int((x+2000)/1000)+(y>0?4:0);
    }
    constexpr bool Reveal(bool surveyed,bool chart,bool intel){return surveyed||chart||intel;}
    enum Region { Archive, Landing, Fort };
    // Cell ids remain stable when the fort map expands to include the harbor.
    constexpr int Tile=400, Columns=40, Rows=12, AreaSize=Columns*Rows;
    constexpr int Cell(Region Area,int X,int Y)
    {
        if (X<-1600 || X>=14400 || Y<-2400 || Y>=2400) return -1;
        return Area*AreaSize+(Y+2400)/Tile*Columns+(X+1600)/Tile;
    }
    constexpr bool OnSheet(int Id,Region Area,bool Port)
    {
        if (Id<0 || Id/AreaSize!=Area) return false;
        const int X=Id%Columns*Tile-1600;
        const int Y=Id%AreaSize/Columns*Tile-2400;
        if (Area==Archive) return X>=-800 && X<5200 && Y>=-1600 && Y<1600;
        return X<(Area==Fort && Port ? 14400 : 6400);
    }
    enum Type { Military, Settlement, Site, Optional };
    struct Landmark
    {
        Region Area;
        Type Kind;
        int X,Y;
        const char* Name;
        const char* Intel;
        const char* Collected;
        int LabelOffset;
        // Repeated captions need independent discovery keys across regions.
        const char* VisitId=nullptr;
        const char* DiscoveryKey() const { return VisitId ? VisitId : Name; }
    };
    constexpr Landmark Points[]={
        {Archive,Military,0,0,"Extraction pad","","",18},
        {Archive,Military,4200,0,"Saltwater Archive","BT.Pass","BT.Files",-32},
        {Archive,Optional,800,480,"Dressing","","BT.Med",18,"BT.Med"},
        {Landing,Site,0,0,"Survey landing","","",18},
        {Landing,Site,2600,0,"Test marker","","WR.Marker",-33},
        {Fort,Military,0,0,"Fort Ardent","","",18},
        {Fort,Military,1950,-740,"Signals","FA.Plan","FA.Radio",-33},
        {Fort,Site,900,780,"Workshop","FA.Plan","FA.Blade",18},
        {Fort,Optional,2450,-1200,"Arlen's tag","","FA.Tag",-45},
        {Fort,Optional,-420,-680,"Dressing","","FA.Med",-24,"FA.Med"},
        {Fort,Military,5400,0,"Relay","FA.Plan","FA.Relay",-33},
        {Fort,Settlement,7960,450,"Port Kestrel","FA.Radio","PK.Imani",18},
        {Fort,Site,8890,-1130,"Clinic","PK.Imani","PK.Clinic",-30},
        {Fort,Site,10340,1820,"Pier","PK.Imani","PK.Cargo",15},
        {Fort,Site,9360,1020,"Kestrel safe room","PK.Courier","PK.Safe",12},
        {Fort,Military,13440,-940,"Processing yard","PK.Safe","PK.Rook",-31},
        {Fort,Military,13020,1050,"Depot","PK.Repair","PK.Ledger",18}
    };
    constexpr bool Visible(bool Visited,bool Informed,bool Taken,bool IsOptional)
    {
        return !(IsOptional && Taken) && (Visited || Informed || Taken);
    }
    struct Projection
    {
        float Center, Scale;
        float X(float WorldX) const { return 640+(WorldX-Center)*Scale; }
        float Y(float WorldY) const { return 360+WorldY*Scale; }
    };
    inline Projection Project(Region Area,bool Port)
    {
        if (Area==Archive) return {2200,.132f};
        return Port ? Projection{6300,.058f} : Projection{2400,.086f};
    }
}
